// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/wait.h>
#include <os_api.h>

int execl(const char *path,const char *name,...) {
    char *args[513];
    args[0]=(char *)name;
    va_list list;
    va_start(list,name);
    int n=1;
    while(n<=512 && (args[n]=va_arg(list,char *))) ++n;
    va_end(list);
    if(n>512) { errno=E2BIG; return -1; }
    return execv(!strcmp(path,"/bin/sh") ? "/bin/sh.exe" : path,args);
}

static pid_t owner[OS_FD_LIMIT];

static int reap(pid_t child) {
    int status;
    while(waitpid(child,&status,0)<0)
        if(errno!=EINTR) return -1;
    return status;
}

FILE *popen(const char *cmd,const char *mode) {
    int p[2];
    int writing = *mode=='w';
    if (!writing && *mode!='r') { errno=EINVAL; return NULL; }
    if(pipe(p)<0) return NULL;
    int fd=p[writing], other=p[!writing];
    pid_t child=fork();
    if(!child) {
        close(fd);
        for(int i=0;i<OS_FD_LIMIT;++i) if(owner[i]) close(i);
        if(other!=writing) {
            if(dup2(other,writing)<0) _exit(127);
            close(other);
        }
        execl("/bin/sh.exe","sh","-c",cmd,NULL);
        _exit(127);
    }
    close(other);
    FILE *f=child>0 ? fdopen(fd,mode) : NULL;
    if(!f) {
        int e=errno;
        close(fd);
        if(child>0) reap(child);
        errno=e;
        return NULL;
    }
    owner[fd]=child;
    return f;
}

int pclose(FILE *stream) {
    int fd=fileno(stream);
    if(fd<0 || fd>=OS_FD_LIMIT || !owner[fd]) { errno=ECHILD; return -1; }
    pid_t child=owner[fd];
    owner[fd]=0;
    fclose(stream);
    return reap(child);
}
char *strsignal(int sig) {
    static char text[32];
    snprintf(text,sizeof text,"signal %d",sig);
    return text;
}
