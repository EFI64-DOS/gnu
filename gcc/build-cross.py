"""Build an optional GCC C cross compiler and its four host prerequisites."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess as sp

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("workdir", type=Path)
parser.add_argument("--configure-option", action="append", default=[])
parser.add_argument("--jobs", type=int, default=4)
parser.add_argument("--libraries-only", action="store_true")
args = parser.parse_args()
work = args.workdir.resolve()
if any(c.isspace() for c in str(work)):
    raise SystemExit("GCC requires a build path without spaces")
prefix = work / "install"
prefix.mkdir(parents=True, exist_ok=True)
target = "x86_64-w64-mingw32"
os.environ.setdefault("MAKEINFO", "true")
os.environ.setdefault("CFLAGS", "-O1 -g0")
os.environ.setdefault("CXXFLAGS", "-O1 -g0")
make = shutil.which("gmake") or "make"
if shutil.which("glibtoolize"):
    os.environ.setdefault("LIBTOOLIZE", "glibtoolize")

def run(cwd, *command):
    print(cwd.name, *command, flush=True)
    sp.run(command,cwd=cwd,check=True)

def prepare(name):
    src = work / (name + "-src")
    checkout = root / name / "upstream"
    if not src.exists():
        if name == "gcc":
            # Do not regenerate or patch files inside the user's checkout.
            src.symlink_to(checkout.resolve(),target_is_directory=True)
        else:
            shutil.copytree(checkout,src,ignore=shutil.ignore_patterns(".git"))
    build = work / (name + "-build")
    build.mkdir(exist_ok=True)
    return src,build

for name in ("gmp","mpfr","mpc","isl"):
    src,build=prepare(name)
    if (build/"installed").exists():
        continue
    if not (src/"configure").exists():
        if name=="gmp":
            run(src,"sh",".bootstrap")
        elif (src/"autogen.sh").exists():
            run(src,"sh","autogen.sh")
        else:
            run(src,"autoreconf","-fi")
    options=["--disable-shared","--enable-static"]
    if name=="gmp":
        options.append("--disable-assembly")
    else:
        options.append(f"--with-gmp={prefix}" if name!="isl" else f"--with-gmp-prefix={prefix}")
    if name=="mpc":
        options.append(f"--with-mpfr={prefix}")
    if name=="isl":
        options+=["--with-int=gmp","--with-gmp=system"]
    if not (build/"Makefile").exists():
        run(build,src/"configure",f"--prefix={prefix}",*options)
    run(build,make,f"-j{args.jobs}","MAKEINFO=true")
    run(build,make,"install","MAKEINFO=true")
    (build/"installed").touch()

if not args.libraries_only:
    src,build=prepare("gcc")
    if (build/"Makefile").exists() and "c++" not in (build/"Makefile").read_text().split("enable-languages=")[-1].split()[0]:
        raise SystemExit("Select a fresh EFI64DOS_GCC_WORK directory for GCC with C++")
    saved = build / ".edos-options"
    if (build/"Makefile").exists() and (saved.read_text().splitlines() if saved.exists() else []) != args.configure_option:
        raise SystemExit("GCC options changed. Select a fresh EFI64DOS_GCC_WORK directory.")
    tools=[]
    for tool in ("as","ld"):
        path=shutil.which(f"{target}-{tool}")
        if not path:
            raise SystemExit(f"Install {target} binutils first")
        tools.append(f"--with-{tool}={path}")
    if not (build/"Makefile").exists():
        run(build,src/"configure",f"--prefix={prefix}",f"--target={target}",
            "--without-headers","--disable-bootstrap","--disable-multilib",
            "--enable-languages=c,c++","--disable-nls","--disable-werror",
            "--disable-lto","--disable-plugin","--disable-libssp",
            *tools,*(f"--with-{n}={prefix}" for n in ("gmp","mpfr","mpc","isl")), *args.configure_option)
        saved.write_text("\n".join(args.configure_option))
    run(build,make,f"-j{args.jobs}","all-gcc")
    run(build,make,"install-gcc")
