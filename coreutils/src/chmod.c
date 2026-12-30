// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <config.h>
#include <modechange.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

#include <dirent.h>
#include <stdlib.h>

static int apply(const char *path,struct mode_change *change,int recursive) {
    struct stat st;
    if ((recursive?lstat(path,&st):stat(path,&st))) {perror(path);return 1;}
    if (recursive && S_ISLNK(st.st_mode)) return 0;
    int dir=S_ISDIR(st.st_mode),status=0;
    if (recursive && dir) {
        DIR *d=opendir(path);
        if (!d) {perror(path);return 1;}
        struct dirent *entry;
        while ((entry=readdir(d))) {
            const char *name=entry->d_name;
            if (!strcmp(name,".") || !strcmp(name,"..")) continue;
            size_t size=strlen(path)+strlen(name)+2;
            char *child=malloc(size);
            if (!child) {perror("malloc");status=1;break;}
            snprintf(child,size,"%s/%s",path,name);
            status|=apply(child,change,1);
            free(child);
        }
        closedir(d);
    }
    if (chmod(path,mode_adjust(st.st_mode,dir,022,change,NULL)&0777)) {
        perror(path);
        status=1;
    }
    return status;
}

int main(int argc,char **argv) {
    int first=1;
    int recursive=argc>1 && (!strcmp(argv[1],"-R") || !strcmp(argv[1],"--recursive"));
    if(recursive) first++;
    if(argc>first && !strcmp(argv[first],"--"))first++;
    if(argc<first+2) {fputs("usage: chmod [-R] MODE FILE...\n",stderr);return 2;}
    struct mode_change *change=mode_compile(argv[first++]);
    if(!change) {fputs("chmod: invalid mode\n",stderr);return 2;}
    int status=0;
    for(;first<argc;first++) status|=apply(argv[first],change,recursive);
    free(change);
    return status;
}
