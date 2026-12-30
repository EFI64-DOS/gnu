# GNU tools for EFI64-DOS

Place this checkout at `gnu/` beside `system/`. Each port keeps its
sources, configuration and build rules together. CMake fetches missing
upstream trees at the commits recorded in the component CMakeLists.txt.
The ignored upstream trees are never uploaded as part of this repository.

Build from the workspace directory after configuring the combined project.

```sh
cmake --build cmake-build-debug --target gnu_bash gnu_commands installer-iso -j4
```

| Directory | Installed programs or role |
| --- | --- |
| make | GNU Make in /bin/make.exe, available as a Setup download |
| m4, autoconf, automake, libtool, bootstrap | [Optional native Autotools developer disk](AUTOTOOLS.md) |
| bash | /bin/sh.exe and /bin/bash.exe |
| coreutils | [Selected commands](coreutils/commands.txt), including [GNU ls](coreutils/README.md#gnu-ls), and a chmod frontend using Gnulib's mode parser |
| gnulib | I/O, path and mode modules plus compatibility code shared by the ports |
| gawk | gawk.exe and awk.exe using MinRX, without persistent memory or MPFR arithmetic |
| sed | GNU sed with the musl regular expression engine and single-byte locale |
| grep | GNU grep buffer scanner with a native line reader and musl regex |
| wget | Freestanding GNU Wget HTTPS subset using the TLS service |
| [tar](tar/README.md) | GNU tar subset with GNU and ustar output and gzip support |
| [paxutils](paxutils/README.md) | pax.exe, cpio.exe and the shared libpax1.dynll archive engine |
| nano | Optional editor using ncurses |
| gcc, gmp, mpfr, mpc, isl | Optional host cross compiler, native guest C and C++ compilers and build dependencies |

Bash accepts exact names before trying the .exe suffix. Use `chmod +x file`
on EFS to grant execute permission. A script can begin with `#!/bin/bash`
or `#!/bin/awk -f`. The optional argument after the interpreter is a
single word as far as the loader is concerned.

The grep subset accepts one pattern, BRE or ERE, fixed strings, line numbers,
counts, recursion, inversion and match limits. It processes text one line at
a time. GNU sed uses POSIX BRE/ERE semantics. GNU-specific regex extensions,
embedded NUL matching and multibyte transformations are outside this port.
The EDOS process, storage and basic file commands live in system/utils/tools.

## Optional GCC toolchain

The SDK installs `bin/edos-gcc` and `lib/cmake/efi64dos/efi64dos-gcc.cmake`.
These use an x86_64-w64-mingw32 GCC C frontend and assembler to generate
AMD64 COFF, then link with edos-tcc and the EDOS musl runtime. No MinGW
runtime or Windows import library is linked. The optional native port below can run alongside TinyCC on the guest.

A prebuilt cross compiler on PATH works. To build from the pinned trees,
enable the optional target when configuring the combined build. Use a
fresh work directory without spaces. Install Autoconf, Automake, GNU
libtool, GNU m4, Bison, Flex and x86_64-w64-mingw32 binutils on the host.
On macOS include Homebrew's m4 and bison bin directories on PATH and
set ACLOCAL_PATH to the GNU libtool share/aclocal directory.

```sh
cmake -S system -B cmake-build-debug -DEFI64DOS_BUILD_GCC=ON \
  -DEFI64DOS_GCC_WORK=/private/tmp/efi64dos-cross
cmake --build cmake-build-debug --target gnu-cross-gcc
export PATH="/private/tmp/efi64dos-cross/install/bin:$PATH"
```

The compiler build uses separate build trees. Start with a new work directory
when changing the source revisions. To build only the host arithmetic libraries,
run `python3 gnu/gcc/build-cross.py /private/tmp/efi64dos-cross --libraries-only`.

## GCC inside EFI64-DOS

With the same CMake options and prerequisites as above, build the native
C and C++ compilers and a larger developer disk. The port uses Clang, libc++ headers,
llvm-ar and lld-link. Set LLVM_ROOT to the LLVM prefix if it differs from
`/opt/homebrew/opt/llvm`. The port was built with LLVM 23 on Apple Silicon.
Use GCC_GUEST_JOBS to change the eight parallel compiler jobs.

```sh
cmake --build cmake-build-debug --target gcc-bootdisk -j4
qemu-system-x86_64 -m 512 -drive file=cmake-build-debug/efi64dos-gcc.img,format=raw,if=ide,snapshot=on
```

Use a fresh `EFI64DOS_GCC_WORK` after a C-only build. The `gcc-guest` target
builds both frontends and their command drivers. Setup installs `gcc`, `cc`,
`cpp`, `g++`, `c++`, `cc1` and `cc1plus` in `/bin`. Allow 74 MiB for
the package and retain the matching TinyCC and SDK license on disk.
The optional compilers stay off the standard installer ISO.

The build reuses machine descriptions and generated source lists from
the pinned cross build. It compiles GCC's C and C++ frontends, x86 backend, libcpp,
GMP, MPFR and MPC for the EDOS ABI. The host toolchain runs during the
build only. GCC.EXE runs CC1.EXE or CC1PLUS.EXE inside the guest, translates assembly
directives and invokes TinyCC's assembler and EDOS linker. There are no
host callbacks. ISL and Graphite optimizations are disabled in the guest.
Reconfigure with fresh cross and guest build directories when changing
GCC revisions or the host LLVM installation.

Inside EFI64-DOS, run these commands from the disk root.

```sh
gcc --version
gcc -O2 -c DEMO.C -o demo.o
gcc demo.o -o demo.exe
./demo.exe
```

For small programs use `gcc file.c -o file.exe`. Use `g++ hello.cpp -o hello.exe` for C++ or pass `-x c++` to gcc. Compile one translation
unit per invocation. The driver also supports preprocessing with `-E` and
assembly output with `-S`. SDK headers are embedded as a fallback for
missing files in /usr/include. The driver uses /tmp for intermediate
assembly and removes it on normal exit. Its assembler accepts a subset
of GAS, and the guest has no complete libgcc, libstdc++, LTO or plugin
support. Target freestanding C++ with no exceptions, RTTI or dynamic global
constructors. The frontend heap grows on demand.

## Licensing

See [LICENSE](LICENSE) for original port contributions. The SDK toolchain
file and host edos-gcc driver are MIT licensed. The guest driver uses
the project's dual GPL terms. Upstream code, generated source and
derived material retain their own notices. GNU Make, Bash, Coreutils, grep, sed, Awk,
nano and Wget use GPL-3.0-or-later for the combined programs. See upstream
COPYING files and the individual Gnulib and Awk support files.
The optional guest CC1 and CC1PLUS include GPLv3-or-later GCC code, arithmetic
libraries, libc++ header implementations, zlib and the EDOS runtime.
Keep the upstream notices and corresponding source with any distribution.
The host cross compiler remains separate.

## GNU binutils for EFI64-DOS

The optional port builds GNU as, ld, ar, ranlib, nm, objdump, objcopy, strip,
size and strings for the host and the guest. It uses the pinned
`binutils/upstream` tree and generates the ld changes in the build directory.
Upstream binutils retains its own licenses, including GPLv3 or later.

On Apple Silicon, use GNU make, Bison, Flex, Python 3.9+, Homebrew LLVM and
lld-link. From the workspace root, configure the combined build with a
dedicated absolute work directory without spaces. Use a new directory when
changing the upstream revision or host toolchain.

```sh
work=$(mktemp -d /private/tmp/edos-binutils.XXXXXXXX)
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Debug -DEFI64DOS_BUILD_BINUTILS=ON \
  -DEFI64DOS_BINUTILS_WORK="$work"
cmake --build cmake-build-debug --target binutils-host binutils-guest -j4
export PATH="$work/tools/bin:$PATH"
```

The host tools use the `x86_64-efi64dos-` prefix. The updated SDK's
`edos-gcc -fuse-ld=bfd hello.c -o hello.exe` selects this linker via PATH
or `EFI64DOS_LD`. The host GCC still uses its configured COFF assembler.
For standalone assembly with an exported `_start` symbol, use

```sh
x86_64-efi64dos-as -o hello.o hello.s
x86_64-efi64dos-ld -o hello.exe hello.o
```

With the GCC options above enabled as well, rebuilding `gcc-bootdisk`
includes the ten guest programs in `/bin` and `libedoscrt.a` in
`/usr/lib64`. The files are also available under `$work/guest`.
Inside EFI64-DOS, the following commands use guest GNU as and ld.

```sh
gcc -fuse-ld=bfd DEMO.C -o /bin/hello.exe
hello.exe
```

GNU as and partial links (`ld -r`) produce AMD64 COFF. Use the inspection
and archive tools on these objects before final linking. GNU ld uses its
i386pep backend for layout and symbol resolution, then converts the linked
image in-process to static EDOS v1 with a page-aligned RX/RW split and
64-bit base relocations. The default entry is `_start`, overridable with
`-e`. Windows imports, PE TLS, stripped base relocations and unsupported
relocation types are rejected. Guest memory limits apply to the linker
and its temporary image. Guest file timestamp preservation is unavailable.
The default GCC path still uses TinyCC and supports `.dynll` libraries.
