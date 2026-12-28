# The existing GNU Wget port has its own EDOS startup and TLS IPC client.
add_executable(gnu_wget src/wget.c)
set_target_properties(gnu_wget PROPERTIES OUTPUT_NAME wget.exe)
target_compile_options(gnu_wget PRIVATE ${COMMON_CFLAGS} -Os -fno-builtin)
target_link_options(gnu_wget PRIVATE -nostdlib)
add_dependencies(gnu_wget host-tcc)
add_dependencies(gnu_commands gnu_wget)
