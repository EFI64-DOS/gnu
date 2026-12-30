from pathlib import Path
import re,sys
here=Path(__file__).resolve().parent
gl=here.parent/'gnulib/upstream/lib'
out=Path(sys.argv[1])
files=list((here/'upstream/src').glob('*.[ch]'))
files += [gl/f for f in 'obstack.in.h obstack.c gl_avltree_oset.c gl_avltree_oset.h gl_anytree_oset.h gl_avltree_ordered.h gl_oset.h gl_xoset.h regex.c regex.h regex_internal.h regex_internal.c regcomp.c regexec.c intprops.h intprops-internal.h verify.h'.split()]
for f in files:
    s=f.read_text()
    s=re.sub(r'^# *include [<"](attribute|binary-io|c-stack|clean-temp|cloexec|close-stream|closein|configmake|dirname|execute|exitfail|filenamecat|gettext|idx|ignore-value|inttostr|memchr2|minmax|progname|propername|quotearg|spawn-pipe|stdio--|stdlib--|unistd--|version-etc|wait-process|xalloc|xmemdup0|xprintf|xvasprintf|c-ctype|error|stdbit|stdckdint|libc-config|stdcountof)\.h[>"]', '',s,flags=re.M)
    if f.parent==gl and f.suffix=='.c':s='#include <config.h>\n'+s
    (out/f.name.replace('obstack.in','obstack')).write_text(s)
for f in (gl/'malloc').glob('dynarray_*.c'):
    s=re.sub(r'^# *include <(libc-config|stdckdint)\.h>', '',f.read_text(),flags=re.M)
    (out/f.name).write_text('#include <config.h>\n'+s)
