// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// scanner.inc is generated from GNU grep (GPL-3.0-or-later).
#include <getopt.h>
#include "../../gnulib/include/edos-color.h"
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

static bool color;
static bool find_match(const char *line,size_t n,size_t from,regmatch_t *match) {
    if(fixed) {
        size_t m=strlen(pattern);
        if((whole && m!=n) || m>n)return false;
        for(size_t i=from;i<=n-m;i++) {
            if(flags&REG_ICASE ? strncasecmp(line+i,pattern,m) : memcmp(line+i,pattern,m))continue;
            *match=(regmatch_t){i,i+m};
            return true;
        }
        return false;
    }
    *match=(regmatch_t){from,n};
    int e=regexec(&compiled_pattern,line,1,match,REG_STARTEND);
    if(e && e!=REG_NOMATCH) {fputs("grep: regex match failed\n",stderr);exit(2);}
    return !e && (!whole || (match->rm_so==0 && match->rm_eo==n));
}
static ptrdiff_t execute(regex_t re,const char *line,idx_t len,idx_t *size,void *unused) {
    *size=len;
    regmatch_t match;
    return find_match(line,len-1,0,&match) ? 0 : -1;
}
static void output(const char *text,size_t len) {
    if(fwrite(text,1,len,stdout)!=len)exit(2);
}
static void prtext(char *start,char *end) {
    --outleft;
    if(count || exit_on_match)return;
    if(show)printf("%s:",file);
    if(number)printf("%d:",lineno);
    size_t n=end-start-1,printed=0;
    if(color && !out_invert) {
        regmatch_t m;
        for(size_t pos=0;pos<n;) {
            if(!find_match(start,n,pos,&m))break;
            if(m.rm_so==m.rm_eo) {pos=m.rm_eo+1;continue;}
            output(start+printed,m.rm_so-printed);
            fputs("\033[1;31m",stdout);
            output(start+m.rm_so,m.rm_eo-m.rm_so);
            fputs("\033[0m",stdout);
            pos=printed=m.rm_eo;
        }
    }
    output(start+printed,n+1-printed);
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
    color=edos_auto_color();
    static const struct option opts[]={
        {"color",optional_argument,NULL,256},{"colour",optional_argument,NULL,256},
        {"version",0,NULL,'V'},{"help",0,NULL,'?'},{"ignore-case",0,NULL,'i'},
        {"extended-regexp",0,NULL,'E'},{"fixed-strings",0,NULL,'F'},
        {"line-number",0,NULL,'n'},{"invert-match",0,NULL,'v'},
        {"recursive",0,NULL,'r'},{"max-count",1,NULL,'m'},{0}
    };
    while((c=getopt_long(argc,argv,"EFiGnvclqHhrRxVm:e:",opts,NULL))!=-1) {
        switch(c) {
        case 256:
            if(!optarg || !strcmp(optarg,"always"))color=true;
            else if(!strcmp(optarg,"never"))color=false;
            else if(!strcmp(optarg,"auto"))color=edos_auto_color();
            else {fputs("grep: expected --color=auto, always or never\n",stderr);return 2;}
            break;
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
        default:puts("grep [--color=auto|always|never] [-EFiGnvclqHhrRx] [-m COUNT] PATTERN [FILE...]");return strcmp(argv[optind-1],"--help")?2:0;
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
