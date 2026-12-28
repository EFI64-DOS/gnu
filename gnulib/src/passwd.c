// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static struct passwd *lookup(uid_t id,const char *name) {
    static struct passwd pw;
    static char line[512];
    FILE *f=fopen("/etc/passwd","r");
    if(f) {
        while(fgets(line,sizeof line,f)) {
            char *p=line,*field[7];
            line[strcspn(line,"\r\n")]=0;
            for(int i=0;i<7;i++)field[i]=strsep(&p,":");
            if(!field[6])continue;
            unsigned uid=strtoul(field[2],NULL,10);
            if(name?strcmp(name,field[0]):id!=uid)continue;
            pw=(struct passwd){field[0],"x",uid,atoi(field[3]),field[4],field[5],field[6]};
            fclose(f);
            return &pw;
        }
        fclose(f);
    }
    if (name?strcmp(name,"root"):id!=0) return NULL;
    pw=(struct passwd){"root","x",0,0,"root","/home/root","/bin/bash.exe"};
    return &pw;
}
struct passwd *getpwnam(const char *name) { return lookup(0,name); }
struct passwd *getpwuid(uid_t id) { return lookup(id,NULL); }
