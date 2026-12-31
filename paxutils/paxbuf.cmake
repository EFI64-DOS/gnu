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

