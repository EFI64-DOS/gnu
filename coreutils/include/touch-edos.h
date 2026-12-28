// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
static bool touch(const char *path) {
    struct stat st;
    if(stat(path,&st)==0) {
        if(!efi64dos_syscall(SYS_TOUCH,(uintptr_t)path,0,0))return true;
        errno=efi64dos_syscall(SYS_ERROR,0,0,0);
    } else if(errno==ENOENT) {
        if(no_create)return true;
        int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
        if(fd>=0 && !close(fd))return true;
    }
    error(0,errno,"cannot touch '%s'",path);return false;
}
