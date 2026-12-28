# GNU Coreutils for EFI64-DOS

Build the combined CMake target `gnu_commands` with sibling gnu and
system directories. [commands.txt](commands.txt) selects the independent
EDOS executables installed in /bin. Bash
builtins take priority. Invoke /bin/echo.exe to use external GNU echo.

prepare.py adapts the pinned upstream sources in the build tree. The
port uses byte-oriented output, standard read/write I/O and the available
filesystem calls. There is no SELinux support. touch supports current
modification times and -c, without arbitrary timestamps or atime changes.
GNU help text can describe options unavailable on EFI64-DOS.

GNU Coreutils and its combined executables use GPL-3.0-or-later. Retain
upstream/COPYING and the Gnulib module notices. See LICENSE for original
port code.

EFI64-DOS returns EPIPE when a reader closes its pipe and does not deliver
SIGPIPE. For example, `yes ok | head -n 2` prints two lines and yes reports
a broken pipe on standard error. The pipeline returns the status of head
unless Bash pipefail is enabled.
