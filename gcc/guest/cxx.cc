// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>

void *operator new(size_t n) {
  void *p = malloc(n ? n : 1);
  if (!p) {
    fputs("cc1: out of memory\n", stderr);
    abort();
  }
  return p;
}
void *operator new[](size_t n) { return ::operator new(n); }
void operator delete(void *p) noexcept { free(p); }
void operator delete[](void *p) noexcept { free(p); }
extern "C" void __cxa_pure_virtual() { abort(); }

namespace std {
inline namespace __1 {
template class basic_string<char>;
template string operator+(const char *, const string &);
template string operator+(const string &, const string &);
void __libcpp_verbose_abort(const char *fmt, ...) noexcept {
  va_list args;
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);
  abort();
}
#define NUMBER(type, fmt)                                                      \
  string to_string(type n) {                                                   \
    char s[32];                                                                \
    snprintf(s, sizeof s, fmt, n);                                             \
    return string(s);                                                          \
  }
NUMBER(int, "%d")
NUMBER(unsigned, "%u")
NUMBER(unsigned long long, "%llu")
} // namespace __1
} // namespace std
