cmake_minimum_required(VERSION 3.24)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(efi64dos_nano LANGUAGES C)
    find_package(efi64dos CONFIG REQUIRED)
    include("${efi64dos_DIR}/Dependencies.cmake")
endif()
prepare_source(nano madnight/nano 1f4d391d5964fb50098dc911f2223e833845d8fa src/nano.c)
set(src upstream/src)
add_executable(NANO.EXE
    ${src}/chars.c ${src}/cut.c ${src}/files.c ${src}/global.c ${src}/help.c
    ${src}/move.c ${src}/nano.c ${src}/prompt.c ${src}/search.c ${src}/text.c
    ${src}/utils.c ${src}/winio.c src/port.c)
target_include_directories(NANO.EXE PRIVATE include)
target_compile_definitions(NANO.EXE PRIVATE HAVE_CONFIG_H=1 _DEFAULT_SOURCE=1)
target_compile_options(NANO.EXE PRIVATE -Os -Wno-braced-scalar-init)
target_link_libraries(NANO.EXE PRIVATE EFI64DOS::pdcurses)
