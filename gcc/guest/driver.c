// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Native C/C++ driver. cc1 generates AMD64 assembly, TCC or GNU as/ld produce
// EDOS.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char **args) {
  pid_t child = fork();
  if (!child) {
    execv(args[0], args);
    perror(args[0]);
    _exit(127);
  }
  int status;
  if (child < 0) {
    perror("gcc: fork");
    return 1;
  }
  while (waitpid(child, &status, 0) < 0)
    if (errno != EINTR) {
      perror("gcc: waitpid");
      return 1;
    }
  return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

// Translate PE assembly metadata to TCC's ELF object syntax.
static int convert(const char *src, const char *dest) {
  FILE *in = fopen(src, "r"), *out = fopen(dest, "w");
  if (!in || !out) {
    perror("gcc: assembly");
    if (in)
      fclose(in);
    if (out)
      fclose(out);
    return 1;
  }
  char *line = NULL;
  size_t cap = 0;
  while (getline(&line, &cap, in) >= 0) {
    char *s = line + strspn(line, " \t");
    if (!strncmp(s, ".def\t", 5) || !strncmp(s, ".file\t", 6) ||
        !strncmp(s, ".linkonce", 9) || !strncmp(s, ".ident\t", 7))
      continue;
    if (!strcmp(s, "call\t__main\n"))
      continue; // MinGW constructors
    // GCC's PE backend emits uninitialized locals as .lcomm name,size,align.
    if (!strncmp(s, ".lcomm ", 7) || !strncmp(s, ".lcomm\t", 7)) {
      char label[512];
      unsigned size, align = 1;
      if (sscanf(s + 7, " %511[^,],%u,%u", label, &size, &align) < 2 ||
          !align || (align & (align - 1))) {
        fprintf(stderr, "gcc: invalid common symbol: %s", s);
        free(line);
        fclose(in);
        fclose(out);
        return 1;
      }
      fprintf(
          out,
          ".pushsection .bss,\"aw\"\n.align %u\n%s:\n.space %u\n.popsection\n",
          align, label, size);
      continue;
    }
    if (!strcmp(s, "main:\n"))
      fputs(".type main,@function\n", out);
    fputs(line, out);
  }
  int failed = ferror(in) || ferror(out);
  free(line);
  fclose(in);
  return fclose(out) != 0 || failed;
}

enum language { AUTO, C, CXX, ASM, ASM_CPP };
struct unit {
  char *input;
  enum language lang;
  char intermediate[80];
  char object[80];
};
static struct unit units[220];
static int count;

static void cleanup(void) {
  for (int i = 0; i < count; ++i) {
    if (*units[i].intermediate)
      unlink(units[i].intermediate);
    if (*units[i].object)
      unlink(units[i].object);
  }
}
static void temp(char *path, int i, const char *suffix) {
  char buf[80];
  snprintf(buf, sizeof buf, "/tmp/gcc%d-%d.%s", getpid(), i, suffix);
  int fd = open(buf, O_CREAT | O_EXCL | O_WRONLY, 0600);
  if (fd < 0) {
    perror(buf);
    exit(1);
  }
  close(fd);
  strcpy(path, buf);
}

static enum language detect(const char *path, int cxx, int cpp) {
  const char *ext = strrchr(path, '.');
  if (ext && !strcmp(ext, ".S"))
    return ASM_CPP;
  if (ext && !strcmp(ext, ".s"))
    return ASM;
  if (cpp)
    return C;
  if (!ext)
    return AUTO;
  if (!strcasecmp(ext, ".c"))
    return cxx ? CXX : C;
  if (!strcasecmp(ext, ".cc") || !strcasecmp(ext, ".cpp") ||
      !strcasecmp(ext, ".cxx") || !strcasecmp(ext, ".c++"))
    return CXX;
  return AUTO;
}

