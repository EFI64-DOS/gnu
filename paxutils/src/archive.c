// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "port.h"
#include "tar.h"
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <os_api.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(sizeof(union block)==512,"tar block size");
#include "../../tar/src/archive.h"

static const TarOptions *tar;
static Member next;
static const char *tool;
static char destination[256];
static int newc,verbose,creating,extracting;
static unsigned ino;
static char scratch[8192];

_Noreturn void fail(const char *reason) {
    fprintf(stderr,"%s: %s\n",tool,reason);
    exit(1);
}

static _Noreturn void io_error(const char *name) {
    perror(name);
    exit(1);
}

static void padding(unsigned long long bytes,unsigned alignment) {
    char pad[512]={0};
    transfer(pad,(-bytes)&(alignment-1));
}

static unsigned long long number(const char *p,unsigned len,unsigned base) {
    unsigned long long v=0;
    while (len && *p==' ') { p++; len--; }
    while (len && *p && *p!=' ') {
        unsigned c=(unsigned char)*p++;
        unsigned digit=c>='0' && c<='9' ? c-'0' :
                       (c|32)>='a' && (c|32)<='f' ? (c|32)-'a'+10 : 16;
        if (digit>=base) fail("invalid numeric field");
        v=v*base+digit;
        len--;
    }
    while (len--) {
        if (*p && *p!=' ') fail("invalid numeric padding");
        p++;
    }
    return v;
}

static void header(Member *m,unsigned mtime) {
    size_t len=strlen(m->path);
    if (newc) {
        char h[111];
        if (m->size>0xffffffffULL) fail("file too large for newc");
        int n=snprintf(h,sizeof h,"070701%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x",
            ++ino,m->mode,0,0,1,mtime,(unsigned)m->size,0,0,0,0,(unsigned)len+1,0);
        if (n!=110) fail("invalid newc header");
        transfer(h,110);
        transfer(m->path,len+1);
        padding(110+len+1,4);
        return;
    }
    tar_write(m,mtime,!tar || tar->ustar);
}

static void payload(int fd,unsigned long long left,const char *name) {
    while (left) {
        size_t n=left>sizeof scratch ? sizeof scratch : (size_t)left;
        if (!creating) transfer(scratch,n);
        if (fd>=0) {
            size_t off=0;
            while (off<n) {
                ssize_t r=creating ? read(fd,scratch+off,n-off) : write(fd,scratch+off,n-off);
                if (r<0 && errno==EINTR) continue;
                if (!r) fail("short file transfer");
                if (r<0) io_error(name);
                off+=r;
            }
        }
        if (creating) transfer(scratch,n);
        left-=n;
    }
    if (fd>=0 && !(tar && tar->to_stdout) && close(fd)) io_error(name);
}

static void validate(const char *path) {
    if (!*path || *path=='/' || strchr(path,':') || strchr(path,'\\'))
        fail("unsafe archive path");
    for (const char *p=path; *p;) {
        size_t len=strcspn(p,"/");
        if (!len || (len==2 && !memcmp(p,"..",2))) fail("unsafe archive component");
        p+=len;
        if (*p) p++;
    }
}

static void resolve(const char *path,char out[256]) {
    if (efi64dos_syscall(SYS_RESOLVE,(uintptr_t)path,(uintptr_t)out,0)<0)
        fail("cannot resolve archive path");
}

static int excluded(const char *path) {
    if (!tar || !tar->exclude) return 0;
    const char *base=strrchr(path,'/');
    return !fnmatch(tar->exclude,path,0) || (base && !fnmatch(tar->exclude,base+1,0));
}

static void add(const char *path,int recursive) {
    if (excluded(path)) return;
    struct stat st;
    if (strlen(path)>=256) fail("path too long");
    validate(path);
    if (*destination) {
        char resolved[256];
        resolve(path,resolved);
        if (!strcasecmp(resolved,destination)) return;
    }
    if ((tar && tar->dereference ? stat(path,&st) : lstat(path,&st))) io_error(path);
    if (!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)) fail("unsupported file type");
    Member m={.mode=st.st_mode,.size=S_ISDIR(st.st_mode) ? 0 : st.st_size};
    strcpy(m.path,path);
    if (newc && !strcmp(path,"TRAILER!!!")) fail("reserved cpio name");
    if (verbose) fprintf(stderr,"%s\n",path);
    header(&m,st.st_mtime);
    if (S_ISREG(st.st_mode)) {
        int fd=open(path,O_RDONLY);
        if (fd<0) io_error(path);
        payload(fd,m.size,path);
        padding(m.size,newc ? 4 : BLOCKSIZE);
    } else if (recursive) {
        char *names=NULL;
        int n;
        for (unsigned cap=16;;cap*=2) {
            if (cap>1024) fail("directory too large");
            names=malloc(cap*256);
            if (!names) fail("out of memory");
            n=efi64dos_syscall(SYS_LIST_NAMES,(uintptr_t)path,(uintptr_t)names,cap);
            if (n<0) fail("cannot read directory");
            if ((unsigned)n<cap) break;
            free(names);
        }
        for (int i=0;i<n;i++) {
            char *base=names+i*256,child[256];
            if (!strcmp(base,".") || !strcmp(base,"..")) continue;
            if (snprintf(child,sizeof child,"%s%s%s",path,path[strlen(path)-1]=='/'?"":"/",base)>=256)
                fail("path too long");
            add(child,1);
        }
        free(names);
    }
}

