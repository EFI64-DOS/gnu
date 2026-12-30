# EFI64-DOS GCC 17 and GNU binutils

Use Setup to install the native compilers, static runtime, headers and tools.
Setup verifies both parts of the EDT1 file tree (f00 and f01) with its pinned SHA-256.

## Corresponding source

Use the following component revisions and the accompanying upstream source links.
Follow the GNU README to build gcc-guest and stage the guest-gcc component.
Run `python3 system/tools/package_tree.py STAGE OUTPUT --gcc` from the workspace.
The matching build scripts and SDK source are also distributed in SOURCE.TXZ
on the [0.1.3 installer](https://github.com/EFI64-DOS/system/releases/tag/installer-0.1.3).

The combined compiler programs and GNU binutils use GPLv3 or later.
See COPYING3, COPYING.LESSERv3, COPYING.RUNTIME and NOTICES.txt. The GCC
Runtime Library Exception applies to upstream files carrying that notice.
The EFI64-DOS startup and directory adapters retain their separate dual
GPL terms. Do not assume the exception covers those objects.

- [gnu](https://github.com/EFI64-DOS/gnu/tree/6c7c08c2538081bc96fcc8a70d854b9b189688b4)
- [musl-libc](https://github.com/EFI64-DOS/musl-libc/tree/2a86f6e15d0d48d355c35d6b532d993385ed234e)
- [shared](https://github.com/EFI64-DOS/shared/tree/a2b487c8a2c3bf499f04a1b95918c82cd575b1f6)
- [legacy](https://github.com/EFI64-DOS/legacy/tree/e0f35070c88f80cdf4220412621666c332dd0b30)
- [tinycc](https://github.com/EFI64-DOS/tinycc/tree/d4b90ba1d4d3bd41ddc2d0772b9f57d1f89822c3)
- [qemu](https://github.com/EFI64-DOS/qemu/tree/67ec5f7cd58e9e5e2e523606df8bca68a514fe5e)
- [runit](https://github.com/EFI64-DOS/runit/tree/59caa21e1253611850d53bd852bc801595600b1a)
- [kernel](https://github.com/EFI64-DOS/kernel/tree/f3e105e29a1aa1bddd2b060e739d12ab20925d71)
- [zlib](https://github.com/EFI64-DOS/zlib/tree/8f552e591e0ce23260f3dade07060ec23cd67473)
- [system](https://github.com/EFI64-DOS/system/tree/5592729b56885a013db9f82fb0a09615cf9a0641)
- gcc https://gcc.gnu.org/git/gcc.git at 68c08a416bea17e418f009d41783c4b4ef2a7e9e

- gmp https://github.com/gmp-mirror/gmp at 4b3b66d3328e390af894b97e0438aed90c3305be

- mpfr https://gitlab.inria.fr/mpfr/mpfr.git at bba6d52556c33e59215134e0794998ada1228cbd

- mpc http://gitlab.inria.fr/mpc/mpc at d5ef182c460907d5b67e801a5e9c40f051a179d1

- isl https://repo.or.cz/isl.git at 25b46fc04276dbef3cacea2dae01d3c57f46a5a2

The system build files and SDK are also available in SOURCE.TGZ on the associated EFI64-DOS/system installer release. See COPYING3 and NOTICES.txt for license terms.
- binutils https://sourceware.org/git/binutils-gdb.git at b489d4e779a04f08cfe00f9cea32d44270195e07
