"""Select portable Coreutils paths and use the EDOS support headers."""
import re,sys
from pathlib import Path
root=Path(__file__).resolve().parent
out=Path(sys.argv[1])
for name in sys.argv[2:]:
    src=root/'upstream/src'/(name+'.c')
    text=src.read_text()
    # The GNU system.h umbrella pulls in many platform-specific modules.
    text=re.sub(r'^#include "[^"]+".*$', '', text, flags=re.M)
    text=text.replace('#include <config.h>', '#include "edos.h"')
    if name=='hostname':
        text=text.replace('#include "edos.h"', '#include "edos.h"\n#define HAVE_SETHOSTNAME 1')
        text=text.replace("  char *hostname;", "  char hostname[65];")
        text=text.replace("hostname = xgethostname ();\n      if (hostname == NULL)",
                          "if (gethostname (hostname, sizeof hostname) != 0)")
    if name=='nproc':
        text=text.replace('#include "edos.h"', '#include "edos.h"\n#include "nproc-edos.h"')
    if name=='cat':
        start=text.index('static int\ncopy_cat (void)')
        end=text.index('#if HAVE_SPLICE',start)
        text=text[:start]+'/* EDOS has only the read/write path. */\n'+text[end:]
        text=text.replace('copy_cat ()','0')
        text=text.replace('#include <sys/ioctl.h>', '#undef FIONREAD')
    if name=='head':
        text=text.replace('#include "edos.h"', '#include "edos.h"\n#include "head-edos.h"')
        text=text.replace('fpurge (stdout);','__fpurge (stdout);').replace('rawmemchr (p, line_end)', 'memchr (p, line_end, buffer_end-p+1)')
        text=text.replace('xpalloc (b, &n_array_alloc, 1,', 'grow_buffers (b, &n_array_alloc,')
        start=text.index('  return xnumtoumax')
        text=text[:start]+'  return parse_count(n_string, count_lines ? "invalid number of lines" : "invalid number of bytes");'+text[text.index('\n}',start):]
    if name=='pwd':
        text=text[:text.index('struct file_name')] + text[text.index('/* Quote the output'):]
        text=text[:text.index('static void\nfile_name_free')] + text[text.index('static char const *\nlogical_getcwd'):]
        text=text[:text.index('      struct file_name *file_name')] + '      error(1,errno,"getcwd");\n    }\n  return 0;\n}\n'
        text=text.replace('xgetcwd ()','getcwd(NULL,0)').replace('psame_inode (&st1, &st2)','SAME_INODE(st1, st2)')
    if name=='mkdir':
        text=text.replace('#include <selinux/label.h>', '').replace('{GETOPT_SELINUX_CONTEXT_OPTION_DECL},','')
        text=text[:text.index('/* Make ancestor')]+'#include "mkdir-edos.h"\n'+text[text.index('int\nmain ('):]
        text=text.replace('int (*make_ancestor_function) (char const *, char const *, void *);','bool make_ancestor_function;').replace('make_ancestor_function = NULL','make_ancestor_function = false').replace('= make_ancestor;', '= true;')
        text=text[:text.index("        case 'Z':")]+'        case \'Z\': error(1,ENOTSUP,"security context");break;\n'+text[text.index('        case_GETOPT_HELP_CHAR;'):]
        text=text[:text.index('  /* FIXME: This assumes')] + text[text.index('  if (options.make_ancestor_function ||'):]
        text=text[:text.index('  return savewd_process_files')]+'  int rc=0;\n  for (;optind<argc;optind++) rc |= create_dirs(argv[optind],&options);\n  return rc;\n}\n'
    if name=='touch':
        text=text[:text.index('static char const *const time_args')]+'#include "touch-edos.h"\n'+text[text.index('void\nusage ('):]
        text=text[:text.index("        case 'd':")] + "        case 'f': break;\n        case 'm': change_times |= CH_MTIME; break;\n        case 'd': case 'h': case 'r': case 't': case TIME_OPTION: error(1,ENOTSUP,\"timestamp option\");break;\n"+text[text.index('        case_GETOPT_HELP_CHAR;'):]
        text=text[:text.index('  if (change_times == 0)')]+'  if(change_times==CH_ATIME)error(1,ENOTSUP,"access time");\n'+text[text.rindex('  if (optind == argc)'):]
    if name in ('true','uname'):
        text='#include "'+name+'.h"\n'+text
    (out/src.name).write_text(text)
