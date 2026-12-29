// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// GNU tar reads and writes one block at a time through the paxutils stream.
#include "archive.h"
#include "port.h"
#include "tar.h"
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>

enum { NAME_FIELD_SIZE=100, PREFIX_FIELD_SIZE=155, LG_BLOCKSIZE=9, SOLARIS_XHDTYPE='X' };
enum read_header { HEADER_SUCCESS, HEADER_ZERO_BLOCK, HEADER_FAILURE,
                   HEADER_END_OF_FILE, HEADER_SUCCESS_EXTENDED };
enum read_header_mode { read_header_auto, read_header_x_raw, read_header_x_global };
struct xheader { unsigned size; };
struct tar_stat_info {
    struct stat stat;
    char *orig_file_name,*file_name,*link_name;
    bool skipped,had_trailing_slash;
    struct xheader xhdr;
};
static union block block,*recent_long_name,*recent_long_link,*recent_global_header;
static idx_t recent_long_name_blocks,recent_long_link_blocks;
static enum archive_format archive_format;
static bool writing;
static const char *probe;

static union block *find_next_block(void) {
    if (!writing) {
        unsigned prefix=probe ? 6 : 0;
        if (probe) memcpy(block.buffer,probe,6);
        probe=NULL;
        transfer(block.buffer+prefix,BLOCKSIZE-prefix);
    }
    return &block;
}

static void set_next_block_after(void *pos) {
    if (writing) transfer(block.buffer,BLOCKSIZE);
}

static void *xmalloc(size_t n) {
    if (n>2*BLOCKSIZE+1) fail("GNU long name exceeds EDOS path limit");
    void *ptr=malloc(n);
    if (!ptr) fail("out of memory");
    return ptr;
}

static void assign_string(char **out,const char *name) {
    if (strlen(name)>=256) fail("member name too long");
    *out=strdup(name);
    if (!*out) fail("out of memory");
}

static bool strip_trailing_slashes(char *name) {
    size_t len=strlen(name),original=len;
    while (len>1 && name[len-1]=='/') name[--len]=0;
    return len!=original;
}

// GNU base-256 or ASCII octal. Negative sizes and overflow are invalid.
static int64_t field(const char *p,int n) {
    uint64_t v=0;
    if ((unsigned char)*p==0x80) {
        while (--n) {
            if (v>INT64_MAX/256) fail("oversized tar number");
            v=v*256+(unsigned char)*++p;
        }
        return v;
    }
    while (n && *p==' ') { n--; p++; }
    while (n && *p>='0' && *p<='7') {
        if (v>INT64_MAX/8) fail("oversized tar number");
        v=v*8+(*p++-'0');
        n--;
    }
    while (n--) {
        if (*p && *p!=' ') fail("invalid tar numeric field");
        p++;
    }
    return v;
}

static void xheader_read(struct xheader *x,union block *b,off_t n) {
    if (n<=0 || n>8192) fail("invalid extended header length");
    x->size=n;
    if (b->header.typeflag!=XGLTYPE) extended(0,x->size);
}

static void xheader_decode_global(struct xheader *x) { extended(1,x->size); }
static void xheader_destroy(struct xheader *x) { x->size=0; }

#define charptr(p) ((char *)(p))
#define available_space_after(p) BLOCKSIZE
#define ckd_add(p,a,b) __builtin_add_overflow(a,b,p)
#define xalloc_die() fail("archive size overflow")
#define paxerror(code,msg,...) fail(msg)
#define ISSLASH(c) ((c)=='/')
#define memeq(a,b,n) (!memcmp(a,b,n))
#define from_header(p,n,...) field(p,n)
#define OFF_FROM_HEADER(p) field(p,sizeof(p))
#define OFF_TO_CHARS(v,p) to_octal(v,p,sizeof(p)-1)
#define TIME_TO_CHARS OFF_TO_CHARS
#define MODE_TO_CHARS(v,p) OFF_TO_CHARS((v)&0777,p)
#define UID_TO_CHARS OFF_TO_CHARS
#define GID_TO_CHARS OFF_TO_CHARS
#define finish_header(st,h,off) simple_finish_header(h)
#define max_octal_val(n) ((1ULL<<(3*((n)-1)))-1)
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#define countof(a) (sizeof(a)/sizeof((a)[0]))
#define streq(a,b) (!strcmp(a,b))
#define GZIP_PROGRAM "gzip"
#define COMPRESS_PROGRAM "compress"
#define BZIP2_PROGRAM "bzip2"
#define LZIP_PROGRAM "lzip"
#define LZMA_PROGRAM "lzma"
#define LZOP_PROGRAM "lzop"
#define XZ_PROGRAM "xz"
#define ZSTD_PROGRAM "zstd"
#include "gnu-tar.inc"

int tar_compression(const char *path) {
    const struct compression_suffix *s=find_compression_suffix(path,NULL);
    if (!s || !*s->program) return 0;
    if (strcmp(s->program,GZIP_PROGRAM)) fail("unsupported compression format");
    return 1;
}

void tar_write(Member *m,unsigned mtime,int ustar) {
    writing=true;
    archive_format=ustar ? USTAR_FORMAT : GNU_FORMAT;
    if (m->size>max_octal_val(12)) fail("file too large for tar");
    struct tar_stat_info st={.file_name=m->path};
    union block *b;
    if (strlen(m->path)<=NAME_FIELD_SIZE) b=write_short_name(&st);
    else if (ustar) b=write_ustar_long_name(m->path);
    else {
        write_gnu_long_link(&st,m->path,GNUTYPE_LONGNAME);
        b=write_short_name(&st);
    }
    struct posix_header *h=&b->header;
    MODE_TO_CHARS(m->mode,h->mode);
    UID_TO_CHARS(0,h->uid);
    GID_TO_CHARS(0,h->gid);
    OFF_TO_CHARS(m->size,h->size);
    TIME_TO_CHARS(mtime,h->mtime);
    h->typeflag=S_ISDIR(m->mode) ? DIRTYPE : REGTYPE;
    if (ustar) {
        memcpy(h->magic,TMAGIC,6);
        memcpy(h->version,TVERSION,2);
    } else memcpy(b->buffer+offsetof(struct posix_header,magic),OLDGNU_MAGIC,8);
    simple_finish_header(b);
}

void tar_end(void) {
    writing=true;
    write_eot();
}

int tar_read(Member *m,const char first[6]) {
    struct tar_stat_info info={0};
    union block *b;
    probe=first;
    enum read_header status=read_header(&b,&info,read_header_auto);
    if (status==HEADER_ZERO_BLOCK) {
        if (tar_checksum(find_next_block(),false)!=HEADER_ZERO_BLOCK)
            fail("invalid tar end marker");
        return 0;
    }
    if (status!=HEADER_SUCCESS) fail("tar checksum mismatch");
    strcpy(m->path,info.orig_file_name);
    char type=b->header.typeflag;
    m->mode=(field(b->header.mode,8)&0777) |
        (type==DIRTYPE || (type==AREGTYPE && info.had_trailing_slash) ? S_IFDIR :
         type==REGTYPE || type==AREGTYPE || type==CONTTYPE ? S_IFREG : 0);
    m->size=info.stat.st_size;
    free(info.orig_file_name);
    free(info.file_name);
    free(info.link_name);
    return 1;
}
