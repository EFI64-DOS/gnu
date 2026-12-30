#include <config.h>
#define SHLIB_COMPAT(a,b,c) 0
#define libc_hidden_def(name)
#define strong_alias(a,b) extern __typeof__(a) b __attribute__((alias(#a)));
#include <time.h>
typedef struct tm_zone *timezone_t;
#define FLEXIBLE_ARRAY_MEMBER
#define HAVE_STRUCT_TM_TM_ZONE 1
#define HAVE_STRUCT_TM_TM_GMTOFF 1
#define HAVE_STRFTIME 1
#define HAVE_TZNAME 1
#define HAVE_TM_ZONE 1
#define HAVE_MBRLEN 1
#define mktime_z(tz,tm) mktime(tm)
