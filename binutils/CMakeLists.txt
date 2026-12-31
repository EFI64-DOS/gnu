prepare_source(binutils https://sourceware.org/git/binutils-gdb.git b489d4e779a04f08cfe00f9cea32d44270195e07 configure)
set(EFI64DOS_BINUTILS_WORK "${CMAKE_CURRENT_BINARY_DIR}/cross" CACHE PATH "Binutils build directory without spaces")
set(work "${EFI64DOS_BINUTILS_WORK}")
set(artifacts "${work}/guest/libedoscrt.a")
foreach(name AS LD AR RANLIB NM SIZE STRINGS OBJCOPY STRIP OBJDUMP)
    list(APPEND artifacts "${work}/guest/${name}.EXE")
endforeach()
add_custom_command(OUTPUT "${work}/host.stamp"
    COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/build-host.sh" "${work}" ${BINUTILS_ARGS}
    COMMAND "${CMAKE_COMMAND}" -E touch "${work}/host.stamp"
    DEPENDS build-host.sh prepare.py edos-output.c "${EFI64DOS_WORKSPACE}/shared/include/edos.h"
    USES_TERMINAL VERBATIM)
add_custom_target(binutils-host DEPENDS "${work}/host.stamp")
add_custom_command(OUTPUT ${artifacts}
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/guest.py" "${work}" "${CMAKE_BINARY_DIR}"
    DEPENDS "${work}/host.stamp" guest.py compat.c ../gcc/guest/port.c ../gcc/guest/pack.py
        ../gnulib/src/posix.c ../gnulib/src/directory.inc ../gnulib/src/pipes.c
        "${EFI64DOS_WORKSPACE}/musl-libc/runtime/syscalls.c" efi64dos_musl
    USES_TERMINAL VERBATIM)
add_custom_target(binutils-guest DEPENDS ${artifacts})
set_property(TARGET binutils-guest PROPERTY EDOS_FILES "${artifacts}")
