// SPDX-License-Identifier: GPL-3.0-or-later
#include <config.h>
#include "port.h"
#include <sys/utsname.h>

const char *program_name="ls";
void set_program_name(const char *path) { program_name=last_component(path); }
void close_stdout(void) {
    if (fflush(stdout) || ferror(stdout)) _exit(exit_failure);
}
void error(int code,int e,const char *fmt,...) {
    va_list ap;
    fprintf(stderr,"%s: ",program_name);
    va_start(ap,fmt);
    vfprintf(stderr,fmt,ap);
    va_end(ap);
    if(e) fprintf(stderr,": %s",strerror(e));
    fputc('\n',stderr);
    if(code) exit(code);
}
void emit_try_help(void) {fprintf(stderr,"Try '%s --help' for more information.\n",program_name);}
void emit_mandatory_arg_note(void) {
    puts("Mandatory arguments to long options are mandatory for short options too.");
}
void emit_size_note(void) {
    puts("\nSIZE is an integer and optional unit (example: 10K is 10*1024).\n"
         "Units are K,M,G,T,P,E,Z,Y,R,Q (powers of 1024) or KB,MB,... (powers of 1000).\n"
         "Binary prefixes can be used, too: KiB=K, MiB=M, and so on.");
}
void emit_ancillary_info(const char *name) {
    printf("GNU %s documentation <https://www.gnu.org/software/coreutils/>\n",name);
}
#ifdef EDOS_ENTRY_ONLY
_Noreturn void __assert_fail(const char *expr,const char *file,int line,const char *fn) {
    fprintf(stderr,"%s:%d: %s: %s\n",file,line,fn,expr);
    abort();
}
#endif
_Noreturn void xalloc_die(void) { error(0,ENOMEM,"allocation failed"); exit(exit_failure); }
void *xmalloc(size_t n) {
    void *p=malloc(n?n:1);
    if(!p) xalloc_die();
    return p;
}
char *xcharalloc(size_t n) {return xmalloc(n);}
void *xnmalloc(size_t n,size_t s) {
    size_t size;
    if(ckd_mul(&size,n,s)) xalloc_die();
    return xmalloc(size);
}
void *xinmalloc(idx_t n,idx_t s) {return xnmalloc(n,s);}
void *xmemdup(const void *p,size_t n) {return memcpy(xmalloc(n),p,n);}
char *xmemdup0(const void *p,size_t n) {
    if(n==SIZE_MAX) xalloc_die();
    char *q=xmalloc(n+1);
    memcpy(q,p,n);
    q[n]=0;
    return q;
}
char *xstrdup(const char *s) {return xmemdup0(s,strlen(s));}
void *xpalloc(void *p,idx_t *pn,idx_t inc,ptrdiff_t max,idx_t width) {
    idx_t need,bytes,cap;
    if(ckd_add(&need,*pn,inc) || (max>=0 && need>max)) xalloc_die();
    if(ckd_add(&cap,*pn,*pn/2+1) || cap<need) cap=need;
    if(max>=0 && cap>max) cap=max;
    if(ckd_mul(&bytes,cap,width)) xalloc_die();
    p=realloc(p,bytes);
    if(!p) xalloc_die();
    *pn=cap;
    return p;
}
uintmax_t xnumtoumax(const char *s,int base,uintmax_t min,uintmax_t max,const char *suffix,const char *msg,int code,int flags) {
    uintmax_t n;
    if(xstrtoumax(s,NULL,base,&n,suffix)!=LONGINT_OK || n<min || n>max)
        error(code,0,"%s: %s",msg,s);
    return n;
}
_Noreturn void xstrtol_fatal(enum strtol_error e,int i,int c,const struct option *opts,const char *s) {
    error(0,0,"invalid --%s argument: %s",opts[i].name,s);
    exit(exit_failure);
}
char *umaxtostr(uintmax_t n,char *buf) {sprintf(buf,"%ju",n);return buf;}
char *timetostr(time_t n,char *buf) {sprintf(buf,"%jd",(intmax_t)n);return buf;}
char *file_name_concat(const char *dir,const char *file,char **base) {
    size_t n=strlen(dir);
    char *out=xmalloc(n+strlen(file)+2);
    memcpy(out,dir,n);
    if(n && dir[n-1]!='/') out[n++]='/';
    if(base) *base=out+n;
    strcpy(out+n,file);
    return out;
}
char *areadlink_with_size(const char *file,size_t size) {
    char data[256];
    ssize_t n=readlink(file,data,sizeof data);
    return n<0?NULL:xmemdup0(data,n);
}
char *canonicalize_filename_mode(const char *file,int mode) {
    char full[256];
    if(efi64dos_syscall(SYS_RESOLVE,(uintptr_t)file,(uintptr_t)full,0)<0) {
        errno=efi64dos_syscall(SYS_ERROR,0,0,0);
        return NULL;
    }
    return xstrdup(strncmp(full,"C:",2)?full:full+2);
}
// EDOS directory streams hold snapshots. GNU ls falls back to stat(path).
int dirfd(DIR *dir) {errno=ENOTSUP; return -1;}
char *xgethostname(void) {
    struct utsname u;
    return uname(&u)?NULL:xstrdup(u.nodename);
}
// No extended ACLs or security contexts on EDOS volumes.
int file_has_aclinfo(const char *path,struct aclinfo *ai,int flags) {
    *ai=(struct aclinfo){.scontext="?",.scontext_err=ENOTSUP};
    ai->buf=ai->u._gl_acl_ch;
    return 0;
}
bool acl_errno_valid(int e) {return e!=ENOTSUP && e!=ENOSYS && e!=ENODATA;}
char *getuser(uid_t id) {
    struct passwd *pw=getpwuid(id);
    return pw?pw->pw_name:NULL;
}
char *getgroup(gid_t id) {
    static char line[512];
    FILE *f=fopen("/etc/group","r");
    if(f) {
        while(fgets(line,sizeof line,f)) {
            char *p=line;
            strsep(&p,":");
            strsep(&p,":");
            if(p && strtoul(p,NULL,10)==id) {fclose(f);return line;}
        }
        fclose(f);
    }
    return id?NULL:"root";
}

// EDOS musl exposes C.UTF-8 and a single process-local time zone.
#define FLEXIBLE_ARRAY_MEMBER
#include <time-internal.h>
const char *locale_charset(void) {return "UTF-8";}
const char *gl_locale_name_unsafe(int category,const char *name) {return setlocale(category,NULL);}
timezone_t set_tz(timezone_t tz) {
    if(tz==local_tz) return local_tz;
    errno=ENOTSUP;
    return NULL;
}
bool revert_tz(timezone_t tz) {
    if(tz==local_tz) return true;
    errno=ENOTSUP;
    return false;
}
