# The tools share the EDOS ABI and selected Gnulib modules.
add_subdirectory(gnulib)
add_subdirectory(coreutils)
add_subdirectory(bash)

function(gnu_tool name)
    add_executable(gnu_${name} ${ARGN})
    target_link_libraries(gnu_${name} PRIVATE EFI64DOS::runtime)
    target_compile_options(gnu_${name} PRIVATE -Os -U_MSC_VER)
    set_target_properties(gnu_${name} PROPERTIES OUTPUT_NAME "${name}.exe")
    add_dependencies(gnu_${name} host-tcc)
    add_dependencies(gnu_commands gnu_${name})
endfunction()
add_subdirectory(gawk)
add_subdirectory(sed)
add_subdirectory(grep)
add_subdirectory(wget)

option(EFI64DOS_BUILD_GCC "Enable optional source-built GCC cross compiler" OFF)
if(EFI64DOS_BUILD_GCC)
    set(EFI64DOS_GCC_WORK "${CMAKE_CURRENT_BINARY_DIR}/cross" CACHE PATH "GCC build directory without spaces")
    foreach(component gmp mpfr mpc isl gcc)
        add_subdirectory("${component}")
    endforeach()
    add_custom_target(gnu-cross-gcc
        COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/gcc/build-cross.py" "${EFI64DOS_GCC_WORK}"
        USES_TERMINAL VERBATIM)
endif()

option(EFI64DOS_BUILD_BINUTILS "Build optional GNU COFF tools with EDOS ld output" OFF)
if(EFI64DOS_BUILD_BINUTILS)
    add_subdirectory(binutils)
endif()
