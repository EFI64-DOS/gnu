// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <config.h>
#include <modechange.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

int main(int argc,char **argv) {
    int first=1;
    if(argc>1 && !strcmp(argv[1],"--"))first++;
    if(argc<first+2) {fputs("usage: chmod MODE FILE...\n",stderr);return 2;}
    struct mode_change *change=mode_compile(argv[first++]);
    if(!change) {fputs("chmod: invalid mode\n",stderr);return 2;}
    int status=0;
    for(;first<argc;first++) {
        struct stat st;
        if(stat(argv[first],&st) ||
           chmod(argv[first],mode_adjust(st.st_mode,S_ISDIR(st.st_mode),022,change,NULL)&0777)) {
            perror(argv[first]);
            status=1;
        }
    }
    free(change);
    return status;
}
