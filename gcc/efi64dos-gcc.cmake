# SPDX-License-Identifier: MIT
# GCC's mingw-w64 backend emits the AMD64 COFF objects consumed by edos-tcc.
find_program(EFI64DOS_GCC NAMES x86_64-w64-mingw32-gcc REQUIRED)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES EFI64DOS_GCC)
set(CMAKE_C_COMPILER "${EFI64DOS_GCC}")
set(CMAKE_C_FLAGS_INIT "-fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -mno-stack-arg-probe -mno-red-zone -mlong-double-64 -U__MINGW32__ -U__MINGW64__")
include("${CMAKE_CURRENT_LIST_DIR}/efi64dos-toolchain.cmake")
