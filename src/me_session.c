/* SPDX-License-Identifier: MIT */
#include "me_session.h"
static int valid_ops(const me_session_ops *ops) {
    return ops && ops->acquire && ops->idle && ops->read_entry &&
           ops->write_entry && ops->release;
}
static int read_matches(me_session *s,uint32_t value) {
    uint32_t observed=0;
    return s->ops->read_entry(s->ctx,&observed)==1 && observed==value;
}
void me_session_fail(me_session *s) {
    if(s && s->state!=ME_SESSION_CLOSED) s->state=ME_SESSION_BLOCKED;
}
int me_session_open(me_session *s,const me_session_ops *ops,void *ctx,
                    uint32_t expected_original,uint32_t installed) {
    if(!s || s->state!=ME_SESSION_CLOSED || !valid_ops(ops) ||
       !expected_original || !installed || expected_original==installed ||
       ((expected_original|installed)&3u)) return 0;
    s->ops=ops;s->ctx=ctx;
    /* Any failure after acquire attempt is uncertain ownership. */
    s->state=ME_SESSION_BLOCKED;
    if(ops->acquire(ctx)!=1 || ops->idle(ctx)!=1 ||
       !read_matches(s,expected_original)) return 0;
    s->original=expected_original;s->installed=installed;
    if(ops->write_entry(ctx,installed)!=1 || !read_matches(s,installed) ||
       ops->idle(ctx)!=1) return 0;
    s->state=ME_SESSION_INSTALLED;
    return 1;
}
int me_session_begin(me_session *s) {
    if(!s || s->state!=ME_SESSION_INSTALLED) return 0;
    if(s->ops->idle(s->ctx)!=1 || !read_matches(s,s->installed)) {
        me_session_fail(s);return 0;
    }
    s->state=ME_SESSION_IN_FLIGHT;
    return 1;
}
int me_session_complete(me_session *s,int valid_reply) {
    if(!s || s->state!=ME_SESSION_IN_FLIGHT) return 0;
    if(valid_reply!=1 || s->ops->idle(s->ctx)!=1 ||
       !read_matches(s,s->installed)) {
        me_session_fail(s);return 0;
    }
    s->state=ME_SESSION_INSTALLED;
    return 1;
}
int me_session_close(me_session *s) {
    if(!s || s->state!=ME_SESSION_INSTALLED) return 0;
    if(s->ops->idle(s->ctx)!=1 || !read_matches(s,s->installed)) {
        me_session_fail(s);return 0;
    }
    s->state=ME_SESSION_BLOCKED;
    if(s->ops->write_entry(s->ctx,s->original)!=1 ||
       !read_matches(s,s->original) || s->ops->idle(s->ctx)!=1 ||
       s->ops->release(s->ctx)!=1) return 0;
    s->state=ME_SESSION_CLOSED;s->ops=0;s->ctx=0;
    s->original=0;s->installed=0;
    return 1;
}
