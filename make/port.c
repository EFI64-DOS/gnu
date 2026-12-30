// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include <errno.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

FILE *tmpfile(void) {
    char path[]="/tmp/makeXXXXXX";
    int fd=mkstemp(path);
    if(fd<0) return NULL;
    int rc=unlink(path);
    FILE *fp=rc?NULL:fdopen(fd,"w+");
    if(!fp) close(fd);
    return fp;
}

int getloadavg(double values[], int count) {
    FILE *f=fopen("/proc/loadavg","r");
    if(!f) return -1;
    char buf[128], *p=fgets(buf,sizeof buf,f);
    fclose(f);
    if(!p) return -1;
    int i=0;
    for(;i<count && i<3;i++) {
        char *next;
        values[i]=strtod(p,&next);
        if(next==p) break;
        p=next;
    }
    return i;
}

char *getlogin(void) {
    struct passwd *pw=getpwuid(getuid());
    return pw?pw->pw_name:NULL;
}

static int copy_pw(struct passwd *src,struct passwd *dst,char *buf,size_t n,struct passwd **res) {
    *res=NULL;
    if(!src) return 0;
    *dst=*src;
    char **fields[]={&dst->pw_name,&dst->pw_passwd,&dst->pw_gecos,&dst->pw_dir,&dst->pw_shell};
    for(int i=0;i<5;i++) {
        if(!*fields[i]) continue;
        size_t len=strlen(*fields[i])+1;
        if(len>n) return ERANGE;
        *fields[i]=memcpy(buf,*fields[i],len);
        buf+=len;n-=len;
    }
    *res=dst;
    return 0;
}
int getpwuid_r(uid_t id,struct passwd *p,char *buf,size_t n,struct passwd **out) {
    return copy_pw(getpwuid(id),p,buf,n,out);
}
int getpwnam_r(const char *s,struct passwd *p,char *buf,size_t n,struct passwd **out) {
    return copy_pw(getpwnam(s),p,buf,n,out);
}
