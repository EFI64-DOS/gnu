// SPDX-License-Identifier: GPL-3.0-or-later
#include <nproc.h>
#define XTOINT_MAX_QUIET 1

// GNU nproc treats positive overflow as the maximum possible exclusion.
static uintmax_t xnumtoumax(const char *s,int base,uintmax_t min,uintmax_t max,
                           const char *suffix,const char *msg,int code,int flags) {
    const char *p=s;
    while(isspace((unsigned char)*p)) ++p;
    char *end;
    errno=0;
    uintmax_t n=strtoumax(p,&end,base);
    if(*p=='-' || end==p || *end || n<min) error(EXIT_FAILURE,0,"%s: %s",msg,s);
    return errno==ERANGE || n>max ? max : n;
}
