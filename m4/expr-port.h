// SPDX-License-Identifier: GPL-3.0-or-later
#include <mini-gmp.h>
#include <errno.h>
#include <locale.h>
#undef VERSION
#undef PACKAGE_NAME
#define VERSION "36ebb9cb"
#define PACKAGE_NAME "GNU coreutils"
#define _(s) s
#define proper_name(s) s
#define close_stdout close_stdin
#define initialize_main(a,b) ((void)0)
#define initialize_exit_failure(code) (exit_failure=(code))
#define main_exit exit
#define c_isdigit isdigit
#define locale_quoting_style 1
#define oputs(s) fputs(s,stdout)
#define HELP_OPTION_DESCRIPTION "      --help     display this help and exit\n"
#define VERSION_OPTION_DESCRIPTION "      --version  display version information and exit\n"
#define emit_ancillary_info(n) puts("https://www.gnu.org/software/coreutils/")
#define emit_try_help() fprintf(stderr,"Try '%s --help' for more information.\n",program_name)
#define parse_long_options(n,v,p,pkg,version,help,...) do { \
    if(n==2 && streq(v[1],"--help")) help(0); \
    if(n==2 && streq(v[1],"--version")) {version_etc(stdout,p,pkg,version,__VA_ARGS__);exit(0);} \
} while(0)
#define unreachable() __builtin_unreachable()
#define mbschr strchr
typedef struct {const char *p; size_t len;} mcel_t;
static mcel_t mcel_scanz(const char *s) {
    size_t n=mbrlen(s,4,NULL);
    return (mcel_t){s,n>4?1:n};
}
static bool mcel_eq(mcel_t a,mcel_t b) {
    return a.len==b.len && !memcmp(a.p,b.p,a.len);
}
static size_t mbslen(const char *s) {
    size_t n=0;
    for(;*s;s+=mcel_scanz(s).len) n++;
    return n;
}
static int strintcmp(const char *a,const char *b) {
    mpz_t x,y;
    mpz_init_set_str(x,a,10);
    mpz_init_set_str(y,b,10);
    int cmp=mpz_cmp(x,y);
    mpz_clear(x); mpz_clear(y);
    return cmp;
}
#include <limits.h>
