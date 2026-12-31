// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdlib.h>
#include <getopt.h>
#include <pwd.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <locale.h>
#include <ctype.h>
#include <inttypes.h>
#include <fcntl.h>
#include <stdckdint.h>
#include <argmatch.h>
#include <dev-ino.h>
#include <filemode.h>
#include <filevercmp.h>
#include <hash.h>
#include <human.h>
#include <mpsort.h>
#include <obstack.h>
#include <quote.h>
#include <quotearg.h>
#include <intprops.h>
#include <xalloc.h>
#include <dirname.h>
#include <acl.h>
#include <mbswidth.h>
#include <wchar.h>
#include <uchar.h>
#include <exitfail.h>
#include <error.h>
#include <assert.h>
#include <stdarg.h>
#include <os_api.h>
#define _(s) (s)
#define N_(s) (s)
#define proper_name(s) (s)
#define PACKAGE "coreutils"
#define LOCALEDIR "/usr/share/locale"
#define initialize_main(a,b) ((void)0)
#undef bindtextdomain
#define bindtextdomain(d,l) ((void)0)
#define textdomain(d) ((void)0)
#define dcgettext(d,s,c) (s)
#define initialize_exit_failure(s) (exit_failure=(s))
#define GETOPT_HELP_OPTION_DECL "help",0,NULL,-2
#define GETOPT_VERSION_OPTION_DECL "version",0,NULL,-3
#define HELP_OPTION_DESCRIPTION "      --help        display this help and exit\n"
#define VERSION_OPTION_DESCRIPTION "      --version     output version information and exit\n"
#define case_GETOPT_HELP_CHAR case -2: usage(0)
#define case_GETOPT_VERSION_CHAR(name,...) case -3: printf("%s (GNU coreutils) 36ebb9c (EFI64-DOS)\n",name);exit(0)
#define quoteaf(s) quotearg_style(shell_escape_always_quoting_style,s)
#define quotef(s) quotearg_style(shell_escape_quoting_style,s)
#define STRNCMP_LIT(s,l) strncmp(s,l,sizeof(l)-1)
#define STREQ_LEN(a,b,n) (!strncmp(a,b,n))
#define ATTRIBUTE_PURE _GL_ATTRIBUTE_PURE
#define affirm(e) assert(e)
#define assure(e) assert(e)
#if defined(__clang__)
#define assume(e) __builtin_assume(e)
#else
#define assume(e) do { if (!(e)) __builtin_unreachable(); } while (0)
#endif
#define unreachable() __builtin_unreachable()
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define c_isalnum isalnum
#define c_strncasecmp strncasecmp
#define to_uchar(c) ((unsigned char)(c))
#define NOT_AN_INODE_NUMBER 0
#define S_IXUGO 0111
#define OFF_T_MAX TYPE_MAXIMUM(off_t)
#define OFF_T_MIN TYPE_MINIMUM(off_t)
#define STP_NBLOCKS(s) ((s)->st_blocks)
#define ST_NBLOCKSIZE 512
#define PSAME_INODE(a,b) ((a)->st_dev==(b)->st_dev && (a)->st_ino==(b)->st_ino)
#define get_stat_atime(s) ((s)->st_atim)
#define get_stat_mtime(s) ((s)->st_mtim)
#define get_stat_ctime(s) ((s)->st_ctim)
#define get_stat_birthtime(s) ((struct timespec){0,-1})
#define timespec_cmp(a,b) ((a).tv_sec==(b).tv_sec?_GL_CMP((a).tv_nsec,(b).tv_nsec):_GL_CMP((a).tv_sec,(b).tv_sec))
#define gettime(t) clock_gettime(CLOCK_REALTIME,t)
#define ignorable_traversal_errno(e) ((e)==ENOENT)
#define is_ENOTSUP(e) ((e)==ENOTSUP)
#define USE_ACL 0
#define XATTR_NAME_CAPS "security.capability"
#define CAN_MISSING 1
#define hard_locale(c) false
#define dot_or_dotdot(s) (streq(s,".") || streq(s,".."))
#define oputs(s) fputs(s,stdout)
typedef struct tm_zone *timezone_t;
#define tzalloc(s) ((timezone_t)1)
#define localtime_rz(t,z,p) localtime_r(z,p)
extern const char *program_name;
void set_program_name(const char *);
void close_stdout(void);
_Noreturn void usage(int);
_Noreturn void xalloc_die(void);
void emit_size_note(void);
void emit_try_help(void);
void emit_ancillary_info(const char *);
void emit_mandatory_arg_note(void);
char *getgroup(gid_t);
char *getuser(uid_t);
char *umaxtostr(uintmax_t,char *);
char *timetostr(time_t,char *);
char *file_name_concat(const char *,const char *,char **);
char *areadlink_with_size(const char *,size_t);
char *canonicalize_filename_mode(const char *,int);
char *xgethostname(void);
char *xmemdup0(const void *,size_t);
#include <strftime.h>
uintmax_t xnumtoumax(const char *,int,uintmax_t,uintmax_t,const char *,const char *,int,int);
_Noreturn void xstrtol_fatal(enum strtol_error,int,int,const struct option *,const char *);
#include "ls-options.h"

#include <edos-color.h>
