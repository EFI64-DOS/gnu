// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include <errno.h>
#include <sys/stat.h>
#include <signal.h>
#include <dirent.h>

int exit_failure=1;
const char *program_name="m4";

void verror_at_line(int status,int err,const char *file,unsigned line,const char *fmt,va_list ap) {
    fprintf(stderr,"%s:",program_name);
    if(file) fprintf(stderr,"%s:%u:",file,line);
    fputc(' ',stderr);
    vfprintf(stderr,fmt,ap);
    if(err) fprintf(stderr,": %s",strerror(err));
    fputc('\n',stderr);
    if(status) exit(status);
}
void error(int status,int err,const char *fmt,...) {
    va_list ap;
    va_start(ap,fmt);
    verror_at_line(status,err,NULL,0,fmt,ap);
    va_end(ap);
}
void close_stdin(void) {
    if(fflush(stdout) || ferror(stdout)) _exit(exit_failure);
}
void emit_bug_reporting_address(void) {
    printf("Report bugs to <%s>.\n%s\n",PACKAGE_BUGREPORT,PACKAGE_URL);
}
void version_etc(FILE *out,const char *prog,const char *name,const char *v,...) {
    fprintf(out,"%s (%s) %s\nCopyright (C) 2026 Free Software Foundation, Inc.\n"
            "License GPLv3+: GNU GPL version 3 or later <https://gnu.org/licenses/gpl.html>.\n"
            "This is free software. There is NO WARRANTY.\nWritten by ",prog,name,v);
    va_list ap;
    va_start(ap,v);
    const char *p;
    int i=0;
    while((p=va_arg(ap,const char *))) fprintf(out,"%s%s",i++?", ":"",p);
    va_end(ap);
    fputs(".\n",out);
}
char *strsignal(int sig) {
    static char msg[32];
    snprintf(msg,sizeof msg,"signal %d",sig);
    return msg;
}
_Noreturn void xalloc_die(void) {
    fputs("m4: memory exhausted\n",stderr);
    exit(exit_failure);
}
void *xmalloc(size_t n) {
    void *p=malloc(n?n:1);
    if(!p) xalloc_die();
    return p;
}
void *xpalloc(void *p,idx_t *count,idx_t incr,idx_t limit,idx_t size) {
    if(size<=0 || incr<0) xalloc_die();
    idx_t max=PTRDIFF_MAX/size;
    if(limit>=0 && limit<max) max=limit;
    if(*count>max-incr) xalloc_die();
    idx_t add=MAX(incr,*count/2+16);
    *count+=MIN(add,max-*count);
    p=realloc(p,*count*size);
    if(!p) xalloc_die();
    return p;
}
void *ximemdup0(const void *s,idx_t n) {
    char *p=xmalloc((size_t)n+1);
    memcpy(p,s,n);
    p[n]=0;
    return p;
}
char *xasprintf(const char *fmt,...) {
    char *p;
    va_list ap;
    va_start(ap,fmt);
    if(vasprintf(&p,fmt,ap)<0) xalloc_die();
    va_end(ap);
    return p;
}
void *memchr2(const void *s,int a,int b,size_t n) {
    const unsigned char *p=s;
    for(;n;n--,p++) if(*p==(unsigned char)a || *p==(unsigned char)b) return (void*)p;
    return NULL;
}
char *file_name_concat(const char *dir,const char *base,char **tail) {
    char *s=xasprintf("%s/%s",dir,base);
    if(tail) *tail=s+strlen(dir)+1;
    return s;
}
char *quotearg_n_style(int n,int style,const char *s) {
    static char *slots[4];
    if(n<0 || n>=4) abort();
    free(slots[n]);
    if(style==1 && !strpbrk(s," \t\n'\":")) return slots[n]=strdup(s);
    char *p=slots[n]=xmalloc(4*strlen(s)+3);
    *p++=39;
    for(;*s;s++) {
        if(*s==39) {memcpy(p,"'\\''",4);p+=4;}
        else *p++=*s;
    }
    *p++=39;*p=0;
    return slots[n];
}
size_t quotearg_buffer(char *buf,size_t cap,const char *s,size_t n,const struct quoting_options *opts) {
    if(n==SIZE_MAX) n=strlen(s);
    size_t len=0;
    for(size_t i=0;i<n;i++) {
        char c=s[i];
        if(c=='\n'||c=='\t'||c=='\r'||c=='\\') {
            if(len<cap) buf[len]='\\';
            len++;
            c=c=='\n'?'n':c=='\t'?'t':c=='\r'?'r':c;
        }
        if(len<cap) buf[len]=c;
        len++;
    }
    if(len<cap) buf[len]=0;
    return len;
}

int wait_cmd(int pid,int *sig) {
    int status;
    *sig=0;
    while(waitpid(pid,&status,0)<0) if(errno!=EINTR) return -1;
    if(WIFSIGNALED(status)) { *sig=WTERMSIG(status);return 128+*sig; }
    return WEXITSTATUS(status);
}
int run_cmd(const char **args,int *out,int *sig) {
    int fd[2];
    if(sig) *sig=0;
    if(out && pipe(fd)) return -1;
    int pid=fork();
    if(!pid) {
        if(out) {
            close(fd[0]);
            if(dup2(fd[1],1)<0) _exit(127);
            if(fd[1]!=1) close(fd[1]);
        }
        execv(SYSCMD_SHELL,(char *const *)args);
        _exit(127);
    }
    if(out) {
        close(fd[1]);
        if(pid<0) close(fd[0]);
        else *out=fd[0];
        return pid;
    }
    return pid<0?-1:wait_cmd(pid,sig);
}

struct temp_file {struct temp_file *next; char *name;};
struct temp_dir *create_temp_dir(const char *prefix,const char *base,bool verbose) {
    if(!base) base=getenv("TMPDIR");
    if(!base || !*base) base="/tmp";
    struct temp_dir *dir=xmalloc(sizeof *dir);
    dir->files=NULL;
    for(unsigned i=0;i<256;i++) {
        dir->dir_name=xasprintf("%s/%s%u-%u",base,prefix,(unsigned)getpid(),i);
        if(!mkdir(dir->dir_name,0700)) return dir;
        free(dir->dir_name);
        if(errno!=EEXIST) break;
    }
    free(dir);
    return NULL;
}
void register_temp_file(struct temp_dir *d,const char *name) {
    struct temp_file *f=xmalloc(sizeof *f);
    *f=(struct temp_file){d->files,strdup(name)};
    d->files=f;
}
void unregister_temp_file(struct temp_dir *d,const char *name) {
    for(struct temp_file **p=&d->files;*p;p=&(*p)->next) {
        struct temp_file *f=*p;
        if(!strcmp(name,f->name)) {
            *p=f->next;
            free(f->name);
            free(f);
            return;
        }
    }
}
int cleanup_temp_file(struct temp_dir *d,const char *name) {
    int rc=unlink(name);
    if(!rc) unregister_temp_file(d,name);
    return rc;
}
int cleanup_temp_dir(struct temp_dir *d) {
    if(!d) return 0;
    while(d->files) {
        unlink(d->files->name);
        unregister_temp_file(d,d->files->name);
    }
    int rc=rmdir(d->dir_name);
    free(d->dir_name);
    free(d);
    return rc;
}
