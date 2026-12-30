"""Generate Bash's builtin table and implementations with a host tool."""
from pathlib import Path
import subprocess as sp, shutil,sys,re
root=Path(__file__).resolve().parent
src=root/'upstream'
out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
for p in src.iterdir():
    if p.suffix in ('.h','.c'):shutil.copyfile(p,out/p.name)
for folder in ('lib/sh','lib/glob','lib/tilde','builtins','include'):
    shutil.copytree(src/folder,out/folder,dirs_exist_ok=True)
shutil.copytree(root/'include',out,dirs_exist_ok=True)
b=out/'builtins'
sp.run(['cc','-DCROSS_COMPILING','-I..','-I../include','-I../lib','mkbuiltins.c','-o','mkbuiltins'],cwd=b,check=True)
defs=re.findall(r'\w+\.def',(b/'Makefile.in').read_text().split('DEFSRC =',1)[1].split('\n\n',1)[0])
sp.run(['./mkbuiltins','-externfile','builtext.h','-includefile','builtext.h','-structfile','builtins.c','-D','.',*defs],cwd=b,check=True)
(b/'pipesize.h').write_text('#define PIPESIZE 4096\n')
def replace(name,old,new):
    file=out/name
    text=file.read_text()
    assert old in text,old
    file.write_text(text.replace(old,new))
replace('builtins/printf.c','mb_cur_max = MB_CUR_MAX;', '#ifdef HANDLE_MULTIBYTE\n  mb_cur_max = MB_CUR_MAX;\n#endif')
replace('builtins/printf.c','tescape (s, &c,','tescape (s, (char *)&c,')
replace('lib/glob/smatch.c','#include <config.h>', '#include <config.h>\n#define locale_utf8locale 0')
replace('findcmd.c','status = file_status (full_path);','''status = file_status (full_path);
  if ((flags & (FS_EXEC_ONLY|FS_EXEC_PREFERRED)) && !(status & FS_EXECABLE)) {
    char *exe = xmalloc(strlen(full_path)+5);
    strcpy(exe,full_path);
    strcat(exe,".exe");
    int mode = file_status(exe);
    if (mode & FS_EXECABLE) {
      free(full_path);
      full_path = exe;
      status = mode;
    } else free(exe);
  }''')
replace('findcmd.c','command = savestring (pathname);','''{
      command = savestring (pathname);
      if (!file_status(command)) {
        command = xrealloc(command,strlen(pathname)+5);
        strcat(command,".exe");
        if (!file_status(command)) command[strlen(pathname)]=0;
      }
    }''')
replace('shell.c','  USE_VAR(env);','''  extern char **edos_environment(void);
  env = edos_environment();''')
replace('y.tab.c','result = getc_with_restart (bash_input.location.file);','''extern int edos_getc(void);
      result = bash_input.location.file == stdin && isatty(0) ?
          edos_getc() : getc_with_restart (bash_input.location.file);''')
replace('y.tab.c','return (ungetc_with_restart (c, bash_input.location.file));','''extern int edos_ungetc(int);
  if (bash_input.location.file == stdin && isatty(0)) return edos_ungetc(c);
  return (ungetc_with_restart (c, bash_input.location.file));''')
# EDOS does not provide interval timers.
replace('eval.c','tmout_var = find_variable ("TMOUT");','tmout_var = NULL;')
replace("lib/sh/ufuncs.c","return (alarm (0));","return 0;")
replace("lib/sh/ufuncs.c","return (alarm (secs));","errno = ENOTSUP; return -1;")

# Preserve the kernel command allowlist. Keep mkdir external for GNU options.
commands="net ntp dns dhcp ver cls dir copy del ren dos video cpu bootc".split()
table='struct builtin static_shell_builtins[] = {'
entries=''.join('  { "'+name+'", edos_command, BUILTIN_ENABLED | STATIC_BUILTIN, edos_doc, "'+name+' [arguments]", (char *)0 },\n' for name in commands)
replace('builtins/builtins.c',table,'''extern int edos_command(WORD_LIST *);
static char *edos_doc[] = { "Run an EFI64-DOS system command.", (char *)0 };
'''+table+'\n'+entries)

replace('redir.c','fd = redir_open (redirectee_word, redirect->flags, 0666, ri);',
        'extern mode_t edos_create_mode(void);\n      fd = redir_open (redirectee_word, redirect->flags, edos_create_mode(), ri);')
# A second descriptor sees only committed EFS data. Large here-documents
# use a temporary file instead of a pipe (e.g. Autoconf's config.status).
replace('redir.c', 'r = heredoc_write (fd, document, document_len);',
        'r = heredoc_write (fd, document, document_len);\n  if (!r && fsync(fd) < 0) r = errno;')
