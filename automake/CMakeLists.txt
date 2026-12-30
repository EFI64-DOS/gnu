prepare_source(automake autotools-mirror/automake b22289d1a730ebcff5d59e1be6f6a5a73fc81ad8 bin/automake.in)
gnu_tool(gzip gzip.c)
target_link_libraries(gnu_gzip PRIVATE user_zlib)
