// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "port.h"
#include "paxbuf.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <zlib.h>

static paxbuf_t buffer;
static int fd,writing,compressed,ended;
static unsigned char block[8192];
static z_stream z;

static size_t input(void *data,size_t n) {
    ssize_t r;
    do r=read(fd,data,n); while (r<0 && errno==EINTR);
    if (r<0) fail("archive read failed");
    return r;
}

static void output(const unsigned char *p,size_t n) {
    while (n) {
        ssize_t r=write(fd,p,n);
        if (r<0 && errno==EINTR) continue;
        if (r<=0) fail("archive write failed");
        n-=r;
        p+=r;
    }
}

static pax_io_status_t reader(void *ctx,void *data,idx_t size,idx_t *done) {
    if (!compressed) {
        // The format probe may already have consumed two bytes from a pipe.
        if (z.avail_in) {
            *done=z.avail_in<size ? z.avail_in : size;
            memcpy(data,z.next_in,*done);
            z.next_in+=*done;
            z.avail_in-=*done;
        } else *done=input(data,size);
        return *done ? pax_io_success : pax_io_eof;
    }
    z.next_out=data;
    z.avail_out=size;
    while (!ended && z.avail_out) {
        if (!z.avail_in) {
            z.next_in=block;
            z.avail_in=input(block,sizeof block);
            if (!z.avail_in) fail("truncated gzip input");
        }
        int rc=inflate(&z,Z_NO_FLUSH);
        if (rc==Z_STREAM_END) ended=1;
        else if (rc!=Z_OK) fail("invalid gzip input");
    }
    *done=size-z.avail_out;
    return *done ? pax_io_success : pax_io_eof;
}

static void encode(void *data,unsigned size,int flush) {
    z.next_in=data;
    z.avail_in=size;
    do {
        z.next_out=block;
        z.avail_out=sizeof block;
        int rc=deflate(&z,flush);
        output(block,sizeof block-z.avail_out);
        if (rc==Z_STREAM_END) break;
        if (rc!=Z_OK) fail("gzip compression failed");
    } while (z.avail_in || flush==Z_FINISH);
}

static pax_io_status_t writer(void *ctx,void *data,idx_t size,idx_t *done) {
    if (compressed) encode(data,size,Z_NO_FLUSH);
    else output(data,size);
    *done=size;
    return pax_io_success;
}

static int finish(void *ctx,int mode) {
    if (compressed && writing) {
        encode(NULL,0,Z_FINISH);
        deflateEnd(&z);
    } else if (compressed) {
        unsigned char discard[4096];
        idx_t n;
        while (!ended) reader(NULL,discard,sizeof discard,&n);
        inflateEnd(&z);
    }
    return close(fd);
}

void stream_open(const char *path,int create,int gzip) {
    writing=create;
    compressed=gzip;
    fd=!strcmp(path,"-") ? (writing ? 1 : 0) :
        open(path,writing ? O_WRONLY|O_CREAT|O_TRUNC : O_RDONLY,0666);
    if (fd<0) { perror(path); exit(1); }
    if (!writing) {
        unsigned n=0;
        while (n<2) {
            size_t r=input(block+n,2-n);
            if (!r) fail("empty or truncated archive");
            n+=r;
        }
        compressed=gzip || (block[0]==31 && block[1]==139);
        if (compressed && inflateInit2(&z,31)!=Z_OK) fail("cannot initialize gzip");
        z.next_in=block;
        z.avail_in=n;
    } else if (compressed && deflateInit2(&z,6,Z_DEFLATED,31,8,Z_DEFAULT_STRATEGY)!=Z_OK)
        fail("cannot initialize gzip");
    if (paxbuf_create(&buffer,writing ? PAXBUF_WRITE : PAXBUF_READ,NULL,8192))
        fail("cannot allocate archive buffer");
    paxbuf_set_io(buffer,reader,writer,NULL);
    paxbuf_set_term(buffer,NULL,finish,NULL);
    paxbuf_set_wrapper(buffer,NULL);
}

void transfer(void *data,size_t size) {
    idx_t n;
    int status=writing ? paxbuf_write(buffer,data,size,&n) : paxbuf_read(buffer,data,size,&n);
    if (status==pax_io_failure || n!=(idx_t)size)
        fail(writing ? "archive write failed" : "truncated archive");
}

void stream_close(void) {
    if (paxbuf_close(buffer)) fail("cannot close archive");
    paxbuf_destroy(&buffer);
}

// The shared zlib object build omits the platform allocation hooks.
void *zcalloc(void *opaque,unsigned count,unsigned size) {
    return malloc((size_t)count*size);
}
void zcfree(void *opaque,void *p) { free(p); }
