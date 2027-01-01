// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv) {
    char **args = calloc((size_t)argc + 3, sizeof *args);
    if (!args) { perror("ls"); return 126; }
    args[0] = "ls.exe";
#ifdef EDOS_VDIR
    args[1] = "-l";
#else
    args[1] = "-C";
#endif
    args[2] = "-b";
    for (int i = 1; i < argc; ++i) args[i + 2] = argv[i];
    execvp(args[0], args);
    perror(args[0]);
    return errno == ENOENT ? 127 : 126;
}
