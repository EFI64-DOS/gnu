# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
"""Recompile the configured GNU COFF tools with the EDOS musl ABI."""
import concurrent.futures as futures
import os
from pathlib import Path
import re
import shlex
import subprocess as sp
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "gcc/guest"))
from pack import pack_edos

work, build = (Path(x).absolute() for x in sys.argv[1:])
out = work / "guest"
out.mkdir(exist_ok=True)
llvm = Path(os.getenv("LLVM_ROOT", "/opt/homebrew/opt/llvm")) / "bin"
for key in ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH"):
    os.environ.pop(key, None)
flags = """
    --target=x86_64-w64-windows-gnu -U_WIN32 -U_WIN64 -U__MINGW32__ -U__MINGW64__
    -D_GNU_SOURCE -D__EDOS__ -D__EFI64DOS__ -nostdlibinc -fno-stack-protector
    -mno-stack-arg-probe -mno-red-zone -fno-asynchronous-unwind-tables
    -fno-unwind-tables -mlong-double-64 -ffunction-sections -fdata-sections
    -Os -w -ferror-limit=3 -c
""".split()
flags += ["-isystem", build / "musl-libc/edos/include"]
runtime = here.parents[1] / "musl-libc/runtime/syscalls.c"

# Each ar/ranlib and strip/objcopy variant includes its own main source.
tools = {
    "as": "gas-as", "ld": "ld-ldmain", "ar": "binutils-not-ranlib",
    "ranlib": "binutils-is-ranlib", "objdump": "binutils-objdump",
    "nm": "binutils-nm", "size": "binutils-size", "strings": "binutils-strings",
    "objcopy": "binutils-not-strip", "strip": "binutils-is-strip",
}
utilities = set("""
    bucomm rdcoff elfcomm objdump dwarf od-pe debug stabs rddbg prdbg wrstabs
    demanguse filemode version nm size strings binemul emul_vanilla arlex
    arparse arsup is-ranlib not-ranlib rename is-strip not-strip
""".split())


def guest_config(text):
    # Single-threaded tools, LLP64, no host VM, timestamp or subprocess APIs.
    text = text.replace("#define SUPPORT_ERROR_HANDLING_SCRIPT 1",
                        "#define SUPPORT_ERROR_HANDLING_SCRIPT 0")
    text = text.replace("#define SIZEOF_LONG 8", "#define SIZEOF_LONG 4")
    text = text.replace("#define TLS _Thread_local", "").replace("#define USE_MMAP 1", "")
    return re.sub(r"^#define HAVE_(?:.*MMAP.*|.*UNLOCKED|STRUCT_STAT_ST_ATIMESPEC_TV_NSEC|"
                  r"UTIMENSAT|UTIMES|REALPATH|GETRLIMIT|SETRLIMIT|GETRUSAGE|FSTATAT|"
                  r"SYS_SYSCTL_H|SYSCTL.*|.*DARWIN.*|.*MACH.*|ICONV.*|.*LANGINFO.*) .*$",
                  "", text, flags=re.M)


