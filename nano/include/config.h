#pragma once
#define VERSION "9.4"
#define PACKAGE "nano"
#define HAVE_LIMITS_H 1
#define NANO_TINY 1
#ifndef DISABLE_NANO_HELP
#define ENABLE_HELP 1
#endif
#define NANO_REG_EXTENDED REG_EXTENDED
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <strings.h>
#include <sys/types.h>
#include <curses.h>
#define PACKAGE_STRING "GNU nano " VERSION
#ifndef DISABLE_NANO_MULTIBUFFER
#define ENABLE_MULTIBUFFER 1
#endif
char *strcasestr(const char *, const char *);

#include <stdarg.h>
