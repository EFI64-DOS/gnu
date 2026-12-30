# GNU Coreutils for EFI64-DOS

Build the combined CMake target `gnu_commands` with sibling gnu and
system directories. [commands.txt](commands.txt) selects the independent
EDOS executables installed in /bin. Bash
builtins take priority. Invoke /bin/echo.exe to use external GNU echo.

## GNU ls

The `gnu_ls` target builds the pinned upstream `src/ls.c` with its option
parser and help, Gnulib's file mode, sorting, quoting, size and time
formatters, and the EFI64-DOS adapters in [ls](ls/). Perl runs the upstream
dircolors generator during the build. The source checkout stays unchanged.

```sh
cmake --build cmake-build-debug --target bootdisk -j4
```

The disk includes `/bin/ls.exe` and its matching `libcommands1.dynll`.
Update both together with the kernel for inode numbers and recursive listings.
In the guest, `ls -ld /bin /lib` shows the directory and symbolic link modes.
`ls -ln` uses numeric owners and groups while retaining symbolic permissions.
Interactive listings use color by default. Use `ls --color=never` for plain text or set `NO_COLOR=1`. Pipes and files receive plain text unless you specify `--color=always`. Use `ls --help` for all options.

The OS provides a C.UTF-8 locale and a local time zone. Birth times,
extended ACLs, security labels and capabilities are unavailable. The stat
ABI has a 16-bit inode field. EFS files have one link and directory link
counts do not include subdirectories.

## Other commands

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

## Processor count

`nproc` uses GNU gnulib to count CPUs available to the calling thread,
respecting `OMP_NUM_THREADS` and `OMP_THREAD_LIMIT`. Use `nproc --all` for
the configured total or `nproc --ignore=1` to reserve one CPU while always
reporting at least one. Install the matching commands library and kernel.
