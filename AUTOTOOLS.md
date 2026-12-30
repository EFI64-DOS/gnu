# Native Autotools for EFI64-DOS

The optional developer disk runs GNU M4, Autoconf, Automake, Libtool, Perl,
GNU Make and TinyCC locally. The source checkouts are development snapshots based on
M4 1.4.21, Autoconf 2.73, Automake 1.20, Libtool 2.6.2 and Make 4.4.90. Their CMake files pin the
upstream commits. Setup downloads GNU Make to /bin/make.exe. The other
Autotools components are available through Setup or on the developer disk.

## Build the disk on the host

Use the combined EFI64-DOS workspace with the sibling perl and
perlpowertools ports. See the Perl port README for the host Perl module
requirements. A recent **GNU** M4 with --gnu and --debugfile is required
to build the frozen macro files and the autoscan mapping. On macOS use
Homebrew m4 (tested with 1.4.21). For a nonstandard installation pass
`-DAUTOTOOLS_GNU_M4=/path/to/m4`.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_AUTOTOOLS=ON
cmake --build cmake-build-debug --target autotools-bootdisk -j4
qemu-system-x86_64 -m 2048 -smp 4 -snapshot \
  -drive file=cmake-build-debug/efi64dos-autotools.img,format=raw,if=ide
```

Snapshot mode discards changes when QEMU exits. To keep projects, boot a
writable copy of the image without `-snapshot`.

## Build a project in the guest

From a writable working directory, run the [example](examples/autotools.sh)
once. It creates a new directory called hello-build.

```sh
sh /usr/share/doc/autoconf/example.sh
```

The program prints `hello 1.0` using the PACKAGE_STRING macro from
config.h. For an existing Automake project with configure.ac and Makefile.am
use the following commands in the source directory.

```sh
autoreconf -fi
./configure
make
```

Use `autoconf` directly for projects that only need configure. The port also
installs aclocal, autoheader, autom4te, autoscan, autoupdate and ifnames.
Perl scripts use /usr/bin/perl.exe. Macro files, helper scripts and license
notices live under /usr/share. The tools run offline.

Autoconf loads config.site under the default /usr/local prefix or /usr.
This adds .exe to program discovery and selects tcc if neither gcc nor cc
is available. To use another prefix, set
`CONFIG_SITE=/usr/share/config.site` when running configure. An explicit
`CC` takes precedence.

## Export the tool files

```sh
cmake --build cmake-build-debug --target autotools-guest -j4
cmake --install cmake-build-debug --component autotools --prefix "$PWD/build/at-export"
```

This exports /bin/make.exe and the guest /usr tree including Perl, M4, GNU expr, selected
PerlPowerTools commands, Libtool and both config.site files. Review existing
site settings before merging. Use the matching system build for Bash,
TinyCC, the core commands and the kernel. Those components come from the
base disk.

## Build and package a library

Run the [Libtool example](examples/libtool.sh) in a fresh writable directory.
It uses LT_INIT, builds a C library, links a client and prints `answer = 42`.

```sh
sh /usr/share/doc/libtool/example.sh
cd demo-build
make install DESTDIR=/tmp/stage
make dist
tar -tf demo-1.0.tar.gz
```

TinyCC generates Make dependency files with `-MD` or `-MMD`. Automake
detects the gcc3 dependency style and uses the generated files for
incremental rebuilds. Editing answer.h and running make rebuilds the
library and relinks demo.exe. EFS timestamps have one-second resolution.

## Native toolchain scope

The native Libtool configuration targets C with TinyCC. It uses
`tcc -ar rcs` to create indexed archives and defaults to static libraries
so programs run directly from the build directory. To build native shared
libraries, configure with `--prefix=/usr --libdir=/usr/lib64 --enable-shared`.
Install the .dynll in the loader search path before running the linked
program. EDOS does not use Unix wrapper scripts or rpath relinking.
Other compiler tags, libltdl builds and cross-host Libtool probes are
unverified.

The developer disk includes a zlib gzip stream filter for Automake's
default tar.gz recipes. Other compression formats, project-specific
macros and external libraries may need additional packages. GNU Make
supports parallel jobs with `-j`. This build omits recursive jobserver
coordination, Guile and loadable Make plugins.
