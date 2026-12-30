#pragma once
#include "../gnulib/include/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <ctype.h>
#include <inttypes.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdarg.h>
#define PACKAGE "m4"
#define PACKAGE_NAME "GNU M4"
#define VERSION "1.4.21-e0e0f6e"
#define PACKAGE_BUGREPORT "bug-m4@gnu.org"
#define PACKAGE_URL "https://www.gnu.org/software/m4/"
#define SYSCMD_SHELL "/bin/sh.exe"
#define FLEXIBLE_ARRAY_MEMBER
#define __attribute_noreturn__ __attribute__((noreturn))
#define _GL_INLINE static inline
#define _GL_EXTERN_INLINE static inline
#define _GL_INLINE_HEADER_BEGIN
#define _GL_INLINE_HEADER_END
#define _GL_ATTRIBUTE_NODISCARD
#define _GL_ATTRIBUTE_CONST __attribute__((const))
#define _GL_ATTRIBUTE_NORETURN __attribute_noreturn__
#define _GL_ATTRIBUTE_FORMAT(x)
#define _GL_GNUC_PREREQ(a,b) 0
#define _GL_CMP(a,b) (((a)>(b))-((a)<(b)))
#define ATTRIBUTE_FORMAT(x) __attribute__((format x))
#define ATTRIBUTE_COLD __attribute__((cold))
#define ATTRIBUTE_NORETURN __attribute_noreturn__
#define ATTRIBUTE_PURE _GL_ATTRIBUTE_PURE
#define ATTRIBUTE_CONST _GL_ATTRIBUTE_CONST
#define ckd_add(p,a,b) __builtin_add_overflow(a,b,p)
#define ckd_mul(p,a,b) __builtin_mul_overflow(a,b,p)
#define ckd_sub(p,a,b) __builtin_sub_overflow(a,b,p)
#define countof(a) (sizeof(a)/sizeof(*(a)))
#define c_isalpha isalpha
#define c_isalnum isalnum
#define c_isdigit isdigit
#define c_isspace isspace
#define c_isupper isupper
#define c_islower islower
#define ignore_value(x) ((void)(x))
#define gettext(s) (s)
#define bindtextdomain(a,b) ((void)0)
#define textdomain(a) ((void)0)
#define proper_name_utf8(s,t) (t)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
typedef ptrdiff_t idx_t;
extern int exit_failure;
extern const char *program_name;
_Noreturn void xalloc_die(void);
#define SHLIB_COMPAT(a,b,c) 0
#define __GNUC_PREREQ(a,b) 0
#define INTMAX_WIDTH 64
#define UINTMAX_WIDTH 64
#define _GL_UNNAMED(x) x
#define GNULIB_REGEX_SINGLE_THREAD 1
#define _REGEX_AVOID_UCHAR_H 1
#define HAVE_ISBLANK 1
#define HAVE_DECL_ISBLANK 1
#define HAVE_MALLOC_0_NONNULL 1
#define O_BINARY 0
#define xprintf printf
#define xfprintf fprintf
#define xstrdup strdup
#define ximalloc xmalloc
#define xicalloc calloc
#define stdc_rotate_left(x,b) (((x)<<(b))|((x)>>(sizeof(x)*8-(b))))
#define set_program_name(s) (program_name=(s))
#define IS_ABSOLUTE_FILE_NAME(s) (*(s)=='/')
#define close_stream fclose
#define close_stream_temp fclose
#define fopen_temp(n,m,b) fopen(n,m)
#define execute(n,s,args,a,b,c,d,e,f,g,h,sig) run_cmd(args,NULL,sig)
#define create_pipe_in(n,s,args,a,b,c,d,e,f,fd) run_cmd(args,fd,NULL)
#define wait_subprocess(pid,n,a,b,c,d,sig) wait_cmd(pid,sig)
int run_cmd(const char **,int *,int *);
int wait_cmd(int,int *);
char *file_name_concat(const char *,const char *,char **);
void *xmalloc(size_t);
void *xpalloc(void *,idx_t *,idx_t,idx_t,idx_t);
void *ximemdup0(const void *,idx_t);
char *xasprintf(const char *,...);
char *imaxtostr(intmax_t,char *);
void error(int,int,const char *,...);
void verror_at_line(int,int,const char *,unsigned,const char *,va_list);
void close_stdin(void);
void version_etc(FILE*,const char*,const char*,const char*,...);
void emit_bug_reporting_address(void);
struct temp_dir { char *dir_name; struct temp_file *files; };
struct temp_dir *create_temp_dir(const char*,const char*,bool);
int cleanup_temp_dir(struct temp_dir*);
int cleanup_temp_file(struct temp_dir*,const char*);
void register_temp_file(struct temp_dir*,const char*);
void unregister_temp_file(struct temp_dir*,const char*);
#define shell_escape_quoting_style 1
#define shell_escape_always_quoting_style 2
#define escape_quoting_style 3
struct quoting_options {int style;};
#define clone_quoting_options(o) calloc(1,sizeof(struct quoting_options))
#define set_quoting_style(o,s) ((o)->style=s)
char *quotearg_n_style(int,int,const char *);
#define quotearg_n_style_colon quotearg_n_style
size_t quotearg_buffer(char *,size_t,const char *,size_t,const struct quoting_options *);
void *memchr2(const void *,int,int,size_t);
#include <wchar.h>
#define libc_hidden_proto(x)
#define libc_hidden_def(x)
#define strong_alias(a,b)
#define weak_alias(a,b)
#define __set_errno(e) (errno=(e))
#ifndef _REGEX_SOURCE
#define IDX_MAX PTRDIFF_MAX
#endif
#define UINT_WIDTH 32
#define PACKAGE_STRING PACKAGE_NAME " " VERSION
#define streq(a,b) (!strcmp(a,b))
#define RENAME_OPEN_FILE_WORKS 0
// There is no alternate signal stack. Keep M4’s checked nesting limit.
#define c_stack_action(fn) (-1)
#define __attribute_maybe_unused__ __attribute__((unused))
#define _GL_ATTRIBUTE_NONSTRING
#define dgettext(dom,s) (s)
#define __attribute_warn_unused_result__
#define __attribute_noinline__ __attribute__((noinline))
#define __glibc_unlikely(x) __builtin_expect(!!(x),0)
#define __glibc_likely(x) __builtin_expect(!!(x),1)
#define __always_inline inline
#define gettext_noop(s) s
#define __attribute_nonnull__(x)
