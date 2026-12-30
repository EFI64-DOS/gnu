// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <stdlib.h>

typedef void (*hook)(void);
extern hook __CTOR_LIST__[], __DTOR_LIST__[];

static void destructors(void) {
  for (hook *p = __DTOR_LIST__ + 1; *p; ++p)
    (*p)();
}

// GCC calls __main on entry to main. GNU ld brackets each list with -1 and 0.
void __main(void) {
  static int started;
  if (started)
    return;
  started = 1;
  hook *end = __CTOR_LIST__ + 1;
  while (*end)
    ++end;
  while (end != __CTOR_LIST__ + 1)
    (*--end)();
  atexit(destructors);
}
