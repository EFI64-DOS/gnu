# GNU Bash for EFI64-DOS

Keep gnu beside system. Build the combined CMake target
`gnu_bash`. The host C compiler builds mkbuiltins and the SDK compiles the
generated builtins, parser and shell for EDOS. Setup installs this binary as
both /bin/sh.exe and /bin/bash.exe. Use `bash -c 'echo "$BASH_VERSION"'` to
check which shell is running.

Use forward slashes and a colon-separated PATH. Command lookup tries the
.exe suffix. The kernel line editor handles interactive input. This port
uses byte-oriented text, without Readline, loadable builtins or TMOUT.
The root shell can invoke the kernel's DOS and network commands.
Use Bash syntax for startup scripts.

Bash, generated Bash sources and the combined executable use GPL-3.0-or-later.
See upstream/COPYING and individual source notices. Original port code is
covered by LICENSE.
