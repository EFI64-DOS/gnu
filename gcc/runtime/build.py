# SPDX-License-Identifier: GPL-3.0-or-later
"""Cross-build the guest's static GCC runtime using the same backend as cc1plus."""
import concurrent.futures as futures
import os, re, shutil, subprocess as sp, sys
from pathlib import Path

for key in ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH"):
    os.environ.pop(key, None)
here = Path(__file__).resolve().parent
work, build, out = (Path(p).resolve() for p in sys.argv[1:4])
src = here.parent/'upstream'
gcc = work/'gcc-build/gcc'
lib = src/'libstdc++-v3'
lg = src/'libgcc'
sdk = build/'musl-libc/edos/include'
stage = out/'stage/usr'
inc = stage/'include/c++'
bits = inc/'bits'
libs = stage/'lib64'
for p in (bits,libs,out/'obj'):
    p.mkdir(parents=True,exist_ok=True)

def copy(source,dest):
    dest.parent.mkdir(parents=True,exist_ok=True)
    if not dest.exists() or dest.read_bytes()!=source.read_bytes():
        shutil.copyfile(source,dest)

for name in ('COPYING3','COPYING.RUNTIME'):
    copy(src/name,stage/'share/licenses/gcc'/name)
for f in (gcc/'include').glob('*.h'):
    if not (sdk/f.name).exists():
        copy(f,stage/'include/gcc'/f.name)
for name in 'std c_global c_compatibility bits ext backward debug experimental tr1 tr2 parallel pstl decimal'.split():
    root=lib/'include'/name
    for f in root.rglob('*'):
        if name=='c_compatibility' and f.name not in 'complex.h fenv.h tgmath.h math.h stdatomic.h stdbit.h stdckdint.h stdlib.h'.split():
            continue
        if f.is_file() and f.suffix in ('','.h','.tcc') and not f.name.startswith(('Makefile','ChangeLog')):
            copy(f,(inc if name in ('std','c_global','c_compatibility') else inc/name)/f.relative_to(root))
for f in (lib/'include/precompiled').glob('*.h'):
    copy(f,bits/f.name)
sup=lib/'libsupc++'
for name in 'exception initializer_list new typeinfo compare cxxabi.h'.split():
    copy(sup/name,inc/name)
for f in sup.glob('*.h'):
    if f.name!='cxxabi.h': copy(f,bits/f.name)
for path in ('cpu/generic/opt/bits/opt_random.h cpu/generic/atomic_word.h cpu/generic/cpu_defines.h cpu/generic/cxxabi_tweaks.h '
             'os/generic/ctype_base.h os/generic/ctype_inline.h os/generic/os_defines.h os/generic/error_constants.h '
             'locale/generic/c_locale.h:c++locale.h locale/generic/messages_members.h locale/generic/time_members.h '
             'io/basic_file_stdio.h:basic_file.h io/c_io_stdio.h:c++io.h allocator/new_allocator_base.h:c++allocator.h').split():
    f,_,name=path.partition(':')
    copy(lib/'config'/f,bits/(name or Path(f).name))
(bits/'largefile-config.h').write_text('// off_t is always 64 bits on EDOS.\n')
copy(lg/'unwind-generic.h',inc/'unwind.h')
copy(lg/'gthr-posix.h',bits/'gthr-default.h')
copy(lg/'gthr.h',bits/'gthr.h')
copy(lg/'gthr-single.h',bits/'gthr-single.h')
config=(lib/'include/bits/c++config').read_text()
for key,val in dict(_GLIBCXX_RELEASE=(src/"gcc/BASE-VER").read_text().split(".")[0],__GLIBCXX__=(src/'gcc/DATESTAMP').read_text().strip(),
                    _GLIBCXX_HAVE_ATTRIBUTE_VISIBILITY=0,_GLIBCXX_EXTERN_TEMPLATE=0,
                    _GLIBCXX_USE_DUAL_ABI=0,_GLIBCXX_USE_CXX11_ABI=0,
                    _GLIBCXX_INLINE_VERSION=0,_GLIBCXX_USE_ALLOCATOR_NEW=1).items():
    config=re.sub('^#define '+key+' *$', '#define '+key+' '+str(val),config,flags=re.M)
config=config.replace('#  define _GLIBCXX_USE_FLOAT128','/* No quadmath runtime. */')
config+=(here/'features.h').read_text()+'\n#endif\n'
(bits/'c++config.h').write_text(config)

