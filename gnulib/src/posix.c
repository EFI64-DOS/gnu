// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <time.h>
#include <os_api.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <dirent.h>
#include <pwd.h>
#include <inttypes.h>
#include <signal.h>
#include <setjmp.h>

int getdtablesize(void) { return OS_FD_LIMIT; }
int getgroups(int n,gid_t *ids) {
    if (n<0) {errno=EINVAL;return -1;}
    if(n) ids[0]=getgid();
    return 1;
}
int strcoll(const char *a,const char *b) { return strcmp(a,b); }
int access(const char *path,int mode) {
    struct stat s;
    if(stat(path,&s))return -1;
    int bits=s.st_mode >> (s.st_uid==getuid()?6:s.st_gid==getgid()?3:0);
    if(!getuid() || (bits&mode)==mode)return 0;
    errno=EACCES;return -1;
}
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
static struct termios tty={.c_lflag=ICANON|ECHO|ISIG,.c_cc={[VINTR]=3,[VEOF]=4,[VSUSP]=26,[VERASE]=8}};
int tcgetattr(int fd,struct termios *t) {
    if(!isatty(fd)) {errno=ENOTTY;return -1;}
    *t=tty;return 0;
}
int tcsetattr(int fd,int how,const struct termios *t) {
    if(!isatty(fd)) {errno=ENOTTY;return -1;}
    if(edos_tty_raw(!(t->c_lflag&ICANON))<0)return -1;
    tty=*t;return 0;
}
static int temp(char *s,int create) {
    int n=strlen(s);
    if(n<6 || strcmp(s+n-6,"XXXXXX")) {errno=EINVAL;return -1;}
    for(int i=0;i<128;i++) {
        snprintf(s+n-6,7,"%06x",((unsigned)getpid()*257u+i)&0xffffff);
        if(!create) {if(access(s,F_OK)<0 && errno==ENOENT)return 0;continue;}
        int fd=open(s,O_CREAT|O_EXCL|O_RDWR,0600);
        if(fd>=0 || errno!=EEXIST)return fd;
    }
    errno=EEXIST;return -1;
}
int mkstemp(char *s) {return temp(s,1);}
char *mktemp(char *s) {if(temp(s,0)<0)*s=0;return s;}
