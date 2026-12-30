// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <time.h>
#include <os_api.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

struct __dirstream { int pos,n; struct dirent entry; char slots[]; };
DIR *opendir(const char *path) {
#ifdef EDOS_DIR_DOT_ENTRIES
    const int extra=2;
#else
    const int extra=0;
#endif
    for(int cap=32;cap<=1024;cap*=2) {
        DIR *d=calloc(1,sizeof *d+(cap+extra)*256);
        if(!d)return NULL;
        int n=efi64dos_syscall(SYS_LIST_NAMES,(uintptr_t)path,(uintptr_t)d->slots,cap);
        if(n<0) {free(d);errno=efi64dos_syscall(SYS_ERROR,0,0,0);return NULL;}
        if(n<cap) {
            d->n=n;
#ifdef EDOS_DIR_DOT_ENTRIES
            // The EDOS snapshot may omit dot entries or include them on FAT.
            int dot=0,parent=0;
            for(int i=0;i<n;i++) {
                const char *name=d->slots+256*i;
                if(!strcmp(name,".")) dot=1;
                if(!strcmp(name,"..")) parent=1;
            }
            if(!dot) strcpy(d->slots+256*d->n++,".");
            if(!parent) strcpy(d->slots+256*d->n++,"..");
#endif
            return d;
        }
        free(d);
    }
    errno=EOVERFLOW;return NULL;
}
struct dirent *readdir(DIR *d) {
    if(d->pos==d->n)return NULL;
    strcpy(d->entry.d_name,d->slots+256*d->pos++);
    d->entry.d_ino=d->pos;
    d->entry.d_reclen=sizeof d->entry;
    return &d->entry;
}
int closedir(DIR *d) {free(d);return 0;}
