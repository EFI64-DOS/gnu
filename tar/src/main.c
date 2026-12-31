// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "archive.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void help(void) {
    puts("Usage: tar -c|-t|-x [-azvO] [-f ARCHIVE] [-C DIR] [FILE...]\n"
         "  -c, --create       create a GNU tar archive\n"
         "  -t, --list         list archive members\n"
         "  -x, --extract      extract into an empty directory\n"
         "  -z, --gzip         gzip compression (automatic on read)\n"
         "  -a, --auto-compress  select compression by suffix\n"
         "  -O, --to-stdout    extract regular files to standard output\n"
         "  -h, --dereference    --format=gnu|ustar   --exclude=PATTERN   --strip-components=N");
}

static _Noreturn void invalid(const char *arg) {
    fprintf(stderr,"tar: invalid option or argument '%s' (try --help)\n",arg);
    exit(2);
}

static const struct { const char *name; char key; } options[]={
    {"create",'c'},{"list",'t'},{"extract",'x'},{"get",'x'},{"gzip",'z'},
    {"gunzip",'z'},{"auto-compress",'a'},{"dereference",'h'},{"verbose",'v'},{"to-stdout",'O'},
    {"file",'f'},{"directory",'C'},{"format",'H'},{"exclude",1},{"strip-components",2}
};

int main(int argc,char **argv) {
    TarOptions o={.file="-"};
    int count=0,list=0,literal=0;
    for (int i=1;i<argc;i++) {
        char *arg=argv[i],*keys=arg,*value=NULL;
        char one[2]={0};
        int old=i==1 && *arg!='-';
        if (literal || (!old && (*arg!='-' || !arg[1]))) { argv[count++]=arg; continue; }
        if (!strcmp(arg,"--")) { literal=1; continue; }
        if (!strcmp(arg,"--help")) { help(); return 0; }
        if (!strcmp(arg,"--version")) { puts("tar (GNU tar) 1.35.90 - EFI64-DOS port"); return 0; }
        if (!old) keys++;
        if (*keys=='-') {
            size_t len=strcspn(++keys,"=");
            for (unsigned n=0;n<sizeof options/sizeof *options;n++)
                if (strlen(options[n].name)==len && !strncmp(keys,options[n].name,len))
                    one[0]=options[n].key;
            if (!one[0]) invalid(arg);
            if (keys[len]) value=keys+len+1;
            keys=one;
        }
        while (*keys) {
            char c=*keys++;
            if (strchr("fCH\1\2",c)) {
                if (!value && *keys && !old) { value=keys; keys=""; }
                if (!value && ++i<argc) value=argv[i];
                if (!value || !*value) invalid(arg);
                if (c=='f') o.file=value;
                if (c=='C') o.directory=value;
                if (c=='H') {
                    o.ustar=!strcmp(value,"ustar");
                    if (!o.ustar && strcmp(value,"gnu")) invalid(value);
                }
                if (c==1) o.exclude=value;
                if (c==2) {
                    char *end;
                    long n=strtol(value,&end,10);
                    if (*end || n<0 || n>255) invalid(value);
                    o.strip=n;
                }
                value=NULL;
            } else if (value) invalid(arg);
            else if (c=='c') o.create=1;
            else if (c=='x') o.extract=1;
            else if (c=='t') list=1;
            else if (c=='h') o.dereference=1;
            else if (c=='v') o.verbose=1;
            else if (c=='z') o.gzip=1;
            else if (c=='a') o.automatic=1;
            else if (c=='O') o.to_stdout=1;
            else invalid(arg);
        }
    }
    if (o.create+o.extract+list!=1 || (o.create && !count) || (o.to_stdout && !o.extract))
        invalid("operation");
    argv[count]=NULL;
#ifdef DISABLE_TAR_CREATE
    if (o.create) { fputs("tar: create disabled at build time\n",stderr); return 2; }
#endif
#ifdef DISABLE_TAR_EXTRACT
    if (o.extract) { fputs("tar: extract disabled at build time\n",stderr); return 2; }
#endif
    return tar_run(&o,argv);
}
