# SPDX-License-Identifier: MIT
set(shell shell eval y.tab general make_cmd print_cmd dispose_cmd execute_cmd variables copy_cmd error expr flags jobs subst hashcmd hashlib mailcheck trap input unwind_prot pathexp sig test version alias array arrayfunc assoc braces bracecomp bashhist bashline list stringlib locale findcmd redir pcomplete pcomplib xmalloc)
set(lib clktck clock getenv oslib setlinebuf strnlen itos zread zwrite shtty shmatch eaccess netconn timeval makepath pathcanon pathphys tmpfile stringlist stringvec spell shquote strtrans snprintf mailstat fmtulong fmtullong fmtumax zcatfd zmapfd winsize wcsdup zgetline mbscmp mbsncmp uconvert ufuncs casemod input_avail mbscasecmp fnxform unicode shmbchar strvis strscpy anonfile compat utf8 random gettimeofday timers wcsnwidth reallocarray mbschr)
list(TRANSFORM lib PREPEND "lib/sh/")
list(APPEND shell ${lib} lib/tilde/tilde lib/glob/glob lib/glob/strmatch lib/glob/smatch lib/glob/xmbsrtowcs lib/glob/gmisc)
list(TRANSFORM shell PREPEND "${b}/")
list(TRANSFORM shell APPEND ".c")
