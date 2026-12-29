prepare_source(paxutils https://git.savannah.gnu.org/git/paxutils.git
    3af8e42a57e5ca12b2813122e60bfdc4ea48c648 paxlib/paxbuf.c)

# Apply the local stream fixes in the build tree, keeping upstream pristine.
set(source "${CMAKE_CURRENT_SOURCE_DIR}/upstream/paxlib/paxbuf.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
file(READ "${source}" buf)
string(REPLACE "#include <gettext.h>\n#include <system.h>\n#include <ialloc.h>"
    "#include \"port.h\"" buf "${buf}")
string(REPLACE "imalloc (" "malloc (" buf "${buf}")
string(REPLACE "nullptr" "NULL" buf "${buf}")
string(REPLACE "buf->record_size = record_size;" "buf->pos = 0;\n  buf->record_size = record_size;" buf "${buf}")
string(REPLACE "pax_io_status_t status;" "pax_io_status_t status = pax_io_success;" buf "${buf}")
# Never flush uninitialized bytes from the final partial record.
string(REPLACE "    status = flush_buffer (buf);\n  return buf->close"
    "    { buf->record_size = buf->pos; status = flush_buffer (buf); }\n  return buf->close" buf "${buf}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/paxbuf.c" CONTENT "${buf}")

add_library(pax1 SHARED src/archive.c src/stream.c "${CMAKE_CURRENT_BINARY_DIR}/paxbuf.c"
    $<TARGET_OBJECTS:user_zlib>)
target_include_directories(pax1 PRIVATE src upstream/paxlib "${EFI64DOS_WORKSPACE}/zlib/upstream")
target_compile_options(pax1 PRIVATE -Os -U_MSC_VER)
target_link_libraries(pax1 PRIVATE edos_command_runtime)
foreach(tool pax cpio)
    add_executable(gnu_${tool} src/main.c)
    set_target_properties(gnu_${tool} PROPERTIES OUTPUT_NAME "${tool}.exe")
    target_compile_definitions(gnu_${tool} PRIVATE TOOL="${tool}")
    target_link_libraries(gnu_${tool} PRIVATE pax1 edos_command_runtime)
    add_dependencies(gnu_commands gnu_${tool})
endforeach()
