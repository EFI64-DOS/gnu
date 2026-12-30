# SPDX-License-Identifier: GPL-3.0-or-later
"""Install upstream Libtool and its native TinyCC configuration."""
from pathlib import Path
import shutil
import sys

here = Path(__file__).resolve().parent
src = here / 'upstream'
helpers = here.parent / 'bootstrap/upstream/build-aux'
usr = Path(sys.argv[1]) / 'usr'
aux = usr / 'share/libtool/build-aux'
aux.mkdir(parents=True)
macros = usr / 'share/aclocal'
version = '2.6.2'
ltdl = usr / 'share/libtool/libltdl'
shutil.copytree(src / 'libltdl', ltdl)
files = ['libtool.m4', 'ltargz.m4', 'ltdl.m4', 'ltoptions.m4', 'ltsugar.m4',
         'ltversion.m4', 'lt~obsolete.m4']
settings = dict(PACKAGE='libtool', VERSION=version, package_revision=version,
                MACRO_VERSION=version, MACRO_REVISION=version, MACRO_SERIAL='20260716',
                PACKAGE_BUGREPORT='bug-libtool@gnu.org', PACKAGE_URL='https://www.gnu.org/software/libtool/',
                host_triplet='x86_64-unknown-efi64dos', prefix='/usr', datadir='/usr/share',
                aclocaldir='/usr/share/aclocal', pkgdatadir='/usr/share/libtool/libltdl',
                pkgauxdir='/usr/share/libtool/build-aux', auxscriptsdir='/usr/share/libtool/build-aux',
                pkgaux_files='ltmain.sh', pkgmacro_files=' '.join(files),
                pkgltdl_files=' '.join(sorted(str(f.relative_to(ltdl)) for f in ltdl.rglob('*') if f.is_file())),
                GREP='grep', EGREP='grep -E', FGREP='grep -F', LN_S='cp', SED='sed')

def configure(path):
    text = path.read_text()
    if path.name == 'libtoolize.in':
        text = text.replace(': ${AUTOCONF=', ': ${M4=/usr/bin/m4.exe}\n: ${AUTOCONF=', 1)
    for key, value in settings.items():
        text = text.replace('@' + key + '@', value)
    return text.replace('#! /usr/bin/env sh', '#!/bin/sh.exe', 1)

for name in files:
    text = configure(src / 'm4' / ('ltversion.in' if name == 'ltversion.m4' else name))
    if name == 'ltoptions.m4':
        # An uninstalled .dynll is outside the system loader search path.
        text = text.replace('[_LT_ENABLE_SHARED])', '[_LT_ENABLE_SHARED([no])])', 1)
    if name == 'libtool.m4':
        # Keep the upstream option parsing. Avoid Unix linker probes on EDOS.
        marker = '\n_LT_SETUP\n'
        assert text.count(marker) == 1
        text = text.replace(marker, '\n' + (here / 'native.m4').read_text())
    (macros / name).write_text(text)
for name in ['funclib.sh', 'options-parser', 'extract-trace']:
    shutil.copyfile(helpers / name, aux / name)
for name in ['config.guess', 'config.sub', 'install-sh', 'compile', 'depcomp', 'missing']:
    shutil.copyfile(usr / 'share/automake-1.20' / name, aux / name)
(usr / 'bin/libtoolize').write_text(configure(src / 'libtoolize.in'))
main = configure(src / 'build-aux/ltmain.in')
# Inline the helper scripts so generated projects need no installed Libtool.
# EDOS has no rpath relink step. Emit an executable at the requested
# path, without a Unix wrapper script named *.exe.
main = main.replace('    no_install=no', '    no_install=yes', 1)
lines = main.splitlines(keepends=True)
for i, line in enumerate(lines):
    if line.startswith('. `echo "$0"'):
        lines[i] = (helpers / line.split('"')[-2]).read_text() + '\n'
# This shell helper normally comes from the host linker probes.
macro = (src / 'm4/libtool.m4').read_text()
helper = macro.split('[[# func_munge_path_list', 1)[1].split(']])# _LT_PREPARE_PATH_LIST', 1)[0]
lines.insert(1, configure(here / 'edos.sh') + '# func_munge_path_list' + helper.replace('@S|@', '$'))
for dest in [aux / 'ltmain.sh', usr / 'bin/libtool']:
    dest.write_text(''.join(lines))