static void directory(const char *path) {
    struct stat st;
    if (lstat(path,&st)) {
        if (mkdir(path,0755)) io_error(path);
    } else if (!S_ISDIR(st.st_mode)) fail("unsafe or invalid parent directory");
}

static void consume(Member *m,char **patterns) {
    int match=!*patterns;
    for (;*patterns;patterns++) if (!fnmatch(*patterns,m->path,0)) match=1;
    if (excluded(m->path)) match=0;
    int fd=-1;
    if (match && !extracting) {
        if (verbose) printf("%c%03o %10llu ",S_ISDIR(m->mode)?'d':'-',m->mode&0777,m->size);
        puts(m->path);
    }
    if (match && extracting && tar) {
        validate(m->path);
        char *start=m->path;
        for (int i=0;i<tar->strip && start;i++) {
            start=strchr(start,'/');
            if (start) start++;
        }
        if (!start || !*start) match=0;
        else if (start!=m->path) memmove(m->path,start,strlen(start)+1);
        if (match && tar->to_stdout) {
            if (S_ISREG(m->mode)) fd=1;
            match=0;
        }
    }
    if (match && extracting) {
        validate(m->path);
        if (verbose) fprintf(stderr,"%s\n",m->path);
        for (char *p=m->path; *p; ++p) {
            if (*p!='/') continue;
            *p=0;
            directory(m->path);
            *p='/';
        }
        if (S_ISDIR(m->mode)) directory(m->path);
        else {
            if (!S_ISREG(m->mode)) fail("links and special files cannot be extracted");
            fd=open(m->path,O_WRONLY|O_CREAT|O_EXCL|O_TRUNC,m->mode&0777);
            if (fd<0) io_error(m->path);
        }
    }
    payload(fd,m->size,m->path);
    padding(m->size,newc ? 4 : BLOCKSIZE);
}

// A pax record's decimal length includes its length field and final LF.
void extended(int global,unsigned size) {
    transfer(scratch,size);
    padding(size,BLOCKSIZE);
    char *p=scratch,*end=p+size;
    while (p<end) {
        char *space=memchr(p,' ',end-p);
        if (!space || space-p>5) fail("bad pax record");
        unsigned n=number(p,space-p,10);
        if (n>(unsigned)(end-p) || n<=(unsigned)(space-p)+2 || p[n-1]!='\n')
            fail("bad pax record length");
        char *key=space+1;
        unsigned len=p+n-1-key;
        if (len>=5 && !memcmp(key,"path=",5)) {
            if (global || len<=5 || len-5>=sizeof next.path || memchr(key+5,0,len-5))
                fail("invalid pax path");
            memcpy(next.path,key+5,len-5);
            next.path[len-5]=0;
        } else if (len>=5 && !memcmp(key,"size=",5)) {
            if (global || len<=5 || len>23) fail("invalid pax size");
            next.size=number(key+5,len-5,10);
        } else if (len>=10 && !memcmp(key,"GNU.sparse",10)) fail("sparse archive unsupported");
        p+=n;
    }
}

static void unpack(char **patterns,int detect) {
    next=(Member){.size=~0ULL};
    for (;;) {
        union block b;
        Member m={0};
        transfer(&b,6);
        if (detect) newc=!memcmp(b.buffer,"070701",6);
        detect=0;
        if (newc) {
            if (memcmp(b.buffer,"070701",6)) fail("expected a newc archive");
            transfer(b.buffer+6,104);
            m.mode=number(b.buffer+14,8,16);
            m.size=number(b.buffer+54,8,16);
            unsigned n=number(b.buffer+94,8,16);
            if (n<2 || n>sizeof m.path) fail("invalid newc name length");
            transfer(m.path,n);
            if (m.path[n-1] || strlen(m.path)!=n-1) fail("invalid newc name");
            padding(110+n,4);
            if (!strcmp(m.path,"TRAILER!!!")) return;
            if (extracting && S_ISREG(m.mode) && number(b.buffer+38,8,16)>1)
                fail("hard links unsupported");
        } else {
            if (!tar_read(&m,b.buffer)) return;
            if (*next.path) strcpy(m.path,next.path);
            if (next.size!=~0ULL) m.size=next.size;
            next=(Member){.size=~0ULL};
        }
        if (!*m.path || (S_ISDIR(m.mode) && m.size)) fail("invalid member");
        consume(&m,patterns);
    }
}

