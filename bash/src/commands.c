// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "config.h"
#include <sys/types.h>
#include "shell.h"
#include "builtins/common.h"
#include "execute_cmd.h"
#include <os_api.h>

int edos_command(WORD_LIST *args) {
    char line[128];
    const char *name = this_command_name;
    size_t used = strlen(name);
    if (used >= sizeof line) return EXECUTION_FAILURE;
    strcpy(line, name);
    for (; args; args = args->next) {
        const char *word = args->word->word;
        int quote = strpbrk(word, " \t") &&
            (!strcmp(name,"copy") || !strcmp(name,"ren") || !strcmp(name,"del"));
        int n = snprintf(line+used, sizeof line-used, quote ? " \"%s\"" : " %s", word);
        if (n < 0 || (size_t)n >= sizeof line-used) {
            builtin_error("command too long");
            return EXECUTION_FAILURE;
        }
        used += n;
    }
    intptr_t status = (intptr_t)efi64dos_syscall(SYS_SHELL_COMMAND,(uintptr_t)line,0,0);
    if (status < 0) {
        builtin_error("system command failed or unavailable");
        return EXECUTION_FAILURE;
    }
    return !strcmp(name,"dos") ? (int)status : EXECUTION_SUCCESS;
}
