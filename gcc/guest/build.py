"""Recompile the generated GCC C and C++ frontends and x86 backend for EDOS."""
from pathlib import Path
import sys,os,re,subprocess as sp,concurrent.futures as futures,shlex
for key in ("CPATH","CPLUS_INCLUDE_PATH","C_INCLUDE_PATH"):os.environ.pop(key,None)
work,build,out=map(lambda s:Path(s).absolute(),sys.argv[1:4])
sdk=build/'musl-libc/edos'
if not (work/'gcc-build/gcc/cc1plus').exists() or sys.argv[4:] or (work/'gcc-build/.edos-options').exists():
    sp.run([sys.executable,Path(__file__).parent.parent/'build-cross.py',work,*sys.argv[4:]],check=True)

out.mkdir(parents=True,exist_ok=True)
here=Path(__file__).resolve().parent
llvm=Path(os.getenv("LLVM_ROOT","/opt/homebrew/opt/llvm"))
libcxx=llvm/"include/c++/v1"
src=work/'gcc-src'
b=work/'gcc-build'
incl=out/'inc'
incl.mkdir(exist_ok=True)
def put(p,t):
    if not p.exists() or p.read_text()!=t:p.write_text(t)
def config(t):
    t=re.sub(r'^#define (HAVE_(?:isl|CF\w+|ICONV\w*|ZSTD\w*|MMAP\w*|.*UNLOCKED|LANGINFO\w*|NL_LANGINFO|WCSWIDTH|GETRUSAGE|GETRLIMIT|SETRLIMIT|FSTATAT|FTW_H)|ENABLE_\w*CHECKING) .*$',r'/* disabled \1 */',t,flags=re.M)
    t=re.sub(r'^#define (HAVE_DECL_\w+_UNLOCKED) 0$',r'#define \1 1',t,flags=re.M)
    return t.replace('#define CHECKING_P 1','#define CHECKING_P 0').replace('#define SIZEOF_LONG 8','#define SIZEOF_LONG 4')
for p in (b/'gcc').glob('*.h'):
    target=incl/p.name
    if p.name in ('auto-host.h','config.h'):
        put(target,config(p.read_text()))
    elif not target.exists():target.symlink_to(p)
t=(libcxx/'__config_site').read_text()
t=re.sub(r'(#define _LIBCPP_HAS_(?:THREADS|LOCALIZATION|VENDOR_AVAILABILITY_ANNOTATIONS|FILESYSTEM|RANDOM_DEVICE)) 1',r'\1 0',t)
put(incl/'__config_site',t.replace('_LIBCPP_HAS_MUSL_LIBC 0','_LIBCPP_HAS_MUSL_LIBC 1').replace('BACKEND_LIBDISPATCH','BACKEND_SERIAL'))
flags=['--target=x86_64-w64-windows-gnu','-U_WIN32','-U_WIN64','-U__MINGW32__','-U__MINGW64__','-D_GNU_SOURCE','-D__EDOS__','-D__EFI64DOS__','-nostdlibinc','-nostdinc++','-fno-stack-protector','-mno-stack-arg-probe','-mno-red-zone','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-mlong-double-64','-ffunction-sections','-fdata-sections','-Os','-w','-ferror-limit=4','-c']
def includes(*paths):
    return ['-I'+str(p) for p in paths]
def compile_one(job):
    name,p,opts=job
    o=out/(name+'.obj')
    log=out/(name+'.log')
    if o.exists() and o.stat().st_mtime>max(stamp,p.stat().st_mtime):return
    cpp=p.suffix in ('.cc','.cpp')
    cmd=[llvm/'bin/clang',*flags,*opts]
    if cpp:cmd+=['-std=gnu++17','-fno-exceptions','-fno-rtti','-fno-threadsafe-statics','-fno-use-cxa-atexit','-isystem',libcxx]
    cmd+=['-isystem',sdk/'include',p,'-o',o]
    r=sp.run(cmd,stdout=sp.PIPE,stderr=sp.STDOUT,text=True)
    if r.returncode:
        log.write_text(r.stdout+'\n'+shlex.join(map(str,cmd)))
        print(name,next((s for s in r.stdout.splitlines() if 'error:' in s),r.stdout[:100]),flush=True)
        return 1
    log.unlink(missing_ok=True)
