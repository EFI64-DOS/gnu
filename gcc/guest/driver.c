// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Native C/C++ driver. cc1 generates AMD64 assembly, TCC or GNU as/ld produce EDOS.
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

static char raw[80], assembly[80];
static void cleanup(void) {
  if (*raw)
    unlink(raw);
  if (*assembly)
    unlink(assembly);
}
static void temp(char *path, const char *suffix) {
  char buf[80];
  snprintf(buf, sizeof buf, "/tmp/gcc%d.%s", getpid(), suffix);
  int fd = open(buf, O_CREAT | O_EXCL | O_WRONLY, 0600);
  if (fd < 0) {
    perror(buf);
    exit(1);
  }
  close(fd);
  strcpy(path, buf);
}
int main(int argc, char **argv) {
  const char *program = strrchr(argv[0], '/');
  program = program ? program + 1 : argv[0];
  int cpp = !strcasecmp(program,"cpp") || !strcasecmp(program,"cpp.exe");
  int cxx = !strncasecmp(program,"g++",3) || !strncasecmp(program,"c++",3);
  int language = -1;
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
                   "-D__EFI64DOS__=1",
                   "-isystem",
                   "/usr/include"};
  char *link[256] = {"/bin/tcc.exe"};
  int bfd = 0, nostdlib = 0;
  int n = 0, m = 1, pre = 0, asmout = 0, obj = 0, shared = 0;
  char *source = NULL, *output = NULL;
  while (cc[n])
    n++;
  if (argc > 220) {
    fputs("gcc: too many arguments\n", stderr);
    return 1;
  }
  for (int i = 1; i < argc; i++) {
    char *a = argv[i];
    if (!strcmp(a, "--version")) {
      printf("%s (EFI64-DOS) %s\n", cpp ? "cpp" : cxx ? "g++" : "gcc", GCC_VERSION);
      return 0;
    }
    if (!strcmp(a, "-dumpversion")) {
      puts(GCC_VERSION);
      return 0;
    }
    if (!strcmp(a,"-x")) {
      if (++i == argc) goto usage;
      if (!strcmp(argv[i],"c++")) language = 1;
      else if (!strcmp(argv[i],"c")) language = 0;
      else goto usage;
      continue;
    }
    if (!strcmp(a, "-fuse-ld=bfd")) {
      bfd = 1;
      continue;
    }
    if (!strcmp(a, "-nostdlib"))
      nostdlib = 1;
    if (!strcmp(a, "-o")) {
      if (++i == argc)
        goto usage;
      output = argv[i];
    } else if (!strcmp(a, "-S"))
      asmout = 1;
    else if (!strcmp(a, "-E")) {
      pre = 1;
      cc[n++] = a;
    } else if (!strcmp(a, "-c")) {
      obj = 1;
      link[m++] = a;
    } else if (!strcmp(a, "-shared")) {
      shared = 1;
      link[m++] = a;
    } else if (!strcmp(a, "-L") || !strcmp(a, "-l")) {
      if (++i == argc)
        goto usage;
      link[m++] = a;
      link[m++] = argv[i];
    } else if (!strncmp(a, "-l", 2) || !strncmp(a, "-L", 2) ||
               !strcmp(a, "-static") || !strcmp(a, "-nostdlib"))
      link[m++] = a;
    else if (!strcmp(a, "-D") || !strcmp(a, "-I") || !strcmp(a, "-U") ||
             !strcmp(a, "-isystem") || !strcmp(a, "-include")) {
      if (++i == argc)
        goto usage;
      cc[n++] = a;
      cc[n++] = argv[i];
    } else if (*a == '-')
      cc[n++] = a;
    else if (cpp || language >= 0 || (strrchr(a, '.') &&
             (!strcasecmp(strrchr(a, '.'), ".c") ||
              !strcasecmp(strrchr(a, '.'), ".cc") ||
              !strcasecmp(strrchr(a, '.'), ".cxx") ||
              !strcasecmp(strrchr(a, '.'), ".cpp")))) {
      if (source) {
        fputs("gcc: compile each source file separately with -c\n", stderr);
        return 1;
      }
      source = a;
      link[m++] = assembly;
    } else
      link[m++] = a;
  }
  if (cpp && !pre) { pre = 1; cc[n++] = "-E"; }
  if ((!source && (m == 1 || obj || asmout || pre)) || (pre + obj + asmout > 1))
    goto usage;
  if (bfd && shared) {
    fputs("gcc: use the default linker for .dynll libraries\n", stderr);
    return 1;
  }
  char name[512];
  if (!output && (obj || asmout)) {
    const char *base = strrchr(source, '/');
    if (snprintf(name, sizeof name, "%s", base ? base + 1 : source) >=
        (int)sizeof name)
      goto usage;
    char *ext = strrchr(name, '.');
    if (!ext || ext == name) goto usage;
    strcpy(ext, obj ? ".o" : ".s");
    output = name;
  }
  if (source) {
    const char *ext = strrchr(source, '.');
    if (language >= 0 ? language : cxx || (!cpp && ext && strcasecmp(ext, ".c"))) {
      cc[0] = "/bin/cc1plus.exe";
      cc[2] = "-fno-exceptions";
      cc[n++] = "-fno-rtti";
      cc[n++] = "-fno-use-cxa-atexit";
      cc[n++] = "-fno-threadsafe-statics";
    }
    atexit(cleanup);
    if (!pre) {
      temp(raw, "raw");
      if (!asmout)
        temp(assembly, bfd ? "o" : "s");
    }
    cc[n++] = source;
    if (output || !pre) {
      cc[n++] = "-o";
      cc[n++] = pre || (bfd && asmout) ? output : raw;
    }
    int status = run(cc);
    if (status || pre)
      return status;
    if (bfd) {
      if (asmout)
        return 0;
      char *as[] = {"/bin/as.exe", "-o", obj ? output : assembly, raw, NULL};
      status = run(as);
      if (status || obj)
        return status;
    } else if (asmout)
      return convert(raw, output);
    else if (convert(raw, assembly))
      return 1;
  }
  if (bfd) {
    link[0] = "/bin/ld.exe";
    int dst = 1;
    for (int i = 1; i < m; ++i)
      if (strcmp(link[i], "-nostdlib"))
        link[dst++] = link[i];
    m = dst;
    if (!nostdlib) {
      link[m++] = "-u";
      link[m++] = "_start";
      link[m++] = "--start-group";
      link[m++] = "/usr/lib64/libedoscrt.a";
      link[m++] = "/usr/lib64/libefi64dos_musl.a";
      link[m++] = "--end-group";
    }
  }
  link[m++] = "-o";
  link[m++] = output ? output : shared ? "a.dynll" : "a.exe";
  return run(link);
usage:
  fputs("gcc|g++ [-fuse-ld=bfd] [-E|-S|-c|-shared] [options] source [objects] [-o output]\n",
        stderr);
  return 1;
}
