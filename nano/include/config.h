#pragma once
#define VERSION "9.4"
#define PACKAGE "nano"
#define HAVE_LIMITS_H 1
#define NANO_TINY 1
#define ENABLE_HELP 1
#define NANO_REG_EXTENDED REG_EXTENDED
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <strings.h>
#include <sys/types.h>
#include <curses.h>
#undef ALT_LEFT
#undef ALT_RIGHT
#undef ALT_UP
#undef ALT_DOWN
#undef ALT_HOME
#undef ALT_END
#define PACKAGE_STRING "GNU nano " VERSION
#define ENABLE_MULTIBUFFER 1
char *strcasestr(const char *, const char *);

/* PDCurses reads through the blocking DOS console. Nano's optional burst
 * read must return immediately. The outer loop reads the next queued key. */
static inline int nano_key(WINDOW *win) {
    if (is_nodelay(win)) return ERR;
    int key = wgetch(win);
    return key == 10 ? KEY_ENTER : key;
}
#define wgetch(win) nano_key(win)

#include <stdarg.h>
