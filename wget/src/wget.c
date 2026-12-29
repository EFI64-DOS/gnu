// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "port.h"
#include "http.h"
#include "url.h"

static char reply[8<<20], url[2048];
static int quiet, spider;
static char *destination;
static int equal(const char *a,const char *b) { return !strncmp(a,b,strlen(b)+1); }
static void note(const char *s) { if (!quiet) output(2,s,strlen(s)); }

static int quantity(const char *p,const char *end,unsigned base) {
    unsigned n=0;
    if (p==end || *p==';') return -1;
    for (;p<end;p++) {
        if (base==16 && *p==';') break;
        unsigned d=c_isdigit(*p) ? *p-'0' : letter(*p) ? lower(*p)-'a'+10 : 99;
        if (d>=base || n>(sizeof reply-d)/base) return -1;
        n=n*base+d;
    }
    return n;
}

static int unchunk(char *body,char *end) {
    char *p=body,*out=p;
    while (p<end) {
        char *line=memchr(p,'\n',end-p);
        if (!line || line==p || line[-1]!='\r') return -1;
        int n=quantity(p,line-1,16);
        p=line+1;
        if (!n) return end-p>=2 && end[-2]=='\r' && end[-1]=='\n' ? out-body:-1;
        if (n<0 || end-p<n+2 || p[n]!='\r' || p[n+1]!='\n') return -1;
        while (n--) *out++=*p++;
        p+=2;
    }
    return -1;
}

// SYS_ERROR returns the kernel errno directly. Read it before writing
// diagnostics, since even a successful write clears the saved error.
static const char *transport_error;
static const char *transport_message(word error) {
    switch (error) {
    case 2:   return "wget: missing /bin/OPENSSL.EXE\n";
    case 12:  return "wget: insufficient memory for HTTPS\n";
    case 13:  return "wget: TLS handshake or trust check failed; check UTC and the CA bundle\n";
    case 16:  return "wget: HTTPS service busy; retry after Setup or other downloads finish\n";
    case 19:  return "wget: no network adapter available; run net\n";
    case 22:  return "wget: invalid HTTPS request or network configuration\n";
    case 111: return "wget: TCP connection to port 443 failed\n";
    case 114:
    case 115: return "wget: network unavailable; check net and dhcp\n";
    case 116: return "wget: clock synchronization timed out; try ntp pool.ntp.org\n";
    case 118: return "wget: DNS lookup failed for the time server or HTTPS host\n";
    case 122: return "wget: HTTPS request or response exceeds the size limit\n";
    default:  return "wget: network or TLS failure; check dhcp, dns, ntp and dmesg\n";
    }
}

// Leave space for headers and HTTP chunk framing inside the TLS syscall limit.
enum { PART = 7<<20 };
struct download {
    int fd, exclusive;
    size_t offset, total;
    char tag[256], name[256];
};

static char *decimal(char *out,size_t value) {
    if (value>=10) out=decimal(out,value/10);
    *out++='0'+value%10;
    return out;
}

static int number(const char **cursor,const char *end,size_t *result) {
    const char *p=*cursor;
    size_t n=0;
    while (p<end && c_isdigit(*p)) {
        unsigned digit=*p++-'0';
        if (n>(~(size_t)0-digit)/10) return 0;
        n=n*10+digit;
    }
    if (p==*cursor) return 0;
    *cursor=p;
    *result=n;
    return 1;
}