static void usage(void) {
    fail("usage: pax [-r|-w] [-vf archive] [-x ustar|cpio] [paths...]\n"
         "       cpio -o|-it|-id [-H newc] [-F archive]");
}

int archive_main(const char *name,int argc,char **argv) {
    tool=name;
    int cpio=!strcmp(name,"cpio"),pax=!strcmp(name,"pax");
    int list=0,gzip=0,i=1;
    const char *archive="-";
    newc=cpio;
    for (;i<argc;i++) {
        char *p=argv[i];
        if (!strcmp(p,"--")) { i++; break; }
        if (*p=='-' && p[1]) p++;
        else break;
        while (*p) {
            char c=*p++;
            if (c=='v') verbose=1;
            else if (c=='z') gzip=1;
            else if ((pax && c=='w') || (cpio && c=='o')) creating=1;
            else if ((pax && c=='r') || (cpio && c=='i')) extracting=1;
            else if (c=='t' && !pax) list=1;
            else if (cpio && c=='d') continue;
            else if ((!cpio && c=='f') || (cpio && (c=='F'||c=='I'||c=='O'||c=='H'))
                    || (pax && c=='x')) {
                const char *arg=*p ? p : ++i<argc ? argv[i] : NULL;
                if (!arg) usage();
                if (c=='H' || c=='x') {
                    if (!strcmp(arg,"newc") || !strcmp(arg,"cpio")) newc=1;
                    else if (pax && !strcmp(arg,"ustar")) newc=0;
                    else usage();
                } else archive=arg;
                break;
            } else usage();
        }
    }
    if (cpio && list) extracting=0;
    if (pax && !creating && !extracting) list=1;
    if (creating+extracting+list!=1) usage();
#ifdef DISABLE_CPIO_EXTRACT
    if (cpio && extracting) fail("extract disabled at build time");
#endif
#ifdef DISABLE_PAX_EXTRACT
    if (pax && extracting) fail("extract disabled at build time");
#endif
#ifdef DISABLE_CPIO_CREATE
    if (cpio && creating) fail("create disabled at build time");
#endif
#ifdef DISABLE_PAX_CREATE
    if (pax && creating) fail("create disabled at build time");
#endif

    if (creating && strcmp(archive,"-")) {
        resolve(archive,destination);
        archive=destination;
    }
    if (!creating) stream_open(archive,0,gzip);

    if (creating && *destination) {
        for (int j=i;j<argc;j++) {
            char resolved[256];
            resolve(argv[j],resolved);
            if (!strcasecmp(resolved,destination)) fail("input is the output archive");
        }
    }
    if (creating) {
        stream_open(archive,1,gzip);
        if (i==argc) {
            char line[258];
            while (fgets(line,sizeof line,stdin)) {
                line[strcspn(line,"\r\n")]=0;
                if (*line) add(line,!cpio);
            }
            if (ferror(stdin)) fail("input list read failed");
        } else for (;i<argc;i++) add(argv[i],!cpio);
        if (newc) {
            Member end={.path="TRAILER!!!"};
            header(&end,0);
        } else {
            tar_end();
        }
    } else unpack(argv+i,pax);
    stream_close();
    return 0;
}

int tar_run(const TarOptions *options,char **paths) {
    tool="tar";
    tar=options;
    verbose=tar->verbose;
    creating=tar->create;
    extracting=tar->extract;
    const char *file=tar->file;
    int gzip=tar->gzip || (creating && tar->automatic && tar_compression(file));
    if (creating && strcmp(file,"-")) {
        resolve(file,destination);
        file=destination;
    }
    if (!creating) stream_open(file,0,gzip);
    if (tar->directory && chdir(tar->directory)) io_error(tar->directory);
    if (creating) {
        for (char **arg=paths;*arg;arg++) {
            char full[256];
            resolve(*arg,full);
            if (!strcasecmp(full,destination)) fail("input is the output archive");
        }
        stream_open(file,1,gzip);
        for (;*paths;paths++) add(*paths,1);
        tar_end();
    } else unpack(paths,0);
    stream_close();
    return 0;
}
