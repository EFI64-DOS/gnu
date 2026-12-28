// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <limits.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <regex.h>
#include "../../gnulib/upstream/lib/idx.h"
#define _GL_INLINE_HEADER_BEGIN
#define _GL_INLINE_HEADER_END
#define _GL_INLINE static inline
#define _GL_EXTERN_INLINE static inline
#define _GL_ATTRIBUTE_FORMAT_PRINTF_STANDARD(a,b)
#define _GL_ARG_NONNULL(x)
#define _GL_ATTRIBUTE_MALLOC
#define _GL_ATTRIBUTE_PURE
#define FLEXIBLE_ARRAY_MEMBER
#define gettext(s) (s)
#define ngettext(s,t,n) ((n)==1?(s):(t))
#define bindtextdomain(a,b) ((void)0)
#define textdomain(a) ((void)0)
#define PACKAGE "sed"
#define Version "a179e7a (EFI64-DOS)"
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define ckd_add(p,a,b) __builtin_add_overflow(a,b,p)
#define ckd_mul(p,a,b) __builtin_mul_overflow(a,b,p)
#define nullptr NULL
#define c_isdigit isdigit
#define c_isblank isblank
#define c_isxdigit isxdigit
#define c_isalpha isalpha
#define c_isspace isspace
#define c32toupper toupper
#define c32tolower tolower
#define c32isprint isprint
#define ignore_value(x) ((void)(x))
#define O_BINARY 0
#define set_binary_mode(a,b) (0)
struct localeinfo { bool multibyte; };
static inline void init_localeinfo(struct localeinfo *l) { l->multibyte=false; }
typedef struct {int ch,len,err;} mcel_t;
static inline mcel_t mcel_scan(const char *p,const char *end) {
    return (mcel_t){p<end?(unsigned char)*p:0,p<end,0};
}
#include <stdarg.h>
struct re_registers {int num_regs; regoff_t start[10],end[10];};
extern const char *program_name;
#define set_program_name(s) (program_name=(s))
struct obstack {struct obstack *next;};
static inline void *obstack_alloc(struct obstack *head,size_t n) {
    struct obstack *p=calloc(1,sizeof(*p)+n);
    if(!p)exit(4);
    p->next=head->next;head->next=p;
    return p+1;
}
#define obstack_init(p) ((p)->next=NULL)
static inline void obstack_free(struct obstack *p,void *unused) {
    while(p->next) {struct obstack *q=p->next;p->next=q->next;free(q);}
}
static inline void *xmalloc(size_t n) {
    void *p=malloc(n?n:1); if(!p)exit(4); return p;
}
#define ximalloc xmalloc
static inline void *xzalloc(size_t n) {return memset(xmalloc(n),0,n);}
static inline void *xnmalloc(size_t n,size_t size) {
    if(size && n>SIZE_MAX/size)exit(4);
    return xmalloc(n*size);
}
static inline void *xpalloc(void *old,idx_t *len,idx_t add,idx_t limit,idx_t size) {
    if(limit<0 || limit>PTRDIFF_MAX/size)limit=PTRDIFF_MAX/size;
    if(*len>limit-add)exit(4);
    idx_t n=*len+MAX(add,MIN(limit-*len,*len/2+16));
    void *p=realloc(old,n*size);
    if(!p)exit(4);
    *len=n;
    return p;
}
#include <stdio_ext.h>
#include <sys/stat.h>
#define PACKAGE_NAME "GNU sed"
#define PACKAGE_BUGREPORT "bug-sed@gnu.org"
#define _GL_UNUSED
#define MCEL_LEN_MAX 1
#define c32isblank isblank
#define streq(a,b) (!strcmp(a,b))
#define XNMALLOC(n,t) xnmalloc(n,sizeof(t))
#define xalloc_die() exit(4)
#define fwriting __fwriting
#define quotearg_n_style_colon(n,style,s) ((char *)(s))
#define version_etc(f,p,pkg,v,...) fprintf(f,"%s (%s) %s\n",p,pkg,v)
static inline char *xstrdup(const char *s) {return strcpy(xmalloc(strlen(s)+1),s);}
static inline void *xmemdup(const void *p,size_t n) {return memcpy(xmalloc(n),p,n);}
static inline char *fread_file(FILE *f,int flags,size_t *len) {
    char *buf=NULL;
    idx_t cap=0;
    *len=0;
    for(;;) {
        buf=xpalloc(buf,&cap,4097,-1,1);
        size_t n=fread(buf+*len,1,4096,f);
        *len+=n;
        if(n<4096)break;
    }
    if(ferror(f)) {free(buf);return NULL;}
    buf[*len]=0;
    return buf;
}
static inline char *read_file(const char *path,int flags,size_t *len) {
    FILE *f=fopen(path,"rb");
    if(!f)return NULL;
    char *s=fread_file(f,flags,len);
    fclose(f);
    return s;
}
#define c32isspace isspace
#define c_toupper toupper
#define unreachable() abort()
#define PACKAGE_VERSION Version
