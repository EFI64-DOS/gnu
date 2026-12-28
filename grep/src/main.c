// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// scanner.inc is generated from GNU grep (GPL-3.0-or-later).
#include <getopt.h>
#include <regex.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>

typedef ptrdiff_t idx_t;
#define nullptr NULL
enum {LISTFILES_NONE,LISTFILES_MATCH};
static int list_files,stdout_errno,flags;
static bool any_match;
static bool out_invert,done_on_match,exit_on_match,number,count,fixed,whole,recursive;
static int show=-1;
static intmax_t outleft,limit=INTMAX_MAX;
static int lineno,failed;
static const char *file,*pattern;
static regex_t compiled_pattern;

static ptrdiff_t execute(regex_t re,const char *line,idx_t len,idx_t *size,void *unused) {
    *size=len;
    const char *value=line;
    size_t n=len-1;
    if(fixed) {
        size_t m=strlen(pattern);
        if((whole && m!=n) || m>n)return -1;
        for(size_t i=0;i<=n-m;i++)
            if(!(flags&REG_ICASE ? strncasecmp(value+i,pattern,m) : memcmp(value+i,pattern,m)))return 0;
        return -1;
    }
    regmatch_t match={0,n};
    int e=regexec(&re,value,1,&match,REG_STARTEND);
    if(e && e!=REG_NOMATCH) {fputs("grep: regex match failed\n",stderr);exit(2);}
    return e || (whole && (match.rm_so!=0 || match.rm_eo!=n)) ? -1 : 0;
}
static void prtext(char *start,char *end) {
    --outleft;
    if(count || exit_on_match)return;
    if(show)printf("%s:",file);
    if(number)printf("%d:",lineno);
    if(fwrite(start,1,end-start,stdout)!=(size_t)(end-start))exit(2);
}
#include "scanner.inc"

static void scan(const char *path,unsigned depth) {
    struct stat st;
    if(recursive && !lstat(path,&st) && S_ISDIR(st.st_mode)) {
        if(depth>=32) {failed=1; return;}
        DIR *dir=opendir(path);
        if(!dir) {perror(path);failed=1;return;}
        struct dirent *ent;
        while((ent=readdir(dir))) {
            if(!strcmp(ent->d_name,".") || !strcmp(ent->d_name,".."))continue;
            char next[512];
            if(snprintf(next,sizeof next,"%s/%s",path,ent->d_name)>=(int)sizeof next) {failed=1;continue;}
            scan(next,depth+1);
        }
        closedir(dir);
        return;
    }
    FILE *fp=!strcmp(path,"-")?stdin:fopen(path,"rb");
    if(!fp) {perror(path);failed=1;return;}
    file=fp==stdin?"(standard input)":path;
    char *line=NULL;
    size_t cap=0;
    ssize_t n;
    lineno=0;
    outleft=limit;
    intmax_t hits=0;
    while(outleft && (n=getline(&line,&cap,fp))>=0) {
        lineno++;
        if(n && line[n-1]!='\n')line[n++]='\n';
        hits+=grepbuf(line,line+n);
        if(hits && list_files)break;
    }
    free(line);
    if(ferror(fp)) {perror(file);failed=1;}
    if(fp!=stdin)fclose(fp);
    if(hits)any_match=true;
    if(list_files && hits)puts(file);
    else if(count) {if(show)printf("%s:",file);printf("%lld\n",(long long)hits);}
}
int main(int argc,char **argv) {
    int c;
    static const struct option opts[]={
        {"version",0,NULL,'V'},{"help",0,NULL,'?'},{"ignore-case",0,NULL,'i'},
        {"extended-regexp",0,NULL,'E'},{"fixed-strings",0,NULL,'F'},
        {"line-number",0,NULL,'n'},{"invert-match",0,NULL,'v'},
        {"recursive",0,NULL,'r'},{"max-count",1,NULL,'m'},{0}
    };
    while((c=getopt_long(argc,argv,"EFiGnvclqHhrRxVm:e:",opts,NULL))!=-1) {
        switch(c) {
        case 'E':flags|=REG_EXTENDED;break;
        case 'G':flags&=~REG_EXTENDED;break;
        case 'F':fixed=true;break;
        case 'i':flags|=REG_ICASE;break;
        case 'x':whole=true;break;
        case 'n':number=true;break;
        case 'v':out_invert=true;break;
        case 'c':count=true;break;
        case 'l':list_files=LISTFILES_MATCH;break;
        case 'q':exit_on_match=done_on_match=true;break;
        case 'h':show=0;break;
        case 'H':show=1;break;
        case 'r':case 'R':recursive=true;break;
        case 'm':{ char *end;limit=strtoll(optarg,&end,10);if(end==optarg || *end || limit<0)return 2;break; }
        case 'e':if(pattern)return 2;pattern=optarg;break;
        case 'V':puts("GNU grep e187ca5 (EFI64-DOS subset)");return 0;
        default:puts("grep [-EFiGnvclqHhrRx] [-m COUNT] PATTERN [FILE...]");return strcmp(argv[optind-1],"--help")?2:0;
        }
    }
    if(!pattern && optind<argc)pattern=argv[optind++];
    if(!pattern)return 2;
    if(!fixed && regcomp(&compiled_pattern,pattern,flags)) {fputs("grep: invalid pattern\n",stderr);return 2;}
    if(show<0)show=recursive || argc-optind>1;
    if(optind==argc)scan(recursive?".":"-",0);
    for(;optind<argc;optind++)scan(argv[optind],0);
    if(!fixed)regfree(&compiled_pattern);
    return failed || fflush(stdout) ? 2 : !any_match;
}
