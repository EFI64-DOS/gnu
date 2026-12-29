# Native GCC C compiler for EFI64-DOS

Install using Setup. GCC.EXE invokes CC1.EXE and the matching /bin/TCC.EXE by default. Install GNU binutils through Setup to use -fuse-ld=bfd.

## Corresponding source and build instructions

Build the gcc-guest target as documented in the GNU README with LLVM 23. The pinned upstream revisions and download URLs are in the component CMakeLists.txt files.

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

- gmp https://github.com/gmp-mirror/gmp at 4b3b66d3328e390af894b97e0438aed90c3305be

- mpfr https://gitlab.inria.fr/mpfr/mpfr.git at bba6d52556c33e59215134e0794998ada1228cbd

- mpc http://gitlab.inria.fr/mpc/mpc at d5ef182c460907d5b67e801a5e9c40f051a179d1

- isl https://repo.or.cz/isl.git at 25b46fc04276dbef3cacea2dae01d3c57f46a5a2

The system build files and SDK are also available in SOURCE.TGZ on the associated EFI64-DOS/system installer release. See COPYING3 and NOTICES.txt for license terms.
