// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
typedef struct {
    char path[256];
    unsigned mode;
    unsigned long long size;
} Member;

typedef struct {
    const char *file,*directory,*exclude;
    int create,extract,verbose,gzip,automatic,ustar,to_stdout,strip,dereference;
} TarOptions;

int tar_run(const TarOptions *options,char **paths);
int tar_compression(const char *path);
void tar_write(Member *m,unsigned mtime,int ustar);
void tar_end(void);
int tar_read(Member *m,const char first[6]);
void extended(int global,unsigned size);
