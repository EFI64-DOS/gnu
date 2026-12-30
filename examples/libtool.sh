#!/bin/sh.exe
# SPDX-License-Identifier: MIT
set -e
mkdir demo-build
cd demo-build
cat >configure.ac <<'END'
AC_INIT([demo],[1.0])
AM_INIT_AUTOMAKE([foreign])
AC_CANONICAL_HOST
AC_PROG_CC
LT_INIT
AC_CONFIG_FILES([Makefile])
AC_OUTPUT
END
cat >Makefile.am <<'END'
lib_LTLIBRARIES = libdemo.la
libdemo_la_SOURCES = answer.c answer.h
bin_PROGRAMS = demo
demo_SOURCES = main.c
demo_LDADD = libdemo.la
END
echo '#define ANSWER 42' >answer.h
echo '#include "answer.h"
int answer(void) { return ANSWER; }' >answer.c
cat >main.c <<'END'
#include <stdio.h>
int answer(void);
int main(void) { printf("answer = %d\n", answer()); return 0; }
END
autoreconf -fi
./configure --prefix=/usr
make -j2
./demo.exe
