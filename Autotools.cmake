add_subdirectory("${EFI64DOS_WORKSPACE}/perlpowertools" perlpowertools)
find_program(AUTOTOOLS_GNU_M4 NAMES m4 gm4 NAMES_PER_DIR HINTS /opt/homebrew/opt/m4/bin /usr/local/opt/m4/bin REQUIRED)
set(atroot "${CMAKE_BINARY_DIR}/autotools")
set(atgnu "${EFI64DOS_WORKSPACE}/gnu")
file(GLOB_RECURSE atinputs CONFIGURE_DEPENDS "${atgnu}/libtool/upstream/m4/*" "${atgnu}/libtool/upstream/libltdl/*" "${atgnu}/bootstrap/upstream/build-aux/*" "${atgnu}/libtool/upstream/build-aux/ltmain.in" "${atgnu}/libtool/upstream/libtoolize.in" "${atgnu}/libtool/*.py" "${atgnu}/libtool/*.sh" "${atgnu}/libtool/*.m4" "${EFI64DOS_WORKSPACE}/perlpowertools/upstream/bin/*" "${atgnu}/autoconf/upstream/bin/*" "${atgnu}/autoconf/upstream/lib/*"
    "${atgnu}/automake/upstream/bin/*" "${atgnu}/automake/upstream/lib/*" "${atgnu}/automake/upstream/m4/*")
add_custom_command(OUTPUT "${atroot}/guest.stamp"
    COMMAND python3 "${atgnu}/autotools.py" "${atroot}/stage" "${CMAKE_BINARY_DIR}/perl/stage"
        "$<TARGET_FILE:gnu_m4>" "$<TARGET_FILE:gnu_expr>" "${AUTOTOOLS_GNU_M4}"
    COMMAND python3 "${atgnu}/libtool/stage.py" "${atroot}/stage"
    COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:gnu_gzip>" "${atroot}/stage/usr/bin/gzip.exe"
    COMMAND "${CMAKE_COMMAND}" -E touch "${atroot}/guest.stamp"
    DEPENDS "${atgnu}/autotools.py" "${atgnu}/examples/autotools.sh" "${atgnu}/examples/libtool.sh" ${atinputs} perl-guest "${CMAKE_BINARY_DIR}/perl/guest.stamp" gnu_m4 gnu_expr gnu_make gnu_gzip VERBATIM)
add_custom_target(autotools-guest ALL DEPENDS "${atroot}/guest.stamp")
install(PROGRAMS "$<TARGET_FILE:gnu_make>" DESTINATION bin COMPONENT autotools EXCLUDE_FROM_ALL)
install(DIRECTORY "${atroot}/stage/" DESTINATION . COMPONENT autotools EXCLUDE_FROM_ALL)
