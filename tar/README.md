# GNU tar for EFI64-DOS

The combined build installs `/bin/tar.exe` and shares the archive engine
in `/usr/lib64/libpax1.dynll` with [pax and cpio](../paxutils/README.md).
Build with `cmake --build cmake-build-debug --target gnu_tar installer-iso -j4`.

This is a subset of GNU tar 1.35.90. `prepare.py` extracts the upstream
header reader, signed and unsigned checksum handling, GNU long name writer,
ustar name splitting, header finalization, end markers and compression
suffix table from `list.c`, `create.c` and `suffix.c`. They run against the
EDOS block adapter, GNU paxutils record buffer and zlib. The command parser
and filesystem operations are native to EFI64-DOS. The pinned source tree
stays unchanged. GNU tar is GPL-3.0-or-later, see `upstream/COPYING`.

```sh
tar --create --auto-compress --file=backup.tgz --exclude='*.tmp' src
tar -tvf backup.tgz
tar -xOf backup.tgz src/README
mkdir restored
tar --extract -f backup.tgz -C restored --strip-components=1
tar --format=ustar -cf portable.tar src
```

Use `tar --help` for the available options. GNU format is the default.
Use relative input names. A single `-C` applies to all operands. The port
supports one exclusion pattern, gzip compression and uncompressed tar,
including basic POSIX extended path and size records. It rejects extraction
over existing files, links, special files and paths outside the destination.
Use a new directory and check the exit status before using extracted files.
Archive ownership, timestamps, sparse files, append, multi-volume archives
and external compressor programs are outside this port.
