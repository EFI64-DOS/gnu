// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <fcntl.h>
#include <string.h>
#include <time.h>
typedef void (*init_fn)(void);
__attribute__((section(".ctors"), used)) init_fn first;
__attribute__((section(".ctors$Z"), used)) init_fn last;
void __main(void) {
  for (init_fn *p = &last; *--p;)
    (*p)();
}
int getpagesize(void) { return 4096; }
long sysconf(int n) {
  switch (n) {
  case _SC_CLK_TCK:
    return CLOCKS_PER_SEC;
  case _SC_PAGESIZE:
    return getpagesize();
  case _SC_NPROCESSORS_ONLN:
    return 1;
  default:
    errno = EINVAL;
    return -1;
  }
}
int mkstemps(char *name, int suffix) {
  size_t n = strlen(name);
  if (suffix < 0 || n < (size_t)suffix + 6 ||
      memcmp(name + n - suffix - 6, "XXXXXX", 6)) {
    errno = EINVAL;
    return -1;
  }
  char *slot = name + n - suffix - 6;
  static unsigned serial;
  for (int i = 0; i < 256; i++) {
    unsigned x = ++serial * 2654435761u + getpid();
    for (int j = 0; j < 6; j++, x /= 36)
      slot[j] = "0123456789abcdefghijklmnopqrstuvwxyz"[x % 36];
    int f = open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (f >= 0 || errno != EEXIST)
      return f;
  }
  return -1;
}

// libiberty requires an owned string even when the output does not exist.
char *lrealpath(const char *name) {
  char path[1024] = "", cwd[512];
  if (*name && *name != '/' && name[1] != ':' && getcwd(cwd, sizeof cwd))
    snprintf(path, sizeof path, "%s/", cwd);
  if (strlen(path) + strlen(name) >= sizeof path)
    return strdup(name);
  strcat(path, name);
  char *src = path, *dst = path;
  if (*src && src[1] == ':') {
    src += 2;
    dst += 2;
  }
  char *root = dst;
  while (*src) {
    if (*src == '/' || *src == '\\') {
      src++;
      continue;
    }
    size_t len = strcspn(src, "/\\");
    if (len == 2 && !memcmp(src, "..", 2)) {
      while (dst > root && *--dst != '/') {
      }
    } else if (len != 1 || *src != '.') {
      *dst++ = '/';
      memmove(dst, src, len);
      dst += len;
    }
    src += len;
  }
  *dst = 0;
  return strdup(*path ? path : "/");
}