// Never concatenate unrelated versions or accept a gap, overlap or short read.
static int check_part(struct download *d,struct response *resp,size_t length) {
    const char *a,*b;
    size_t first,last,total;
    if (!resp_header_get(resp,"Content-Range",&a,&b) || b-a<7 ||
        c_strncasecmp(a,"bytes ",6)) return 0;
    a+=6;
    if (!number(&a,b,&first) || a==b || *a++!='-' ||
        !number(&a,b,&last) || a==b || *a++!='/' ||
        !number(&a,b,&total) || a!=b || first!=d->offset || last<first ||
        last>=total || last-first+1!=length || length>PART ||
        (d->offset && total!=d->total)) return 0;
    // A complete response needs no validator for a follow-up request.
    if (!first && total==length) {
        d->total=total;
        return 1;
    }
    if (!resp_header_get(resp,"ETag",&a,&b) || b-a<2 || b-a>=sizeof d->tag ||
        *a!='"' || b[-1]!='"') return 0;
    // A strong entity tag is echoed into If-Range on subsequent requests.
    for (const char *p=a+1;p<b-1;p++)
        if ((unsigned char)*p<33 || *p=='"' || *p==127) return 0;
    if (d->offset && (strlen(d->tag)!=b-a || strncmp(d->tag,a,b-a))) return 0;
    memcpy(d->tag,a,b-a);
    d->tag[b-a]=0;
    d->total=total;
    return 1;
}

static int fetch(struct download *d) {
    int ranged=!spider;
    for (int hop=0;hop<=10;) {
        used=0;
        if (c_strncasecmp(url,"https://",8)) return 2;
        char *host=url+8,*path=host;
        while (*path && *path!='/' && *path!='?' && *path!='#') {
            if (!letter(*path) && !c_isdigit(*path) && *path!='.' && *path!='-') return 2;
            path++;
        }
        struct {
            char dns[254];
            unsigned short port;
            size_t request,length,response,capacity;
        } tls;
        if (path==host || path-host>=sizeof tls.dns) return 2;
        memset(&tls,0,sizeof tls);
        memcpy(tls.dns,host,path-host);
        tls.port=443;
        char *frag=strchr(path,'#');
        if (frag) *frag=0;
        for (char *s=path;*s;s++) if ((unsigned char)*s<=32 || *s==127) return 2;
        char *arg=xmalloc(strlen(path)+2);
        int slash=*path!='/';
        if (slash) *arg='/';
        memcpy(arg+slash,path,strlen(path));
        char range[48]="bytes=";
        if (ranged) {
            size_t span=d->offset && d->total-d->offset<PART ? d->total-d->offset : PART;
            char *p=decimal(range+6,d->offset);
            *p++='-';
            *decimal(p,d->offset+span-1)=0;
        }
        struct request_header headers[]={
            {"Host",tls.dns,rel_none},{"User-Agent","Wget/EFI64-DOS",rel_none},
            {"Accept","*/*",rel_none},{"Connection","close",rel_none},
            {"Range",range,rel_none},{"If-Range",d->tag,rel_none}
        };
        struct request req={spider?"HEAD":"GET",arg,headers,4+ranged+(d->offset!=0),6};
        char *request=serialize(&req);
        tls.request=(size_t)request;
        tls.length=strlen(request);
        if (tls.length>2047) {
            if (!d->offset && ranged) { ranged=0; continue; }
            return 2;
        }
        tls.response=(size_t)reply;
        tls.capacity=sizeof reply;
        word count=gate(TLS,(word)&tls,0,0);
        if (count<=0 || count>sizeof reply) {
            word error=count<0 ? gate(SYS_ERROR,0,0,0) : 0;
            transport_error=count<0 ? transport_message(error)
                                    : "wget: empty or invalid HTTPS response\n";
            return 4;
        }
        char *body=reply,*end=reply+count;
        while (end-body>=4 && strncmp(body,"\r\n\r\n",4)) body++;
        if (end-body<4 || body-reply>65536 || memchr(reply,0,body-reply)) return 7;
        body+=4;
        struct response *resp=resp_new(strdupdelim(reply,body));
        int status=resp_status(resp,NULL);
        const char *a,*b;
        if (status==301 || status==302 || status==303 || status==307 || status==308) {
            if (d->offset) return 7;
            hop++;
            ranged=!spider;
            if (!resp_header_get(resp,"Location",&a,&b) || b-a>=sizeof url) return 7;
            char *next=uri_merge(url,strdupdelim(a,b));
            if (strlen(next)>=sizeof url) return 7;
            memcpy(url,next,strlen(next)+1);
            continue;
        }
        // Empty resources can return 416. Some servers reject Range outright.
        if (ranged && !d->offset && (status==400 || status==416)) {
            ranged=0;
            continue;
        }
        if (status<200 || status>=300) return 8;
        if (spider) return 0;
        int n=end-body;
        int has_length=resp_header_get(resp,"Content-Length",&a,&b);
        if (has_length && quantity(a,b,10)!=n) return 7;
        if (resp_header_get(resp,"Transfer-Encoding",&a,&b)) {
            if (has_length || b-a!=7 || c_strncasecmp(a,"chunked",7)) return 7;
            n=unchunk(body,end);
            if (n<0) return 7;
        }
        if (status==206) {
            if (!ranged) return 7;
            if (!check_part(d,resp,n)) {
                // A small file without a strong validator may still fit in
                // one ordinary GET. Never restart after writing any bytes.
                if (d->offset) return 7;
                ranged=0;
                continue;
            }
        } else {
            // A full response to If-Range means the representation changed.
            if (d->offset) return 7;
            ranged=0;
        }
        if (!d->offset) {
            d->exclusive=!destination;
            if (!destination) {
                char *last=path_end(arg)==arg ? NULL:memrchr(arg,'/',path_end(arg)-arg);
                const char *name=last ? strdupdelim(last+1,path_end(arg)):NULL;
                if (!name || !*name) name="index.html";
                if (*name=='.' || strchr(name,':') || strchr(name,'\\') || strlen(name)>=sizeof d->name)
                    return 3;
                // The HTTP scratch arena is reset on each request.
                memcpy(d->name,name,strlen(name)+1);
                destination=d->name;
            }
            if (!d->exclusive && equal(destination,"-")) d->fd=1;
            else d->fd=gate(OPEN,(word)destination,d->exclusive?0xa01:0x601,0666);
            if (d->fd<0) return 3;
        }
        if (!output(d->fd,body,n)) return 3;
        d->offset+=n;
        if (!ranged || d->offset==d->total) return 0;
    }
    return 7;
}

