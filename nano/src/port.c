// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <string.h>
#include <strings.h>


#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>

char *dirname(char *path) {
    char *last = NULL;
    for (char *p = path; *p; p++)
        if (*p == '/' || *p == '\\') last = p;
    if (!last) return ".";
    if (last == path || (last == path + 2 && path[1] == ':')) last++;
    *last = 0;
    return path;
}

char *realpath(const char *path, char *out) {
    struct stat st;
    if (stat(path, &st)) return NULL;
    return out ? strcpy(out, path) : strdup(path);
}

int access(const char *path, int mode) {
    (void)mode;
    struct stat st;
    return stat(path, &st);
}

int mkstemps(char *name, int suffix) {
    (void)name; (void)suffix;
    errno = ENOSYS;
    return -1;
}
