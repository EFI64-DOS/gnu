def libs(work,src,b,out,incl,put,config,includes,shlex,re):
    for k in ('gmp','mpfr','mpc','libcpp','libdecnumber','libiberty'):
        lib=k.startswith('lib')
        root=(b/k if lib else work/(k+'-build'))
        source=src/k if lib else work/(k+'-src')
        inc=out/k
        inc.mkdir(exist_ok=True)
        opts=['-D_LONG_LONG_LIMB']
        if k!='mpfr':
            cfg=config((root/'config.h').read_text()).replace('SIZEOF_UNSIGNED_LONG 8','SIZEOF_UNSIGNED_LONG 4')
            cfg=re.sub('^#define HAVE_(REALPATH|POSIX_SPAWN[P]?|WAIT4|VFORK|WORKING_VFORK) 1','',cfg,flags=re.M)
            put(inc/'config.h',re.sub('^#define HAVE_SYS(?:_)?SYSCTL_H 1|^#define HAVE_SYSCTL 1','',cfg,flags=re.M))
            opts+=['-DHAVE_CONFIG_H']
        else:
            defs=re.search('^DEFS = (.*)',(root/'src/Makefile').read_text(),re.M)[1]
            opts+=[s for s in shlex.split(defs) if not re.search('THREAD|GETRUSAGE|CONSTRUCTOR|FESETROUND|FLOAT16',s)]
        if k=='gmp':opts+=['-D__GMP_WITHIN_GMP']
        opts+=includes(inc,root,source,source/'src',root/'src',source/'include',source/'bid',work/'install/include',src/'include',incl)
        files=root.glob('*.o') if lib else root.rglob('*.o')
        for o in files:
            sub=o.parent.relative_to(root)
            if o.stem=='lrealpath' or 'tests' in sub.parts or sub.parts and sub.parts[0] not in ('mpn','mpz','mpq','mpf','printf','scanf','rand','src'):continue
            name=o.stem
            suffix='.cc' if k=='libcpp' else '.c'
            f=next((d/(name+suffix) for d in (o.parent,source/sub,source/'bid',source/'dpd') if (d/(name+suffix)).exists()),None)
            if f is None:
                print('missing',o)
                continue
            if k=='libcpp' and name=='files':
                text=f.read_text().replace('file->buffer = _cpp_convert_input','off_t converted_size = 0;\n  file->buffer = _cpp_convert_input').replace('&file->st.st_size);','&converted_size);\n  file->st.st_size = converted_size;')
                f=inc/'files.cc'
                from headers import patch_files
                put(f,patch_files(text))
            if k=='libiberty' and name=='fopen_unlocked':
                text=f.read_text().split('FILE *\nfreopen_unlocked')[0]
                f=inc/'fopen_unlocked.c'
                put(f,text)
            extra=['-DOPERATION_'+name] if k=='gmp' else []
            if name=='pex-unix':extra+=['-Dvfork=fork']
            yield '-'.join((k,*sub.parts,name)),f,opts+extra