static int run(int argc,char **argv) {
    for (int i=1;i<argc;i++) {
        char *s=argv[i];
        if (equal(s,"--version")) {
            note("GNU Wget (EFI64-DOS HTTPS subset) 8775506 GPLv3+\n");
            return 0;
        }
        if (equal(s,"--help")) {
            note("wget [-q] [-O FILE|-] [--spider] https://host/path\n");
            return 0;
        }
        if (equal(s,"--spider")) { spider=1; continue; }
        if (equal(s,"--quiet")) { quiet=1; continue; }
        if (*s=='-') {
            while (*++s) {
                if (*s=='q') quiet=1;
                else if (*s=='O') {
                    if (s[1]) destination=s+1;
                    else if (++i<argc) destination=argv[i];
                    else return 2;
                    break;
                } else return 2;
            }
        } else {
            if (*url || strlen(s)>=sizeof url) return 2;
            memcpy(url,s,strlen(s)+1);
        }
    }
    struct download d={.fd=-1};
    int rc=fetch(&d);
    if (d.fd>=0 && (d.exclusive || !equal(destination,"-"))) {
        if (gate(CLOSE,d.fd,0,0)<0 && !rc) rc=3;
        if (rc && d.exclusive) gate(UNLINK,(word)destination,0,0);
    }
    if (!rc) note(spider?"Resource available\n":"Download complete\n");
    return rc;
}
void _start(int argc,char **argv) {
    int rc=run(argc,argv);
    if (rc) note(rc==2?"wget: check arguments or URL (--help)\n":
                 rc==3?"wget: output failed\n":rc==4?transport_error:
                 rc==8?"wget: server error\n":"wget: invalid response, range, or redirect\n");
    finish(rc);
}
