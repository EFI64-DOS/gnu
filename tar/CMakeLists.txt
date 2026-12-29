prepare_source(tar praiskup/tar 594786873bc30b7644ffe07b23a1982926efbdfe src/tar.c)
set(src "${CMAKE_CURRENT_SOURCE_DIR}/upstream/src")
set(core "${CMAKE_CURRENT_BINARY_DIR}/gnu-tar.inc")
add_custom_command(OUTPUT "${core}"
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/prepare.py" "${src}" "${core}"
    DEPENDS prepare.py "${src}/list.c" "${src}/create.c" "${src}/suffix.c"
    VERBATIM)
add_custom_target(tar-core DEPENDS "${core}")
add_dependencies(pax1 tar-core)
target_sources(pax1 PRIVATE src/blocks.c "${core}")
target_include_directories(pax1 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
add_executable(gnu_tar src/main.c)
set_target_properties(gnu_tar PROPERTIES OUTPUT_NAME tar.exe)
target_compile_options(gnu_tar PRIVATE -Os -U_MSC_VER)
target_link_libraries(gnu_tar PRIVATE pax1 edos_command_runtime)
add_dependencies(gnu_commands gnu_tar)
