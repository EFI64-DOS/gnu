// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <modechange.h>
#include <stat-macros.h>
static mode_t mask=022;
static mode_t edos_mask(mode_t n) { mode_t old=mask; mask=n; return old; }
#define umask edos_mask

static int create_dirs(char *arg, struct mkdir_options *o) {
    char *path=strdup(arg);
    if(!path)xalloc_die();
    strip_trailing_slashes(path);
    char *p=path;
    if (o->make_ancestor_function)
        while(*p=='/')p++;
    else p+=strlen(p);
    for(;;) {
        char *slash=strchr(p,'/');
        if(slash)*slash=0;
        mode_t perm=slash ? 0777 & ~o->umask_ancestor : o->mode & ~mask;
        if(mkdir(path,perm)<0) {
            struct stat st;
            int e=errno;
            if(!o->make_ancestor_function || stat(path,&st) || !S_ISDIR(st.st_mode)) {
                error(0,e,"cannot create directory '%s'",path);free(path);return 1;
            }
        } else {
            announce_mkdir(path,o);
            if(!slash && o->mode_bits && chmod(path,perm)<0) {
                error(0,errno,"cannot set mode for '%s'",path);free(path);return 1;
            }
        }
        if(!slash)break;
        *slash='/';p=slash+1;
        while(*p=='/')p++;
    }
    free(path);return 0;
}
