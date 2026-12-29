# GNU binutils for EFI64-DOS

Select GNU binutils in Setup to install the ten tools under /bin and libedoscrt.a under /usr/lib64. Install GCC separately for C compilation with gcc -fuse-ld=bfd.

## Corresponding source

Build the binutils-guest target using LLVM 23 as documented in the GNU README.
The port uses [upstream binutils-gdb](https://sourceware.org/git/?p=binutils-gdb.git;a=commit;h=b489d4e779a04f08cfe00f9cea32d44270195e07) at b489d4e779a04f08cfe00f9cea32d44270195e07. See COPYING3 and NOTICES.txt.
System build scripts and the matching SDK are included in SOURCE.TGZ on the installer ISO.

- [gnu](https://github.com/EFI64-DOS/gnu/tree/3282e9f13c9b4f2e49684d830ba939c64705a666)

- [musl-libc](https://github.com/EFI64-DOS/musl-libc/tree/87d22d1db0427df4d9f7c06bc457d875c2259ebc)

- [tinycc](https://github.com/EFI64-DOS/tinycc/tree/fe7f9cb5924a39ef480b2774bb1b80bf71185a60)

- [shared](https://github.com/EFI64-DOS/shared/tree/cecf14e44357768ca47a5072db964ee55735293d)

- [legacy](https://github.com/EFI64-DOS/legacy/tree/ad1493b3439c1c3451b6cbcb02556d7bfee22c38)

- [qemu](https://github.com/EFI64-DOS/qemu/tree/7aa574de113ee4eca6d31feea6a29b2017e83d8d)

- [kernel](https://github.com/EFI64-DOS/kernel/tree/90d3f934484bb3bdcda2981f2fccce464a0af5a9)

- [openssl](https://github.com/EFI64-DOS/openssl/tree/97ac9dfe89b566bc50c90110b268162342dec4e6)

- [runit](https://github.com/EFI64-DOS/runit/tree/01628e24501f5ca8e252ca0d4915f182e3db5b8c)

- gcc https://gcc.gnu.org/git/gcc.git at 68c08a416bea17e418f009d41783c4b4ef2a7e9e

