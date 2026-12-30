# SPDX-License-Identifier: GPL-3.0-or-later
"""Stage GNU tools from the configured upstream checkouts for EDOS."""
from pathlib import Path
import os,shutil,subprocess,sys,tempfile
here=Path(__file__).resolve().parent
stage,perl,m4,expr,host_m4=map(Path,sys.argv[1:])
if stage.exists(): shutil.rmtree(stage)
shutil.copytree(perl,stage)
bin=stage/'usr/bin'
share=stage/'usr/share'
ac=here/'autoconf/upstream'
am=here/'automake/upstream'
shutil.copyfile(m4,bin/'m4.exe')

for name,root in [('autoconf',ac),('automake',am),('m4',here/'m4/upstream')]:
    docs=share/'doc'/name
    docs.mkdir(parents=True)
    for f in root.glob('COPYING*'): shutil.copyfile(f,docs/f.name)

def generate(src,dest,values):
    s=src.read_text()
    for k,v in values.items(): s=s.replace('@'+k+'@',v)
    dest.parent.mkdir(parents=True,exist_ok=True)
    dest.write_text(s.replace('#! /usr/bin/perl.exe','#!/usr/bin/perl.exe'))

def settings(name,version):
    return dict(PACKAGE=name,PACKAGE_NAME='GNU '+name.capitalize(),
                PACKAGE_VERSION=version,PACKAGE_TARNAME=name,VERSION=version,
                PACKAGE_STRING='GNU '+name.capitalize()+' '+version,
                PACKAGE_BUGREPORT='bug-'+name+'@gnu.org',
                PACKAGE_URL='https://www.gnu.org/software/'+name+'/',
                configure_input='Generated for EFI64-DOS',RELEASE_YEAR='2026',
                prefix='/usr',bindir='/usr/bin',datadir='/usr/share',
                SHELL='/bin/sh.exe',PERL='/usr/bin/perl.exe',AWK='awk')
a=settings('autoconf','2.73')
a.update(pkgdatadir='/usr/share/autoconf',PERL_FLOCK='no',M4='/usr/bin/m4.exe',
         M4_GNU='--gnu',M4_DEBUGFILE='--debugfile')
for n in ('autoconf','autoheader','autom4te'): a[n+'-name']=n
for f in (ac/'bin').glob('*.in'): generate(f,bin/f.stem,a)
lib=share/'autoconf'
for f in (ac/'lib').glob('*/*'):
    if f.suffix in ('.pm','.m4'):
        to=lib/f.parent.name/f.name
        to.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(f,to)
generate(ac/'lib/autoconf_version.in',lib/'autoconf_version.m4',a)
generate(ac/'lib/autom4te.in',lib/'autom4te.cfg',a)
(lib/'autoscan').mkdir()
b=settings('automake','1.20')
b.update(APIVERSION='1.20',am_AUTOCONF='autoconf',am_AUTOM4TE='autom4te',
         pkgvdatadir='/usr/share/automake-1.20',automake_acdir='/usr/share/aclocal-1.20',
         system_acdir='/usr/share/aclocal',scriptdir='/usr/share/automake-1.20')
for f in (am/'bin').glob('*.in'):
    generate(f,bin/f.stem,b)
    shutil.copyfile(bin/f.stem,bin/(f.stem+'-1.20'))
lib=share/'automake-1.20'
for sub in ('am','Automake'):
    for f in (am/'lib'/sub).iterdir():
        if f.suffix in ('.am','.pm'):
            (lib/sub).mkdir(parents=True,exist_ok=True)
            shutil.copyfile(f,lib/sub/f.name)
generate(am/'lib/Automake/Config.in',lib/'Automake/Config.pm',b)
for name in 'COPYING INSTALL ar-lib compile config.guess config.sub depcomp install-sh mdate-sh missing mkinstalldirs py-compile tap-driver.sh test-driver texinfo.tex ylwrap'.split():
    shutil.copyfile(am/'lib'/name,lib/name)
