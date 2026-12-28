// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <idx.h>
#include <stdio.h>
#include <stdlib.h>
static void *xmalloc(size_t n) {
    void *p=malloc(n);
    if(!p) {perror("malloc");exit(1);}
    return p;
}
static void *xnmalloc(size_t n,size_t size) {
    if(size && n>SIZE_MAX/size)exit(1);
    return xmalloc(n*size);
}
#define ximalloc xmalloc
