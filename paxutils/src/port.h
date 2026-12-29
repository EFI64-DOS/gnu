// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
#include <sys/types.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
typedef ptrdiff_t idx_t;
#define _(s) (s)
void stream_open(const char *path,int writing,int gzip);
void transfer(void *data,size_t size);
void stream_close(void);
_Noreturn void fail(const char *reason);
