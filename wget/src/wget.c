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

static int fetch(void) {
    for (int hop=0;hop<=10;hop++) {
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
        struct request_header headers[]={
            {"Host",tls.dns,rel_none},{"User-Agent","Wget/EFI64-DOS",rel_none},
            {"Accept","*/*",rel_none},{"Connection","close",rel_none}
        };
        struct request req={spider?"HEAD":"GET",arg,headers,4,4};
        char *request=serialize(&req);
        tls.request=(size_t)request;
        tls.length=strlen(request);
        if (tls.length>2047) return 2;
        tls.response=(size_t)reply;
        tls.capacity=sizeof reply;
        word count=gate(TLS,(word)&tls,0,0);
        if (count<=0 || count>sizeof reply) return 4;
        char *body=reply,*end=reply+count;
        while (end-body>=4 && strncmp(body,"\r\n\r\n",4)) body++;
        if (end-body<4 || body-reply>65536 || memchr(reply,0,body-reply)) return 7;
        body+=4;
        struct response *resp=resp_new(strdupdelim(reply,body));
        int status=resp_status(resp,NULL);
        const char *a,*b;
        if (status==301 || status==302 || status==303 || status==307 || status==308) {
            if (!resp_header_get(resp,"Location",&a,&b) || b-a>=sizeof url) return 7;
            char *next=uri_merge(url,strdupdelim(a,b));
            if (strlen(next)>=sizeof url) return 7;
            memcpy(url,next,strlen(next)+1);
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
        int exclusive=!destination;
        if (exclusive) {
            char *last=path_end(arg)==arg ? NULL:memrchr(arg,'/',path_end(arg)-arg);
            destination=last ? strdupdelim(last+1,path_end(arg)):NULL;
            if (!destination || !*destination) destination="index.html";
            if (*destination=='.' || strchr(destination,':') || strchr(destination,'\\')) return 3;
        }
        if (!exclusive && equal(destination,"-")) return output(1,body,n)?0:3;
        int fd=gate(OPEN,(word)destination,exclusive?0xa01:0x601,0666);
        if (fd<0) return 3;
        int ok=output(fd,body,n);
        return gate(CLOSE,fd,0,0)<0 || !ok ? 3:0;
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
    int rc=fetch();
    if (!rc) note(spider?"Resource available\n":"Download complete\n");
    return rc;
}
void _start(int argc,char **argv) {
    int rc=run(argc,argv);
    if (rc) note(rc==2?"wget: check arguments or URL (--help)\n":
                 rc==3?"wget: output failed\n":rc==4?"wget: network or TLS failure\n":
                 rc==8?"wget: server error\n":"wget: invalid response or redirect\n");
    finish(rc);
}
