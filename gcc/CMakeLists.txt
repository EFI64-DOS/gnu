prepare_source(gcc https://gcc.gnu.org/git/gcc.git 68c08a416bea17e418f009d41783c4b4ef2a7e9e configure.ac)

# Optional native EDOS compiler. Reuse GCC's generated machine descriptions
# from the cross build, recompiling the actual compiler for the guest ABI.
file(STRINGS upstream/gcc/BASE-VER gcc_version LIMIT_COUNT 1)
add_executable(GCC.EXE EXCLUDE_FROM_ALL guest/driver.c)
target_link_libraries(GCC.EXE PRIVATE EFI64DOS::runtime)
target_compile_definitions(GCC.EXE PRIVATE GCC_VERSION="${gcc_version}")
add_dependencies(GCC.EXE host-tcc)
set(guest_dir "${CMAKE_CURRENT_SOURCE_DIR}/guest")
file(GLOB guest_sources CONFIGURE_DEPENDS "${guest_dir}/*.py" "${guest_dir}/*.cc")
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/CC1.EXE" "${CMAKE_BINARY_DIR}/CC1PLUS.EXE"
    COMMAND python3 "${guest_dir}/build.py" "${EFI64DOS_GCC_WORK}" "${CMAKE_BINARY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/native-cxx" ${GCC_ARGS}
    DEPENDS ${guest_sources} guest/port.c build-cross.py ../gnulib/src/directory.inc ../gnulib/src/posix.c ../gnulib/src/pipes.c
        "${EFI64DOS_WORKSPACE}/musl-libc/runtime/syscalls.c" efi64dos_musl
    USES_TERMINAL VERBATIM)
set(gcc_files "${CMAKE_BINARY_DIR}/CC1.EXE" "${CMAKE_BINARY_DIR}/CC1PLUS.EXE")
foreach(alias IN ITEMS CC CPP G++ C++)
    set(dest "${CMAKE_BINARY_DIR}/${alias}.EXE")
    add_custom_command(OUTPUT "${dest}"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:GCC.EXE>" "${dest}"
        DEPENDS GCC.EXE VERBATIM)
    list(APPEND gcc_files "${dest}")
endforeach()
set(runtime_dir "${CMAKE_CURRENT_BINARY_DIR}/runtime")
set(runtime_libs "${runtime_dir}/stage/usr/lib64/libgcc.a" "${runtime_dir}/stage/usr/lib64/libstdc++.a")
add_custom_command(OUTPUT ${runtime_libs}
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/runtime/build.py"
        "${EFI64DOS_GCC_WORK}" "${CMAKE_BINARY_DIR}" "${runtime_dir}"
    DEPENDS runtime/build.py runtime/features.h runtime/ctors.c runtime/directory.c ../gnulib/src/directory.inc "${CMAKE_BINARY_DIR}/CC1PLUS.EXE" efi64dos_musl
    USES_TERMINAL VERBATIM)
set_property(TARGET GCC.EXE PROPERTY RUNTIME_ARCHIVES "${runtime_libs}")
add_custom_target(gcc-guest DEPENDS ${runtime_libs} GCC.EXE ${gcc_files} tcc-guest)
set_property(TARGET gcc-guest PROPERTY EDOS_FILES "${gcc_files}")

# Standalone staging tree for an existing installation. Never install guest
# programs into a host SDK during an ordinary cmake --install.
install(FILES "$<TARGET_FILE:GCC.EXE>" ${gcc_files} DESTINATION bin
        COMPONENT guest-gcc EXCLUDE_FROM_ALL)
install(DIRECTORY "${runtime_dir}/stage/" DESTINATION .
        COMPONENT guest-gcc EXCLUDE_FROM_ALL)
install(FILES "$<TARGET_FILE:efi64dos_musl>" DESTINATION usr/lib64
        COMPONENT guest-gcc EXCLUDE_FROM_ALL)
