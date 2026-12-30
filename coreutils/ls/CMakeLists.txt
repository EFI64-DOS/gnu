# GNU ls, including the upstream command parser, formatting and sorting.
set(gl "${CMAKE_CURRENT_SOURCE_DIR}/../../gnulib/upstream/lib")
get_filename_component(src "${CMAKE_CURRENT_SOURCE_DIR}/../upstream/src" ABSOLUTE)
set(out "${CMAKE_CURRENT_BINARY_DIR}")
configure_file("${gl}/obstack.in.h" obstack.h COPYONLY)
add_custom_command(OUTPUT "${out}/dircolors.h"
    COMMAND perl "${src}/dcgen" "${src}/dircolors.hin" > "${out}/dircolors.h"
    DEPENDS "${src}/dircolors.hin" "${src}/dcgen" VERBATIM)
# Import the upstream option validation helpers from the system.h umbrella.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}/system.h")
file(READ "${src}/system.h" system_header)
string(FIND "${system_header}" "static inline int\ngetenv_quoting_style" start)
string(FIND "${system_header}" "\n#endif" end REVERSE)
if(start LESS 0 OR end LESS_EQUAL start)
    message(FATAL_ERROR "Cannot locate GNU ls option helpers in system.h")
endif()
math(EXPR length "${end}-${start}")
string(SUBSTRING "${system_header}" ${start} ${length} options)
file(GENERATE OUTPUT "${out}/ls-options.h" CONTENT "${options}\n")
file(READ "${src}/ls.c" body)
string(FIND "${body}" "/* Gnulib includes." first)
string(FIND "${body}" "#include \"dircolors.h\"" last)
if(first LESS 0 OR last LESS_EQUAL first)
    message(FATAL_ERROR "Cannot locate GNU ls portability includes")
endif()
string(SUBSTRING "${body}" 0 ${first} head)
string(SUBSTRING "${body}" ${last} -1 tail)
# Apply the interactive default before parsing, so explicit --color wins.
string(REPLACE "  i = decode_switches (argc, argv);"
    "  print_with_color = edos_auto_color ();\n  i = decode_switches (argc, argv);"
    tail "${tail}")
file(GENERATE OUTPUT "${out}/ls.c" CONTENT "${head}#include \"port.h\"\n${tail}")
add_executable(gnu_ls "${out}/ls.c" "${out}/dircolors.h" "${src}/ls-ls.c" port.c
    ../../gnulib/src/posix.c ../../../tinycc/src/setjmp.S)
foreach(lib filemode filevercmp mpsort human hash next-prime obstack exitfail quotearg argmatch xstrtoumax mbswidth nstrftime)
    target_sources(gnu_ls PRIVATE "${gl}/${lib}.c")
endforeach()
set_target_properties(gnu_ls PROPERTIES OUTPUT_NAME ls.exe C_STANDARD 23)
target_include_directories(gnu_ls PRIVATE . "${out}" "${src}")
target_compile_definitions(gnu_ls PRIVATE EDOS_DIR_DOT_ENTRIES=1)
target_compile_options(gnu_ls PRIVATE -U_MSC_VER)
target_link_libraries(gnu_ls PRIVATE gnu_port)
add_dependencies(gnu_ls host-tcc)
add_dependencies(gnu_commands gnu_ls)
# Keep the single shared libc instance used by bundled commands.
foreach(symbol ioctl isalnum iscntrl isprint localeconv mbrtoc32 sigaction sigprocmask wcwidth)
    target_link_options(commands_runtime PRIVATE "SHELL:-u ${symbol}")
endforeach()
