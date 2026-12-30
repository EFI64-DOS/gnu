// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../gnulib/include/config.h"
#define _GL_INLINE_HEADER_BEGIN
#define _GL_INLINE_HEADER_END
#define _GL_INLINE static inline
#define _GL_ATTRIBUTE_ALLOC_SIZE(x)
#define _GL_ATTRIBUTE_CONST __attribute__((const))
#define _GL_ATTRIBUTE_NODISCARD
#define _GL_ATTRIBUTE_DEPRECATED
#define _GL_ATTRIBUTE_FORMAT(x)
#define _GL_ATTRIBUTE_MAYBE_UNUSED __attribute__((unused))
#define _GL_ATTRIBUTE_NOTHROW
#define _GL_ATTRIBUTE_ACCESS(x)
#define _GL_ATTRIBUTE_MALLOC_FREE
#define _GL_ATTRIBUTE_UNSEQUENCED
#define _GL_CMP(a,b) (((a)>(b))-((a)<(b)))
#define HAVE_TCGETPGRP 1
#define GNULIB_XALLOC 1
#define S_ISCTG(m) 0
#define S_ISDOOR(m) 0
#define S_ISMPB(m) 0
#define S_ISMPC(m) 0
#define S_ISMPX(m) 0
#define S_ISNAM(m) 0
#define S_ISNWK(m) 0
#define S_ISPORT(m) 0
#define S_ISWHT(m) 0
#define S_TYPEISTMO(s) 0
#define GNULIB_TEXT_DOMAIN "gnulib"
#define _GL_ATTRIBUTE_COUNTED_BY(x)
#define _GL_ATTRIBUTE_DEALLOC(f,i)
#define _GL_GNUC_PREREQ(a,b) 0
#undef FALLTHROUGH
#undef MAYBE_UNUSED
#define _GL_ATTRIBUTE_FALLTHROUGH __attribute__((fallthrough))
#define UINT_WIDTH 32
#define memeq(a,b,n) (!memcmp(a,b,n))
#define streq(a,b) (!strcmp(a,b))
#define c32isprint iswprint
#define c32iscntrl iswcntrl
#define c32width wcwidth
#define GNULIB_defined_mbszero 1
#define mbszero(p) (*(p)=(mbstate_t){0})
#include <wctype.h>
#define IF_LINT(x) x
#include <attribute.h>
