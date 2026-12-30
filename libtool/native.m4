dnl Native EDOS uses the compiler's integrated linker and archive indexer.
AC_REQUIRE([AC_PROG_CC])
AC_ARG_VAR([AR], [archive builder])
AC_ARG_VAR([RANLIB], [archive indexer])
: ${AR="tcc -ar"}
: ${RANLIB=:}
AC_SUBST([LIBTOOL_DEPS])
AC_CONFIG_COMMANDS([libtool], [
  test "$enable_static" = yes || test "$enable_shared" = yes || exit 1
  sed -e "s/^build_libtool_libs=.*/build_libtool_libs=$enable_shared/" \
      -e "s/^build_old_libs=.*/build_old_libs=$enable_static/" \
      "$ltmain" > libtool && chmod +x libtool || exit 1
], [ltmain='$ltmain'
enable_static='$enable_static'
enable_shared='$enable_shared'])
