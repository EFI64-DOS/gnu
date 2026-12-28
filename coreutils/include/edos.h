// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
#include <config.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>
#include <getopt.h>
#include <locale.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>
#include <inttypes.h>
#include <idx.h>
#include <dirname.h>
#include <full-write.h>
#include <full-read.h>
#include <os_api.h>

#define _(s) (s)
#define N_(s) (s)
#define proper_name(s) (s)
#define proper_name_lite(s,...) (s)
#define PACKAGE_NAME "GNU coreutils"
#define Version "36ebb9c (EFI64-DOS)"
#define initialize_main(a,b) ((void)0)
#define textdomain(d) ((void)0)
#define bindtextdomain(d,l) ((void)0)
#define HELP_OPTION_DESCRIPTION "      --help        display this help and exit\n"
#define VERSION_OPTION_DESCRIPTION "      --version     output version information and exit\n"
#define USAGE_BUILTIN_WARNING "Your shell may have its own %s builtin.\n"
#define GETOPT_HELP_OPTION_DECL "help",0,NULL,-2
#define GETOPT_VERSION_OPTION_DECL "version",0,NULL,-3
#define case_GETOPT_HELP_CHAR case -2: usage(0); break
#define case_GETOPT_VERSION_CHAR(p,...) case -3: version_etc(stdout,p);exit(0)
#define streq(a,b) (!strcmp(a,b))
#define c_isxdigit isxdigit
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define ckd_add __builtin_add_overflow_edos
#define __builtin_add_overflow_edos(p,a,b) __builtin_add_overflow(a,b,p)
#define ckd_mul(p,a,b) __builtin_mul_overflow(a,b,p)
#define affirm(x) do { if(!(x)) abort(); } while(0)
#define O_BINARY 0
#define xset_binary_mode(fd,mode) ((void)0)
#define fdadvise(fd,a,b,m) ((void)0)
#define io_blksize(s) 4096
#define S_TYPEISSHM(s) 0
#define S_TYPEISTMO(s) 0
#define SAME_INODE(a,b) ((a).st_ino && (a).st_ino==(b).st_ino && (a).st_dev==(b).st_dev)
#define usable_st_size(s) S_ISREG((s)->st_mode)
#define getpagesize() 4096
#define xalignalloc(a,n) xmalloc(n)
#define alignfree free
#define cl_strtod strtod
#define DS_NONEMPTY 1
#define AT_FDCWD (-100)
#define quote(s) (s)
#define quoteaf(s) (s)
#define quotef(s) (s)
#define literal_quoting_style 0
#define shell_escape_quoting_style 1
#define XARGMATCH(opt,s,...) quoting_style(s)
#define set_quoting_style(p,q) (style=(q))
#define quoteN(s) quoteN_mem(s,strlen(s))
#define bad_cast(s) ((char *)(s))
#define xstrdup(s) strdup(s)
static char *program_name;
static int style,exit_failure=1;
#define initialize_exit_failure(s) (exit_failure=(s))
static void set_program_name(char *p) { program_name=last_component(p); }
static void close_stdout(void) { if(fflush(stdout)||ferror(stdout))_exit(exit_failure); }
static void version_etc(FILE *f,const char *p,...) { fprintf(f,"%s (%s) %s\n",p,PACKAGE_NAME,Version); }
static void emit_try_help(void) {fprintf(stderr,"Try '%s --help' for more information.\n",program_name);}
static void emit_ancillary_info(const char *name) { printf("GNU %s documentation <https://www.gnu.org/software/coreutils/>\n",name); }
static void emit_mandatory_arg_note(void) {puts("Mandatory arguments to long options are mandatory for short options too.");}
static void emit_stdin_note(void) {puts("With no FILE, or when FILE is -, read standard input.");}
static void error(int code,int e,const char *fmt,...) {
    va_list ap;
    fprintf(stderr,"%s: ",program_name);
    va_start(ap,fmt); vfprintf(stderr,fmt,ap); va_end(ap);
    if(e)fprintf(stderr,": %s",strerror(e));
    fputc('\n',stderr);
    if(code)exit(code);
}
static void prog_fprintf(FILE *f,const char *fmt,...) {
    va_list ap;
    fprintf(f,"%s: ",program_name);
    va_start(ap,fmt); vfprintf(f,fmt,ap); va_end(ap);
    fputc('\n',f);
}
static void oputs(const char *s) { fputs(s,stdout); }
static void xalloc_die(void) { error(1,ENOMEM,"allocation failed"); }
static void *xmalloc(size_t n) { void *p=malloc(n?n:1); if(!p)xalloc_die();return p; }
static int quoting_style(const char *s) {
    if(streq(s,"literal"))return 0;
    if(streq(s,"shell")||streq(s,"shell-escape"))return 1;
    error(1,0,"unsupported quoting style: %s",s);return -1;
}
static int getenv_quoting_style(void) { char *s=getenv("QUOTING_STYLE");return s?quoting_style(s):-1; }
static char *quoteN_mem(const char *s,size_t n) {
    static char *buf;
    if(n>SIZE_MAX/4-3)xalloc_die();
    free(buf);buf=xmalloc(4*n+3);
    char *p=buf;
    int wrap=style && strcspn(s," \t\n'\"\\$;&|*?()<>")<n;
    if(wrap)*p++='\'';
    while(n--) {
        if(wrap && *s=='\''){memcpy(p,"'\\''",4);p+=4;}
        else *p++=*s;
        s++;
    }
    if(wrap)*p++='\'';
    *p=0;return buf;
}
static void parse_gnu_standard_options_only(int n,char **v,const char *name,const char *pkg,const char *version,bool strict,void (*help)(int),...) {
    optind=1;
    if(n<2)return;
    if(streq(v[1],"--help"))help(0);
    if(streq(v[1],"--version")){version_etc(stdout,name);exit(0);}
    if(streq(v[1],"--"))optind++;
    else if(strict && v[1][0]=='-' && v[1][1])help(1);
}
static double dtimespec_bound(double n,int err) { return n>2147483647?2147483647:n; }
static int xnanosleep(double n) {
    struct timespec t={(time_t)n,(long)((n-(time_t)n)*1e9)};
    return nanosleep(&t,NULL);
}
static int directory_status(int fd,const char *path) {
    char slot[256];
    return efi64dos_syscall(SYS_LIST_NAMES,(uintptr_t)path,(uintptr_t)slot,1)>0;
}
static int issymlink(const char *p) {struct stat s;return !lstat(p,&s)&&S_ISLNK(s.st_mode);}
#define main_exit exit
static void write_error(void) {error(1,errno,"write error");}
static void print_envvar(const char *s,int term,bool quoted) {
    const char *eq=strchr(s,'=');
    if(quoted && eq) {
        fputs(quoteN_mem(s,eq-s),stdout);
        putchar('=');
        fputs(quoteN(eq+1),stdout);
    } else fputs(s,stdout);
    putchar(term);
}
