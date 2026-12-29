// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

int ffs(int i) { return __builtin_ffs(i); }

char *mkdtemp(char *path) {
  static unsigned count;
  size_t len = strlen(path);
  if (len < 6 || strcmp(path + len - 6, "XXXXXX")) {
    errno = EINVAL;
    return NULL;
  }
  for (unsigned i = 0; i < 256; ++i) {
    unsigned n = ++count * 2654435761u + getpid();
    for (unsigned j = 0; j < 6; ++j, n /= 36)
      path[len - 6 + j] = "0123456789abcdefghijklmnopqrstuvwxyz"[n % 36];
    if (!mkdir(path, 0700))
      return path;
    if (errno != EEXIST)
      return NULL;
  }
  return NULL;
}

// Optional preservation operations in smart_rename. No EDOS syscall yet.
int fchmod(int fd, mode_t mode) {
  errno = ENOTSUP;
  return -1;
}
int utime(const char *path, const struct utimbuf *times) {
  errno = ENOTSUP;
  return -1;
}
