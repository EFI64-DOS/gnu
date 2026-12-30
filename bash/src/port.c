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

void siglongjmp(sigjmp_buf j,int n) {
    if (j->__fl) sigprocmask(SIG_SETMASK,(const sigset_t *)j->__ss,NULL);
    longjmp(j,n);
}
char **edos_environment(void) {
    const char *p=getenv("PATH");
    if (!p || strchr(p,';')) setenv("PATH","/usr/bin:/bin",1);
    if (!getenv("HOME")) {
        struct passwd *pw=getpwuid(getuid());
        setenv("HOME",pw && *pw->pw_dir ? pw->pw_dir : "/",0);
    }
    setenv("SHELL","/bin/bash.exe",0);
    if (!getenv("TERM")) {
        setenv("TERM","edos-256color",0);
        setenv("COLORTERM","truecolor",0);
    }
    setenv("PS1","\\w \\$ ",0);
    return environ;
}
static char input[4096];
static int cursor,count;
int edos_getc(void) {
    if (cursor>=count) {
        fflush(NULL);
        cursor=0;
        count=efi64dos_syscall(SYS_READLINE,0,(uintptr_t)input,sizeof input);
        if (!count) return EOF;
        if (count<0) { count=0; return '\n'; }
    }
    return (unsigned char)input[cursor++];
}
int edos_ungetc(int c) {
    if (!cursor || c==EOF) return EOF;
    input[--cursor]=c;
    return c;
}
int setreuid(uid_t r,uid_t e) {
    if (r!=e && r!=(uid_t)-1) {errno=ENOTSUP;return -1;}
    return setuid(e);
}
int setregid(gid_t r,gid_t e) {
    if (r!=e && r!=(gid_t)-1) {errno=ENOTSUP;return -1;}
    return setgid(e);
}
int killpg(pid_t group,int sig) { return kill(-group,sig); }
int __libc_current_sigrtmin(void) { return NSIG; }
int __libc_current_sigrtmax(void) { return NSIG-1; }
char *strsignal(int sig) {
    extern char *signal_names[];
    return sig>=0 && sig<NSIG?signal_names[sig]:"Unknown signal";
}
imaxdiv_t imaxdiv(intmax_t a,intmax_t b) { return (imaxdiv_t){a/b,a%b}; }
int putc_unlocked(int c,FILE *f) { return fputc(c,f); }
int putchar_unlocked(int c) { return putchar(c); }
static mode_t mask=022;
mode_t edos_create_mode(void) {return 0666 & ~mask;}
mode_t umask(mode_t n) {mode_t old=mask;mask=n&0777;return old;}
