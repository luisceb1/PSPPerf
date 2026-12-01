/* SPDX-License-Identifier: MIT */
#include "me_session.h"
#include <assert.h>
#include <stdio.h>
#define ORIGINAL 0x1000u
#define INSTALLED 0x2000u
typedef struct {
    uint32_t entry;
    unsigned calls, fail_at, writes, releases;
    int bad_read, acquired;
} fake;
static int ok(fake *f){return ++f->calls!=f->fail_at;}
static int acquire(void *ctx){
    fake *f=ctx;
    if(!ok(f)||f->acquired)return 0;
    f->acquired=1;return 1;
}
static int idle(void *ctx){return ok(ctx);}
static int read_entry(void *ctx,uint32_t *v){
    fake *f=ctx;if(!ok(f))return 0;
    *v=f->entry^(f->bad_read?4u:0u);return 1;
}
static int write_entry(void *ctx,uint32_t v){
    fake *f=ctx;++f->writes;f->entry=v;
    /* A failed write may have actually modified the entry. */
    return ok(f);
}
static int release(void *ctx){
    fake *f=ctx;++f->releases;
    if(!ok(f))return 0;
    f->acquired=0;return 1;
}
static const me_session_ops ops={acquire,idle,read_entry,write_entry,release};
static int run(me_session *s,fake *f){
    return me_session_open(s,&ops,f,ORIGINAL,INSTALLED) &&
           me_session_begin(s) && me_session_complete(s,1) &&
           me_session_close(s);
}
int main(void){
    me_session s={0};fake f={.entry=ORIGINAL};
    assert(run(&s,&f));assert(s.state==ME_SESSION_CLOSED);
    assert(f.entry==ORIGINAL&&f.writes==2&&f.releases==1&&!f.acquired);
    const unsigned steps=f.calls;
    for(unsigned n=1;n<=steps;++n){
        me_session a={0};fake b={.entry=ORIGINAL,.fail_at=n};
        assert(!run(&a,&b));assert(a.state==ME_SESSION_BLOCKED);
        unsigned calls=b.calls;
        assert(!me_session_close(&a)&&!me_session_begin(&a));
        assert(!me_session_complete(&a,1));
        assert(!me_session_open(&a,&ops,&b,ORIGINAL,INSTALLED));
        assert(calls==b.calls);
    }
    me_session bad={0};fake g={.entry=ORIGINAL+4};
    assert(!me_session_open(&bad,&ops,&g,ORIGINAL,INSTALLED));
    assert(!g.writes&&!g.releases&&bad.state==ME_SESSION_BLOCKED);
    me_session active={0};fake j={.entry=ORIGINAL};
    assert(me_session_open(&active,&ops,&j,ORIGINAL,INSTALLED));
    assert(me_session_begin(&active));
    unsigned calls=j.calls;
    assert(!me_session_close(&active)&&j.calls==calls);
    assert(!me_session_complete(&active,0));
    assert(active.state==ME_SESSION_BLOCKED&&!me_session_close(&active));
    me_session changed={0};fake k={.entry=ORIGINAL};
    assert(me_session_open(&changed,&ops,&k,ORIGINAL,INSTALLED));
    k.entry=ORIGINAL+8;
    assert(!me_session_close(&changed)&&changed.state==ME_SESSION_BLOCKED);
    assert(k.writes==1&&!k.releases);
    printf("PASS ME session: %u injected backend failures, original mismatch, missing reply and changed entry\n",steps);
    return 0;
}
