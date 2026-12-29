# Archive commands for EFI64-DOS

The combined build installs `tar.exe`, `pax.exe` and `cpio.exe` in `/bin`.
They share `/usr/lib64/libpax1.dynll` and the system command runtime.
[GNU tar](../tar/README.md) handles tar headers and long names.
GNU paxutils provides the record buffer and block layout. The EDOS front ends
implement the command options and archive formats below. The build adapts
the upstream buffer in the build tree to initialize its position and close
status and flush only the used bytes of the final record. See
`upstream/COPYING` for GNU paxutils licensing (GPL-3.0-or-later).

Run these examples from a directory containing a folder named `src`.

```sh
tar -czf backup.tar.gz src
tar -tf backup.tar.gz
mkdir restored
tar -xf backup.tar.gz -C restored

pax -w -f backup.tar src
pax -f backup.tar
mkdir copy
(cd copy && pax -r -f ../backup.tar)

find src | cpio -o -H newc > backup.cpio
cpio -it < backup.cpio
mkdir unpacked
(cd unpacked && cpio -id < ../backup.cpio)
```

- **tar** supports creation, listing and extraction with `c`, `t` and `x`,
  plus `-f`, `-C`, `-v` and `-z`. One working directory applies to all paths.
- **pax** lists by default, reads with `-r` and writes with `-w`. Use
  `-x ustar` (default) or `-x cpio` for newc. Reading detects either format.
- **cpio** uses ASCII newc (070701) and takes one input path per line for
  creation. Use `-F` to name the archive. Parent folders are created automatically.
- With no archive filename or with `-`, commands use standard streams.
  Gzip input is detected automatically. Use `-z` for gzip output.
  List and extract accept shell patterns. Quote patterns to prevent shell expansion.

Use relative member names and extract into an empty directory. Extraction
rejects absolute paths, drive names, backslashes, parent traversal, links,
special files and existing output files. A failure can leave partially
extracted files. Creation replaces an existing output archive. Use a separate
output file for redirected archives outside the input directory tree.

The port handles regular files and directories, ustar with basic pax path
and size records, and GNU long names within the OS path limit. It does not
restore ownership or timestamps. Sparse files, multi-volume archives,
remote tape, append mode and other compression formats are unsupported.
