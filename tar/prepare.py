# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
"""Build GNU tar's block routines against the EDOS paxbuf adapter."""
from pathlib import Path
import sys

root, output = map(Path, sys.argv[1:])
parts = []
for file, functions in (
    ("create.c", ("to_octal", "tar_copy_str", "tar_name_copy_str", "write_eot",
                  "start_private_header", "write_short_name", "simple_finish_header",
                  "write_gnu_long_link", "split_long_name", "write_ustar_long_name")),
    ("list.c", ("tar_checksum", "read_header")),
    ("suffix.c", ("find_compression_suffix",)),
):
    text = (root / file).read_text()
    parts.append(text[:text.index("*/")+2])
    if file == "suffix.c":
        parts.append(text[text.index("struct compression_suffix\n"):text.index("/* Extract the suffix")])
    for function in functions:
        pos = text.index("\n" + function + " (")
        start = text.rindex("\n", 0, pos) + 1
        end = text.index("\n}", pos) + 2
        body = text[start:end]
        if function == "write_gnu_long_link":
            # EDOS stores numeric owners. No host passwd/group lookups.
            body = body[:body.index("  if (! numeric_owner_option)")] + body[body.index("  strcpy (header->buffer"):]
        parts.append(body)
output.write_text("\n\n".join(parts)+"\n")
