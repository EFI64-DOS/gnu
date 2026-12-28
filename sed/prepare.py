from pathlib import Path
import re,sys
src=Path(__file__).parent/'upstream/sed'
for name in ('sed.h','utils.h','sed.c','compile.c','execute.c','debug.c','utils.c'):
    text=(src/name).read_text()
    text=re.sub(r'^#include [<"](idx|acl|binary-io|c-ctype|dfa|flexmember|fwriting|gettext|ignore-value|localeinfo|mcel|min-eloop-threshold|minmax|obstack|progname|quotearg|read-file|selinux/selinux|stdckdint|unlocked-io|version-etc|version|xalloc)\.h[>"]','',text,flags=re.M)
    (Path(sys.argv[1])/name).write_text(text)
def adapt(name,start,end,repl=''):
    p=Path(sys.argv[1])/name
    s=p.read_text()
    i=s.index(start)
    j=s.index(end,i)
    p.write_text(s[:i]+repl+s[j:])
adapt('sed.h','SED_INLINE idx_t\nc32rtomb1','/* Use this to suppress',
      'SED_INLINE idx_t c32rtomb1(char *s,unsigned ch) { *s=ch;return 1; }\n')
adapt('execute.c','      if (is_selinux_enabled','      output_file.fp = ck_mkstemp')
adapt('execute.c','      if (reset_fscreatecon)','      if (!output_file.fp)')
# EFS checks ownership and permissions when closing a dirty file. Finish
# write-back before restoring metadata, and do both before renaming.
adapt('execute.c','      xcopy_acl','      if (!streq (in_place_extension',"""
      ck_fclose (input->fp);
      ck_fclose (output_file.fp);
      if (!getuid() && chown(input->out_file_name,input->st.st_uid,input->st.st_gid))
        panic("cannot preserve owner");
      if (chmod(input->out_file_name,input->st.st_mode & 0777))
        panic("cannot preserve mode");
""")
adapt('utils.c','  mode_t save_umask','  FILE *fp = NULL;', '  int fd = mkstemp(template);\n  int err=errno;\n')