# Native triplet for projects using AC_CANONICAL_BUILD or AC_CANONICAL_HOST.
guess=lib/'config.guess'
sub=lib/'config.sub'
guess.write_text(guess.read_text().replace('UNAME_MACHINE=`', """if test "`uname -s`" = EFI64-DOS; then
    echo "`uname -m`-unknown-efi64dos"
    exit 0
fi
UNAME_MACHINE=`""",1))
sub.write_text(sub.read_text().replace('| os2* ', '| efi64dos* | os2* ',1))
(share/'aclocal').mkdir()
(share/'aclocal-1.20').mkdir()
for f in (am/'m4').glob('*.m4'): shutil.copyfile(f,share/'aclocal-1.20'/f.name)
shutil.copytree(am/'m4/internal',share/'aclocal-1.20/internal')
shutil.copyfile(am/'m4/acdir/README',share/'aclocal/README')

# Runtime helpers used by generated configure and config.status scripts.
shutil.copyfile(expr,bin/'expr.exe')
ppt=here.parent/'perlpowertools/upstream'
for name in 'date id tr sort xargs cmp tail wc cut tee uniq'.split():
    source=(ppt/'bin'/name).read_text()
    (bin/name).write_text(source.replace('#!/usr/bin/perl','#!/usr/bin/perl.exe',1))
for name,root in [('perlpowertools',ppt),('coreutils',here/'coreutils/upstream'),
                  ('gmp',here/'gmp/upstream'),('make',here/'make/upstream'), ('libtool',here/'libtool/upstream')]:
    docs=share/'doc'/name
    docs.mkdir(parents=True,exist_ok=True)
    for pattern in ('LICENSE*','COPYING*'):
        for f in root.glob(pattern):
            if f.is_file(): shutil.copyfile(f,docs/f.name)
# Leave generated configure scripts portable. Apply host defaults through
# Autoconf's site mechanism, respecting explicit compiler choices.
for prefix in (stage/'usr/local',stage/'usr'):
    (prefix/'share').mkdir(exist_ok=True,parents=True)
    (prefix/'share/config.site').write_text("""# EFI64-DOS compiler and executable discovery
: "${ac_executable_extensions:=.exe}"
if test -z "$CC" && ! command -v gcc >/dev/null && ! command -v cc >/dev/null; then
  CC=tcc
fi
""")

# Match lib/freeze.mk and lib/local.mk. Resolve input files relative to
# the macro directory so host checkout paths never enter frozen states.
lib=share/'autoconf'
with tempfile.TemporaryDirectory() as tmp:
    cfg=Path(tmp)/'autom4te.cfg'
    cfg.write_text((lib/'autom4te.cfg').read_text().replace('/usr/share/autoconf','.'))
    env=dict(os.environ,M4=str(host_m4),autom4te_perllibdir=str(lib),
             AC_MACRODIR=str(lib),AUTOM4TE_CFG=str(cfg))
    def run(language,*args):
        return subprocess.check_output(['perl',bin/'autom4te','--cache','','-M','-l',language,*args],
                                       cwd=lib,env=env)
    for lang,path in [('M4sugar','m4sugar/m4sugar'),('M4sh','m4sugar/m4sh'),
                      ('Autoconf-without-aclocal-m4','autoconf/autoconf'),('Autotest','autotest/autotest')]:
        run(lang,'-F','-o',path+'.m4f')
    mappings=run('Autoconf-without-aclocal-m4','-tAN_OUTPUT:$1: $2\t\t$3').decode().splitlines()
    pre=(ac/'lib/autoscan/autoscan.pre').read_text().splitlines()
    comments=[s for s in pre if s.startswith('#')]
    mappings.extend(s for s in pre if s and not s.startswith('#'))
    (lib/'autoscan/autoscan.list').write_text('\n'.join(comments+sorted(mappings))+'\n')
shutil.copyfile(here/'examples/autotools.sh',share/'doc/autoconf/example.sh')
shutil.copyfile(here/'examples/libtool.sh',share/'doc/libtool/example.sh')
