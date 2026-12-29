// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Freestanding EDOS x64 ABI. No runtime archive or startup objects.
typedef long long word;
typedef unsigned long long size_t;
typedef int bool;
enum { false, true };
#define NULL ((void *)0)
word gate(word op, word a, word b, word c);
__asm__(".text\n.globl gate\ngate:\nmov %rdx,%r10\nmov %r8,%rdx\nmov %r9,%r8\nmov %rcx,%rax\nsyscall\nret\n");
enum { SYS_ERROR=6, OPEN=8, WRITE=10, CLOSE=12, UNLINK=36, EXIT_GROUP=84, TLS=87 };
static void finish(int status) {
    gate(EXIT_GROUP,status,0,0);
    for (;;) {}
}
static int output(int fd,const char *p,size_t n) {
    while (n) {
        word count=gate(WRITE,fd,(word)p,n);
        if (count<=0 || count>n) return 0;
        p+=count;
        n-=count;
    }
    return 1;
}

size_t strlen(const char *s) {
    const char *p=s;
    while (*p) p++;
    return p-s;
}
void *memcpy(void *d,const void *s,size_t n) {
    char *p=d;
    const char *q=s;
    while (n--) *p++=*q++;
    return d;
}
void *memset(void *d,int c,size_t n) {
    char *p=d;
    while (n--) *p++=c;
    return d;
}
static char *memchr(const char *p,int c,size_t n) {
    for (;n;n--,p++) if (*p==c) return (char *)p;
    return NULL;
}
static char *memrchr(const char *p,int c,size_t n) {
    while (n) if (p[--n]==c) return (char *)p+n;
    return NULL;
}
static char *strchr(const char *p,int c) {
    return memchr(p,c,strlen(p)+1);
}
static int lower(int c) { return c>='A' && c<='Z' ? c+32:c; }
static int strncmp(const char *a,const char *b,size_t n) {
    for (;n;n--,a++,b++) if (!*a || *a!=*b) return *a-*b;
    return 0;
}
static int c_strncasecmp(const char *a,const char *b,size_t n) {
    for (;n;n--,a++,b++) if (!*a || lower(*a)!=lower(*b)) return lower(*a)-lower(*b);
    return 0;
}
static int c_isspace(int c) { return c==' ' || (c>=9 && c<=13); }
static int c_isdigit(int c) { return c>='0' && c<='9'; }
static int letter(int c) { return lower(c)>='a' && lower(c)<='z'; }
#define SCHEME_CHAR(c) (letter(c) || c_isdigit(c) || strchr("+-.",c))
#define _(s) s
#define APPEND(p,s) do { size_t len=strlen(s); memcpy(p,s,len); p+=len; } while (0)

// One bounded scratch arena per HTTP response.
static size_t used;
static unsigned char pool[256*1024];
static void *xmalloc(size_t n) {
    if (n>sizeof pool-used) finish(4);
    void *p=pool+used;
    used+=(n+7)&~7ULL;
    return memset(p,0,n);
}
#define xnew0(t) xmalloc(sizeof(t))
#define DO_REALLOC(a,sz,count,t) do { \
    if ((count)>(sz)) { \
        int cap=(sz)?2*(sz):16; \
        t *fresh=xmalloc(cap*sizeof(t)); \
        if (sz) memcpy(fresh,a,(sz)*sizeof(t)); \
        (a)=fresh; (sz)=cap; \
    } \
} while (0)
static char *strdupdelim(const char *p,const char *end) {
    return memcpy(xmalloc(end-p+1),p,end-p);
}
static char *xstrdup(const char *s) { return strdupdelim(s,s+strlen(s)); }
