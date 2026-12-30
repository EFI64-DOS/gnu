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

Use a fresh `EFI64DOS_GCC_WORK` after a C-only build. Enabling GCC also
builds GNU binutils. Both work paths must be free of spaces. By default
binutils uses a subdirectory of the GCC work path. GCC and binutils are
optional and stay off the standard installer ISO.

The developer disk includes the native GCC and G++ drivers, CC1, CC1PLUS,
GNU as and ld, the remaining binutils tools, GCC intrinsics and libstdc++
headers. The driver searches `/usr/include/c++`, its backward compatibility
directory, `/usr/include` and `/usr/include/gcc` in that order for C++.
The frontends also embed matching SDK C headers as a fallback.
The host cross compiler builds the runtime archives during image creation.
Compiling and linking programs on the disk requires no host service.

To stage a standalone toolchain tree after building `gcc-bootdisk`, run
the following from the workspace root. Use a fresh output directory.

```sh
cmake --install cmake-build-debug --component guest-gcc --prefix "$PWD/build/guest-gcc"
```

The resulting `bin` and `usr` directories mirror the target filesystem.
The staged runtime includes `libstdc++.a`, `libgcc.a`, `libedoscrt.a` and
`libefi64dos_musl.a` under `/usr/lib64`. Keep the compiler, headers,
binutils and runtime from the same build. The released Setup catalog pins
its own binaries independently of local builds.

Inside EFI64-DOS, try the following in a writable directory.

```sh
gcc --version
g++ -print-file-name=libstdc++.a
cat > hello.cpp <<'CPP'
#include <iostream>
#include <stdexcept>
#include <vector>
int main() {
    try { (void)std::vector<int>{1, 2}.at(2); }
    catch (const std::out_of_range& e) { std::cout << e.what() << std::endl; }
}
CPP
g++ -std=c++17 -O2 hello.cpp -o hello.exe
./hello.exe
```

For the regression project copy [guest.sh](gcc/tests/guest.sh) onto the
developer disk and run `sh guest.sh`. It writes all project sources to
a private directory in `/tmp`, compiles C, C++, plain assembly and
preprocessed assembly, links native executables and runs them. A successful
run prints two PASS lines. The shell script requires no network access.

Use `gcc -c a.c plain.s macros.S` to make separate COFF objects. Uppercase
`.S` runs through the preprocessor. Use `-x assembler` or
`-x assembler-with-cpp` to override suffix detection. Assembly must follow
the Microsoft x64 calling convention. Pass assembler and linker options
with `-Wa,` and `-Wl,`. Link C++ projects with `g++`, for example
`g++ main.cpp helper.cpp plain.o macros.o -o program.exe`. The driver
also supports `-E`, `-S`, and explicit `-fno-exceptions` or `-fno-rtti`.

The native ABI uses 64-bit long double, 16-bit wchar_t, the single GCC
4-compatible string ABI and GCC SJLJ unwinding. Exceptions and RTTI are
enabled by default. Static initialization uses GNU ld's constructor and
destructor lists. GNU ld produces static EDOS images. Keep TinyCC ELF
objects and GNU COFF objects in separate builds. LTO, compiler plugins,
Graphite and Windows imports are unavailable. Library facilities depend
on the available EDOS musl APIs. This port has not run the complete
upstream GCC and libstdc++ conformance suites.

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
For C libraries, `gcc -shared` selects the TinyCC path for `.dynll` output.
Use `-fuse-ld=tcc` explicitly when building its C objects.