def component_jobs(component):
    # Use the configured host object's basename to select backend sources.
    # Generated lexers, parsers and emulations take precedence over upstream.
    objdir = work / component
    src = work / "src" / component
    inc = out / component
    inc.mkdir(exist_ok=True)
    config = objdir / "config.h"
    if config.exists():
        (inc / "config.h").write_text(guest_config(config.read_text()))
    opts = ['-DDEBUGDIR="/usr/lib/debug"', '-DSCRIPTDIR="/usr/lib64"', '-DHAVE_CONFIG_H',
            '-DLOCALEDIR="/usr/share/locale"', '-DBINDIR="/bin"', '-DLIBDIR="/usr/lib64"']
    paths = [inc, objdir, src, work / "bfd", src / "config", work / "src/include",
             work / "src/bfd", work / "src/zlib", work / "src/libctf", work / "src"]
    opts.extend("-I" + str(p) for p in paths)
    if component == "bfd":
        for line in (objdir / "Makefile").read_text().splitlines():
            if line.startswith(("TDEFAULTS =", "TDEFINES =", "HAVEVECS =")):
                opts.extend(shlex.split(line.partition("=")[2]))
    elif component == "ld":
        opts += ['-DDEFAULT_EMULATION="i386pep"', '-DTOOLBINDIR="/bin"',
                 '-DTARGET="x86_64-w64-mingw32"', '-DTARGET_SYSTEM_ROOT=""',
                 '-DELF_LIST_OPTIONS=false', '-DELF_SHLIB_LIST_OPTIONS=false',
                 '-DELF_PLT_UNWIND_LIST_OPTIONS=false', '-DELF_SFRAME_LIST_OPTIONS=false']
    elif component == "binutils":
        opts += ["-DOBJDUMP_PRIVATE_VECTORS=&objdump_private_desc_pe,",
                 "-Dbin_dummy_emulation=bin_vanilla_emulation"]
    elif component == "opcodes":
        opts += ["-DARCH_i386"]
    elif component == "zlib":
        opts = ["-DHAVE_UNISTD_H"]

    for obj in sorted([*objdir.glob("*.o"), *objdir.glob("config/*.o")]):
        name = obj.stem.split("_la-")[-1].removeprefix("libz_a-")
        if component == "binutils" and name not in utilities:
            continue
        if component == "ld" and "plug" in name and name != "plugin":
            continue
        if component == "libiberty" and name.startswith((
                "pex", "lrealpath", "simple-object", "physmem", "stack-limit",
                "setproctitle", "strsignal", "strerror", "regex", "getopt")):
            continue
        path = obj.with_name(name + ".c")
        if not path.exists():
            path = src / path.relative_to(objdir)
        if component == "bfd" and name == "opncls":
            # EDOS has no umask. Grant execute only to existing readers.
            text, count = re.subn(r"unsigned int mask = umask .*?umask \(mask\);",
                                  "unsigned int mask = ~(buf.st_mode >> 2);",
                                  path.read_text(), flags=re.S)
            if count != 1:
                sys.exit("unexpected BFD executable permission code")
            path = inc / "opncls.c"
            path.write_text(text)
        yield component + "-" + name, (path, opts)


jobs = {
    "compat": (here / "compat.c", []),
    "port": (here.parent / "gcc/guest/port.c", []),
    "posix": (here.parent / "gnulib/src/posix.c", []),
    "pipes": (here.parent / "gnulib/src/pipes.c", []),
    "runtime": (runtime, ["-DEFI64DOS_HEAP_SIZE=25165824"]),
}
support = [name + ".obj" for name in jobs]
for component in ("bfd", "libiberty", "gas", "ld", "libsframe", "zlib", "binutils", "opcodes"):
    jobs.update(component_jobs(component))


def compile_one(name):
    path, opts = jobs[name]
    cmd = [llvm / "clang", *flags, *opts, path, "-o", out / (name + ".obj")]
    sp.run(cmd, check=True)


with futures.ThreadPoolExecutor(8) as pool:
    list(pool.map(compile_one, jobs))

# Keep the independent yacc parsers in separate archives.
for group in ("ld", "gas", "binutils", "common"):
    objects = []
    for name in jobs:
        component = name.partition("-")[0]
        if component not in ("ld", "gas", "binutils"):
            component = "common"
        if component == group and name not in tools.values() and name + ".obj" not in support:
            objects.append(name + ".obj")
    archive = out / (group + ".lib")
    archive.unlink(missing_ok=True)
    sp.run([llvm / "llvm-ar", "rcs", archive, *objects], cwd=out, check=True)

for tool, main in tools.items():
    sp.run(["lld-link", "/entry:_start", "/subsystem:console", "/nodefaultlib",
            "/opt:ref", "/errorlimit:0", "/out:" + tool + ".pe", *support,
            main + ".obj", main.partition("-")[0] + ".lib", "common.lib",
            build / "libefi64dos_musl.a"], cwd=out, check=True)
    (out / (tool.upper() + ".EXE")).write_bytes(pack_edos((out / (tool + ".pe")).read_bytes()))

# EDOS crt0 handles startup. GCC emits a MinGW constructor call for main.
sp.run([llvm / "clang", *flags, runtime, "-o", out / "syscalls.obj"], check=True)
sp.run([llvm / "clang", *flags, "-x", "c", "-", "-o", out / "main.obj"],
       input=b"void __main(void) {}\n", check=True)
sp.run([llvm / "llvm-ar", "rcs", "libedoscrt.a", "syscalls.obj", "main.obj"],
       cwd=out, check=True)
