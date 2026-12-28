// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "sed.h"
const char *program_name;
struct regex *compile_regex(struct buffer *b,int flags,int needed) {
    idx_t n=size_buffer(b);
    if (!n) {
        if(flags)bad_prog("cannot specify modifiers on empty regexp");
        return NULL;
    }
    struct regex *r=xzalloc(sizeof(*r)+n+1);
    memcpy(r->re,get_buffer(b),n);
    r->sz=normalize_text(r->re,n,TEXT_REGEX);
    r->re[r->sz]=0;
    r->flags=flags;
    int e=regcomp(&r->pattern,r->re,flags|extended_regexp_flags);
    if(e) {
        char reason[128];
        regerror(e,&r->pattern,reason,sizeof reason);
        bad_prog("%s",reason);
    }
    if(needed>1 && r->pattern.re_nsub<(size_t)(needed-1))
        bad_prog("invalid back reference");
    return r;
}
int match_regex(struct regex *r,char *buf,idx_t len,idx_t pos,struct re_registers *regs,int count) {
    static struct regex *last;
    if(r)last=r;
    if(!last)bad_prog("no previous regular expression");
    if(pos>len)return 0;
    regmatch_t match[10]={{pos,len}};
    count=MAX(1,MIN(count,10));
    int rc=regexec(&last->pattern,buf,count,match,REG_STARTEND|(pos?REG_NOTBOL:0));
    if(rc==REG_NOMATCH)return 0;
    if(rc)panic("regular expression matching failed");
    if(regs) {
        regs->num_regs=count;
        for(int i=0;i<count;i++) {
            regs->start[i]=match[i].rm_so;
            regs->end[i]=match[i].rm_eo;
        }
    }
    return 1;
}
void release_regex(struct regex *r) {
    if(r) {regfree(&r->pattern);free(r);}
}