flags='-quiet -Os -fno-stack-protector -mno-stack-arg-probe -mno-red-zone -mlong-double-64 -fno-asynchronous-unwind-tables -fno-unwind-tables -mcmodel=small -U_WIN32 -U_WIN64 -U__MINGW32__ -U__MINGW64__ -D__EDOS__=1 -D__EFI64DOS__=1 -D_GNU_SOURCE -nostdinc'.split()
def compile_unit(job):
    f,opts=job
    obj=out/'obj'/(f.parent.name+'-'+f.stem+'.o')
    asm=obj.with_suffix('.s')
    log=obj.with_suffix('.log')
    # CMake schedules this command only when the SDK or compiler changes.
    # Always regenerate objects so a changed internal header cannot leave
    # stale template instantiations or unwind metadata in the archive.
    cpp=f.suffix=='.cc'
    cmd=[gcc/('cc1plus' if cpp else 'cc1'),*flags]
    if cpp: cmd+=['-std=gnu++17','-fexceptions','-frtti','-fno-use-cxa-atexit']
    cmd+=[*opts,'-I'+str(lg),'-I'+str(sup),'-I'+str(lib/'src/c++11'),'-isystem',inc,'-isystem',inc/'backward','-isystem',sdk,'-isystem',gcc/'include',f,'-o',asm]
    if f.stem in ("limits","placeholders","codecvt","strstream"): cmd.append("-std=gnu++14")
    if f.stem in ('locale_init','localename'): cmd.append('-std=gnu++11')
    if f.stem in ('bitmap_allocator','ios_locale','ios_failure','stdexcept','globals_io'): cmd.append('-std=gnu++98')
    with log.open('w') as fp:
        for args in [cmd,['x86_64-w64-mingw32-as',asm,'-o',obj]]:
            if sp.call(args,stdout=fp,stderr=sp.STDOUT):
                print(f.name, next((line for line in log.read_text().splitlines() if 'error:' in line),log.read_text()[:125]),flush=True)
                return None
    return obj

sj=out/'unwind-sjlj.c'
text=(lg/'unwind-sjlj.c').read_text()
text=text[:text.index('#include "tconfig.h"')]+'''#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define gcc_assert(x) ((x) ? (void)0 : abort())
#include <unwind.h>
#include <bits/gthr.h>
'''+text[text.index('#ifdef __USING_SJLJ_EXCEPTIONS__'):]
if not sj.exists() or sj.read_text()!=text:sj.write_text(text)
jobs=[(sj,[]),(here/"ctors.c",[])]
jobs.append((here/'directory.c',[]))
jobs.append((src/'libiberty/cp-demangle.c',
             ['-DIN_GLIBCPP_V3','-DHAVE_STDLIB_H','-DHAVE_STRING_H',
              '-DHAVE_ALLOCA_H','-I'+str(src/'include')]))
for f in sorted(sup.glob('*.cc')):
    if f.stem not in ('eh_arm','eh_tm','atexit_arm','vtv_stubs'):
        jobs.append((f,[]))
for folder,names in [('c++98','compatibility bitmap_allocator pool_allocator mt_allocator hash_tr1 hashtable_tr1 list_associated list_associated-2 strstream tree list list-aux list-aux-2 stdexcept globals_io complex_io valarray ios_init ios_locale locale locale_facets streambuf istream istream-string ios_failure codecvt'),
                     ('c++11','assert_fail condition_variable debug futex snprintf_lite functexcept hash_c++0x hashtable_c++0x ctype cow-system_error system_error functional shared_ptr placeholders limits ios ios_errcat cow-stdexcept locale_init localename codecvt chrono mutex thread future random regex'),
                     ('c++17','fs_dir fs_ops fs_path memory_resource floating_from_chars floating_to_chars'),
                     ('c++20','atomic clock format syncbuf tzdb'),
                     ('c++23','print'),
                     ('c++26','text_encoding debugging')]:
    for name in names.split():
        opts=[]
        if folder in ('c++20','c++23','c++26'):
            opts=['-std=gnu++26','-fno-access-control']
        jobs.append((lib/'src'/folder/(name+'.cc'),opts))
for f in (lib/"config/locale/generic").glob("*.cc"):
    jobs.append((f,[]))
for f in ("io/basic_file_stdio.cc","os/generic/ctype_configure_char.cc"):
    jobs.append((lib/"config"/f,[]))
with futures.ThreadPoolExecutor(int(os.getenv('GCC_GUEST_JOBS','8'))) as pool:
    objects=list(pool.map(compile_unit,jobs))
if None in objects: sys.exit('See compiler logs in '+str(out/'obj'))
def archive(name,files):
    tmp=out/name
    tmp.unlink(missing_ok=True)
    ar=Path(os.getenv('LLVM_ROOT','/opt/homebrew/opt/llvm'))/'bin/llvm-ar'
    sp.run([ar,'rcs',tmp,*files],check=True)
    tmp.replace(libs/name)
archive('libstdc++.a',objects[2:])

# Reuse GCC's machine-specific helper selection, excluding the Win32 CRT,
# Win32 threads and XFmode conversions (EFI64-DOS uses binary64 long double).
base = gcc.parent
target = base/'x86_64-w64-mingw32/libgcc'
env = dict(os.environ,C_INCLUDE_PATH=str(sdk))
if not (target/'Makefile').exists():
    sp.run(['make','-o','maybe-all-gcc','configure-target-libgcc'],cwd=base,env=env,check=True)
mk = out/'libgcc.mk'
mk.write_text(r"""edos_objects := $(filter-out _trampoline.o __main.o _ctors.o extendhfxf2.o extendxftf2.o truncxfhf2.o trunctfxf2.o truncxfbf2.o fixxfbitint.o floatbitintxf.o enable-execute-stack.o gthr-win32-cond.o gthr-win32.o,$(libgcc-objects))
.PHONY: edos
edos: $(edos_objects)
	@printf '%s\n' $(edos_objects) > edos-objects.list
""")
sp.run(['make','-s','-j8','-f','Makefile','-f',mk,'edos',
        'CFLAGS=-Os -mno-red-zone -mlong-double-64 -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-stack-arg-probe'],
        env=env,cwd=target,check=True)
archive('libgcc.a',objects[:2]+[target/f for f in (target/'edos-objects.list').read_text().split()])
