#!/bin/sh.exe
# SPDX-License-Identifier: MIT
# Create a new project and run it entirely inside EFI64-DOS.
set -e
mkdir hello-build
cd hello-build
cat >configure.ac <<'END'
AC_INIT([hello],[1.0])
AM_INIT_AUTOMAKE([foreign])
AC_CONFIG_HEADERS([config.h])
AC_PROG_CC
AC_CONFIG_FILES([Makefile])
AC_OUTPUT
END
cat >Makefile.am <<'END'
bin_PROGRAMS = hello
hello_SOURCES = hello.c
END
cat >hello.c <<'END'
#include "config.h"
#include <stdio.h>
int main(void) { puts(PACKAGE_STRING); return 0; }
END
autoreconf -fi
./configure
make
./hello.exe