def gccjobs():
    for dep in sorted((b/'gcc').rglob('*.Po')):
        rel=dep.parent.parent.relative_to(b/'gcc')/dep.stem
        if rel.parts[0] in ('build','lto','fortran','go','rust','d','ada','jit','cobol','m2'):continue
        line=dep.read_text().replace('\\\n',' ').split()
        if len(line)<2:continue
        p=b/'gcc'/line[1]
        if p.suffix not in ('.cc','.c'):continue
        if rel.name in ('gcc','collect2','gcc-ar','gcc-nm','gcc-ranlib','gcov','gcc-main','ggc-none','host-aarch64-darwin','host-darwin','lto-wrapper','gcov-tool','gcov-dump','gcov-tool-main','gengtype'):continue
        opts=['-DBASEVER="'+(src/'gcc/BASE-VER').read_text().strip()+'"','-DPREFIX="/usr"','-DSTANDARD_EXEC_PREFIX="/usr/libexec/"','-DTARGET_MACHINE="x86_64-w64-mingw32"','-DENABLE_EXTRA_CHECKING=0','-I'+str(src/'zlib'),'-D_LONG_LONG_LIMB' ,'-DIN_GCC','-include',incl/'config.h','-DCROSS_DIRECTORY_STRUCTURE','-DHAVE_CONFIG_H','-DTARGET_NAME="x86_64-w64-mingw32"',*includes(incl,b/'gcc',b/'gcc'/rel.parent,src/'gcc',src/'gcc'/rel.parent,src/'include',src/'libcpp/include',src/'libcody',work/'install/include',src/'libdecnumber',src/'libdecnumber/bid',b/'libdecnumber',src/'libbacktrace')]
        if rel.name=='module': opts.append('-DHOST_MACHINE="x86_64-efi64dos"')
        if rel.name=='sarif-sink':
            text=p.read_text().replace('const char * const socket_name = getenv (env_var_name);','const char * const socket_name = nullptr;')
            p=out/'sarif-sink.cc'
            put(p,text)
        yield 'gcc-'+str(rel).replace('/','-'),p,opts
    for name in ('host-default','config/winnt-c','config/mingw/msformat-c','config/mingw/winnt','config/mingw/winnt-dll','config/mingw/winnt-stubs'):
        yield 'special-'+name.split('/')[-1],src/'gcc'/(name+'.cc'),opts
jobs=list(gccjobs())
for obj in (b/'libcody').glob('*.o'):
    jobs.append(('cody-'+obj.stem,src/'libcody'/(obj.stem+'.cc'),['-DSRCDIR="libcody"',*includes(b/'libcody',src/'libcody',incl)]))
for name in ('state','nounwind','alloc'):
    jobs.append(('trace-'+name,src/'libbacktrace'/(name+'.c'),includes(b/'libbacktrace',src/'libbacktrace')))
for name in ('posix','pipes'):
    jobs.append(('gnu-'+name,here.parent.parent/'gnulib/src'/(name+'.c'),[]))
jobs.extend([('port',here/'port.c',[]),('cxx',here/'cxx.cc',includes(incl))])
for p in (b/'zlib').glob('libz_a-*.o'):
    jobs.append(('zlib-'+p.stem,src/'zlib'/(p.stem[7:]+'.c'),['-DHAVE_UNISTD_H']))
jobs.append(('runtime',here.parents[2]/'musl-libc/runtime/syscalls.c',['-DEDOS_RUNTIME_LIBRARY','-DEFI64DOS_HEAP_SIZE=PTRDIFF_MAX']))
from libraries import libs
jobs+=list(libs(work,src,b,out,incl,put,config,includes,shlex,re))
from headers import headers
headers(sdk,out,put)
stamp=max(p.stat().st_mtime for p in [Path(__file__),incl/'__config_site',incl/'auto-host.h',out/'libcpp/guest-headers.h'])
if len(jobs)<1000:raise SystemExit("Incomplete GCC build tree, rebuild gnu-cross-gcc")

print('compiling',len(jobs),flush=True)
with futures.ThreadPoolExecutor(int(os.getenv('GCC_GUEST_JOBS','8'))) as pool:
    if any(list(pool.map(compile_one,jobs))):sys.exit(1)

# Keep all backend passes reachable from the C frontend. The archive must
# contain only current target objects, never host generator executables.
from pack import pack_edos
archive=out/'compiler.lib'
objects=[name+'.obj' for name,_,_ in jobs]
if len(set(objects))!=len(objects):raise SystemExit('Duplicate GCC object name')
sp.run([llvm/'bin/llvm-ar','rcs','new.lib',*objects],cwd=out,check=True)
(out/'new.lib').replace(archive)
for frontend,lang,prefix in [('CC1','gcc-c-c-lang','gcc-c-c-'),('CC1PLUS','gcc-cp-cp-lang','gcc-cp-')]:
    objects=[name+'.obj' for name,_,_ in jobs if name.startswith(prefix) and name!=lang and 'spec' not in name]
    sp.run(['lld-link','/entry:_start','/subsystem:console','/nodefaultlib','/opt:ref',
            '/out:'+frontend+'.pe','/map:'+frontend+'.map','port.obj','runtime.obj','gcc-main.obj',
            lang+'.obj',*objects,archive,build/'libefi64dos_musl.a'],cwd=out,check=True)
    (build/(frontend+'.EXE')).write_bytes(pack_edos((out/(frontend+'.pe')).read_bytes()))