int main(int argc, char **argv) {
  const char *program = strrchr(argv[0], '/');
  program = program ? program + 1 : argv[0];
  int cpp = !strcasecmp(program, "cpp") || !strcasecmp(program, "cpp.exe");
  int cxx = !strncasecmp(program, "g++", 3) || !strncasecmp(program, "c++", 3);
  enum language language = AUTO;
  char *cc[300] = {"/bin/cc1.exe",
                   "-quiet",
                   "-ffreestanding",
                   "-fno-stack-protector",
                   "-fno-asynchronous-unwind-tables",
                   "-fno-unwind-tables",
                   "-fno-ident",
                   "-mno-stack-arg-probe",
                   "-mno-red-zone",
                   "-mlong-double-64",
                   "-mcmodel=small",
                   "-fshort-wchar",
                   "-nostdinc",
                   "-U_WIN32",
                   "-U_WIN64",
                   "-U__MINGW32__",
                   "-U__MINGW64__",
                   "-D__EDOS__=1",
                   "-D__EFI64DOS__=1"};
  char *link[300] = {"/bin/tcc.exe"};
  char *as[300] = {"/bin/as.exe"};
  int bfd = -1, nostdlib = 0, noinc = 0, nocxxinc = 0, needs_cxx = cxx;
  int n = 0, m = 1, k = 1, pre = cpp, asmout = 0, obj = 0, shared = 0;
  char *output = NULL;
  while (cc[n])
    ++n;
  if (argc > 220)
    goto usage;
  for (int i = 1; i < argc; ++i) {
    char *a = argv[i];
    if (!strcmp(a, "-v")) {
      fprintf(stderr,
              "Target: x86_64-unknown-efi64dos\ngcc version %s (EFI64-DOS)\n",
              GCC_VERSION);
      if (argc == 2)
        return 0;
      continue;
    }
    if (!strcmp(a, "-print-libgcc-file-name")) {
      puts("/usr/lib64/libgcc.a");
      return 0;
    }
    if (!strncmp(a, "-print-file-name=", 17)) {
      char path[512];
      struct stat info;
      int size = snprintf(path, sizeof path, "/usr/lib64/%s", a + 17);
      puts(size > 0 && size < (int)sizeof path && !stat(path, &info) ? path
                                                                     : a + 17);
      return 0;
    }
    if (!strcmp(a, "--version")) {
      printf("%s (EFI64-DOS) %s\n",
             cpp   ? "cpp"
             : cxx ? "g++"
                   : "gcc",
             GCC_VERSION);
      return 0;
    }
    if (!strcmp(a, "-dumpversion") || !strcmp(a, "-dumpfullversion")) {
      puts(GCC_VERSION);
      return 0;
    }
    if (!strcmp(a, "-dumpmachine")) {
      puts("x86_64-unknown-efi64dos");
      return 0;
    }
    if (!strcmp(a, "-x")) {
      if (++i == argc)
        goto usage;
      if (!strcmp(argv[i], "c++"))
        language = CXX;
      else if (!strcmp(argv[i], "c"))
        language = C;
      else if (!strcmp(argv[i], "assembler"))
        language = ASM;
      else if (!strcmp(argv[i], "assembler-with-cpp"))
        language = ASM_CPP;
      else if (!strcmp(argv[i], "none"))
        language = AUTO;
      else
        goto usage;
    } else if (!strcmp(a, "-fuse-ld=bfd"))
      bfd = 1;
    else if (!strcmp(a, "-fuse-ld=tcc"))
      bfd = 0;
    else if (!strcmp(a, "-nostdinc++"))
      nocxxinc = 1;
    else if (!strcmp(a, "-nostdinc"))
      noinc = 1;
    else if (!strcmp(a, "-nostdlib")) {
      nostdlib = 1;
      link[m++] = a;
    } else if (!strcmp(a, "-o")) {
      if (++i == argc)
        goto usage;
      output = argv[i];
    } else if (!strcmp(a, "-S"))
      asmout = 1;
    else if (!strcmp(a, "-E"))
      pre = 1;
    else if (!strcmp(a, "-c"))
      obj = 1;
    else if (!strcmp(a, "-shared")) {
      shared = 1;
      link[m++] = a;
    } else if (!strncmp(a, "-Wa,", 4) || !strncmp(a, "-Wl,", 4)) {
      int *idx = a[2] == 'a' ? &k : &m;
      char **args = a[2] == 'a' ? as : link;
      for (char *s = strtok(a + 4, ","); s; s = strtok(NULL, ",")) {
        if (*idx >= 260)
          goto usage;
        args[(*idx)++] = s;
      }
    } else if (!strcmp(a, "-L") || !strcmp(a, "-l") || !strcmp(a, "-Xlinker")) {
      if (++i == argc)
        goto usage;
      if (strcmp(a, "-Xlinker"))
        link[m++] = a;
      link[m++] = argv[i];
    } else if (!strncmp(a, "-l", 2) || !strncmp(a, "-L", 2) ||
               !strcmp(a, "-static"))
      link[m++] = a;
    else if (!strcmp(a, "-D") || !strcmp(a, "-I") || !strcmp(a, "-U") ||
             !strcmp(a, "-isystem") || !strcmp(a, "-include")) {
      if (++i == argc)
        goto usage;
      cc[n++] = a;
      cc[n++] = argv[i];
    } else if (!strcmp(a, "-pthread"))
      cc[n++] = "-D_REENTRANT";
    else if (*a == '-')
      cc[n++] = a;
    else {
      enum language lang = language == AUTO ? detect(a, cxx, cpp) : language;
      if (lang == AUTO)
        link[m++] = a;
      else {
        struct unit *u = &units[count++];
        u->input = a;
        u->lang = lang;
        if (lang == CXX)
          needs_cxx = 1;
        link[m++] = u->object;
      }
    }
    if (m >= 260)
      goto usage;
  }
  int compile_only = pre || obj || asmout;
  if ((!count && (m == 1 || compile_only)) || (pre + obj + asmout > 1) ||
      (count > 1 && output && compile_only))
    goto usage;
  struct stat st;
  int runtime = stat("/usr/lib64/libgcc.a", &st) == 0;
  if (bfd < 0)
    bfd = !shared && (needs_cxx || runtime || k > 1);
  if (bfd && shared) {
    fputs("gcc: use -fuse-ld=tcc for .dynll libraries\n", stderr);
    return 1;
  }
  atexit(cleanup);
  for (int i = 0; i < count; ++i) {
    struct unit *u = &units[i];
    char name[512], *dest = output;
    if (!dest && (obj || asmout)) {
      const char *base = strrchr(u->input, '/');
      if (snprintf(name, sizeof name, "%s", base ? base + 1 : u->input) >=
          (int)sizeof name - 2)
        goto usage;
      char *ext = strrchr(name, '.');
      strcpy(ext ? ext : name + strlen(name), obj ? ".o" : ".s");
      dest = name;
    }
    char *src = u->input;
    if (u->lang != ASM) {
      int j = n;
      cc[0] = "/bin/cc1.exe";
      cc[2] = "-ffreestanding";
      if (u->lang == CXX) {
        cc[0] = "/bin/cc1plus.exe";
        cc[2] = "-fexceptions";
        cc[j++] = "-fno-use-cxa-atexit";
        cc[j++] = "-D_GNU_SOURCE";
        if (!noinc && !nocxxinc) {
          cc[j++] = "-isystem";
          cc[j++] = "/usr/include/c++";
          cc[j++] = "-isystem";
          cc[j++] = "/usr/include/c++/backward";
        }
      }
      if (!noinc) {
        cc[j++] = "-isystem";
        cc[j++] = "/usr/include";
        cc[j++] = "-isystem";
        cc[j++] = "/usr/include/gcc";
      }
      if (u->lang == ASM_CPP)
        cc[j++] = "-lang-asm";
      if (pre || u->lang == ASM_CPP)
        cc[j++] = "-E";
      cc[j++] = src;
      if (!pre && !(bfd && asmout))
        temp(u->intermediate, i, "s");
      if (!pre || dest) {
        cc[j++] = "-o";
        cc[j++] = pre || (bfd && asmout) ? dest : u->intermediate;
      }
      cc[j] = NULL;
      int status = run(cc);
      if (status)
        return status;
      src = u->intermediate;
    }
    if (pre)
      continue;
    if (asmout) {
      if (!bfd && u->lang != ASM && convert(src, dest))
        return 1;
      continue;
    }
    if (!bfd || !obj)
      temp(u->object, i, bfd ? "o" : "tcc.s");
    if (bfd) {
      as[k] = "-o";
      as[k + 1] = obj ? dest : u->object;
      as[k + 2] = src;
      int status = run(as);
      if (status)
        return status;
    } else {
      if (convert(src, u->object))
        return 1;
      if (obj) {
        char *tcc[] = {"/bin/tcc.exe", "-c", "-o", dest, u->object, NULL};
        int status = run(tcc);
        if (status)
          return status;
      }
    }
  }
  if (compile_only)
    return 0;
  if (bfd) {
    link[0] = "/bin/ld.exe";
    int dst = 1;
    for (int i = 1; i < m; ++i)
      // musl supplies the math, thread and C library interfaces.
      if (strcmp(link[i], "-nostdlib") && strcmp(link[i], "-lm") &&
          strcmp(link[i], "-lpthread") && strcmp(link[i], "-lc"))
        link[dst++] = link[i];
    m = dst;
    if (!nostdlib) {
      link[m++] = "-u";
      link[m++] = "_start";
      link[m++] = "-u";
      link[m++] = "__main";
      link[m++] = "-L/usr/lib64";
      link[m++] = "--start-group";
      if (needs_cxx)
        link[m++] = "/usr/lib64/libstdc++.a";
      if (runtime || needs_cxx)
        link[m++] = "/usr/lib64/libgcc.a";
      link[m++] = "/usr/lib64/libedoscrt.a";
      link[m++] = "/usr/lib64/libefi64dos_musl.a";
      link[m++] = "--end-group";
    }
  }
  link[m++] = "-o";
  link[m++] = output ? output : shared ? "a.dynll" : "a.exe";
  return run(link);
usage:
  fputs("gcc|g++ [-fuse-ld=bfd|tcc] [-E|-S|-c|-shared] [options] files... [-o "
        "output]\n",
        stderr);
  return 1;
}
