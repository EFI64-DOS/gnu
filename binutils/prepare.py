# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
"""Generate a private ld translation unit shared by both builds."""
from pathlib import Path
from shutil import copyfile
here = Path(__file__).resolve().parent
def replace_once(t, old, new):
    if t.count(old)!=1:
        raise SystemExit('unexpected GNU ld source at '+old)
    return t.replace(old,new)

copyfile(here.parents[1]/'shared/include/edos.h','ld/edos.h')
copyfile(here/'edos-output.c','ld/edos-output.c')
src=Path('src/ld/ldmain.c').read_text()
main='int\nmain (int argc, char **argv)'
src=replace_once(src,main,'#include "edos-output.c"\n'+main)
src=replace_once(src,'  parse_args (argc, argv);','''  parse_args (argc, argv);
  if (!bfd_link_relocatable (&link_info))
    {
      const char *end;
      if (!entry_from_cmdline)
        lang_add_entry ("_start", true);
      bfd_scan_vma (entry_symbol.name, &end, 0);
      if (*end)
        ldlang_add_require_defined (entry_symbol.name);
    }''')
anchor='      if (!bfd_close (obfd))'
i=src.index('\n\n',src.index(anchor))
src=src[:i]+'''
      if (!bfd_link_relocatable (&link_info))
        edos_finish (output_filename);'''+src[i:]
Path('ld/ldmain.c').write_text(src)
m=Path('ld/Makefile').read_text().replace('$(srcdir)/ldmain.c','ldmain.c')
Path('ld/Makefile.edos').write_text(m)
