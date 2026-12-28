// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <stdio_ext.h>
#define oprintf printf
#define c_isdigit(c) isdigit((unsigned char)(c))
#define STP_BLKSIZE(st) 4096
static void *xnmalloc(size_t n,size_t size) {
    if (size && n > SIZE_MAX / size) xalloc_die();
    return xmalloc(n * size);
}

static void *grow_buffers(void *old,idx_t *used,idx_t limit,size_t size) {
    idx_t n = *used >= limit/2 ? limit : *used * 2 + 1;
    if (n <= *used || n > PTRDIFF_MAX / size) xalloc_die();
    void *p = realloc(old, n * size);
    if (!p) xalloc_die();
    *used = n;
    return p;
}

static uintmax_t parse_count(const char *s, const char *message) {
    char *end;
    if (!c_isdigit(*s)) error(1,0,"%s: %s",message,s);
    uintmax_t n = strtoull(s,&end,10);
    if (!*end) return n;
    const char *units = "KMGTPEZYRQ";
    const char *suffix = strchr(units,toupper((unsigned char)*end));
    int base = 1024, power = 1;
    if (!strcmp(end,"b")) base = 512;
    else {
        if (!suffix) error(1,0,"%s: %s",message,s);
        power = 1 + (suffix - units);
        if (!strcmp(end+1,"B")) base = 1000;
        else if (end[1] && strcmp(end+1,"iB")) error(1,0,"%s: %s",message,s);
    }
    while (power--) {
        if (n > UINTMAX_MAX/base) return UINTMAX_MAX;
        n *= base;
    }
    return n;
}
