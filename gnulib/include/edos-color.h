// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static inline int edos_auto_color(void) {
    const char *term = getenv("TERM"), *off = getenv("NO_COLOR");
    return term && *term && strcmp(term, "dumb") && !(off && *off) && isatty(STDOUT_FILENO);
}
