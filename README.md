# Native GCC C and C++ compilers for EFI64-DOS

Install using Setup. The gcc, cc, cpp, g++ and c++ commands invoke CC1.EXE or CC1PLUS.EXE and the matching /bin/TCC.EXE by default. Install GNU binutils through Setup to use -fuse-ld=bfd.

For freestanding C++ use `g++ hello.cpp -o hello.exe`. The package does not include libstdc++, RTTI or exceptions.

## Corresponding source and build instructions

Build the gcc-guest target as documented in the GNU README with LLVM 23. The pinned upstream revisions and download URLs are in the component CMakeLists.txt files.

- [gnu](https://github.com/EFI64-DOS/gnu/tree/2394ab0d376fe17d0e88547f248658e09c0f2b48)

- [musl-libc](https://github.com/EFI64-DOS/musl-libc/tree/f77f694bec1b4ff3d2e9f504a397f4e2593b1cd0)

- [tinycc](https://github.com/EFI64-DOS/tinycc/tree/fe7f9cb5924a39ef480b2774bb1b80bf71185a60)

- [shared](https://github.com/EFI64-DOS/shared/tree/8e922d4a514ef7768b2eff34cc6dddc0de5e452e)

- [legacy](https://github.com/EFI64-DOS/legacy/tree/d248de20e8d0e05188b3a78cd3b546ef86a01241)

- [qemu](https://github.com/EFI64-DOS/qemu/tree/752aa0806abb47804497e480af72312d538773ca)

- [kernel](https://github.com/EFI64-DOS/kernel/tree/308ce3cb6da9784098c082f679b7f985577e81d4)

- [openssl](https://github.com/EFI64-DOS/openssl/tree/69c18fb64544077ed549f2e44c6b424951714e01)

- [runit](https://github.com/EFI64-DOS/runit/tree/01628e24501f5ca8e252ca0d4915f182e3db5b8c)

- gcc https://gcc.gnu.org/git/gcc.git at 68c08a416bea17e418f009d41783c4b4ef2a7e9e

- gmp https://github.com/gmp-mirror/gmp at 4b3b66d3328e390af894b97e0438aed90c3305be

- mpfr https://gitlab.inria.fr/mpfr/mpfr.git at bba6d52556c33e59215134e0794998ada1228cbd

- mpc http://gitlab.inria.fr/mpc/mpc at d5ef182c460907d5b67e801a5e9c40f051a179d1

- isl https://repo.or.cz/isl.git at 25b46fc04276dbef3cacea2dae01d3c57f46a5a2

The system build files and SDK are also available in SOURCE.TGZ on the associated EFI64-DOS/system installer release. See COPYING3 and NOTICES.txt for license terms.
