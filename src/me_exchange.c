/* SPDX-License-Identifier: MIT */
#include "me_exchange.h"
#include <string.h>

int me_prepare(me_ticket *t, me_mailbox *slot, const uint32_t *seeds,
               uint32_t jobs, uint32_t iterations) {
    if(!t || t->state!=ME_IDLE || !slot || ((uintptr_t)slot&63u) ||
       (t->slot && t->slot!=slot) || !seeds || !jobs || jobs>ME_MAX_JOBS ||
       iterations>ME_MAX_ITERATIONS || t->sequence==UINT32_MAX) return 0;
    memset(slot,0,sizeof(*slot));
    memcpy(slot->seeds,seeds,jobs*sizeof(*seeds));
    t->slot=slot;
    t->jobs=jobs;
    ++t->sequence;
    slot->request.sequence=t->sequence;
    slot->request.jobs=jobs;
    slot->request.iterations=iterations;
    slot->request.magic=ME_REQUEST_MAGIC;
    t->state=ME_PREPARED;
    return 1;
}
int me_begin(me_ticket *t) {
    if(!t || t->state!=ME_PREPARED || !t->slot) return 0;
    t->state=ME_RUNNING;
    return 1;
}
void me_quarantine(me_ticket *t) {
    if(t && t->state==ME_RUNNING) t->state=ME_QUARANTINED;
}
enum me_poll me_collect(me_ticket *t, int independently_idle) {
    if(!t || t->state!=ME_RUNNING || !t->slot) return ME_POLL_ERROR;
    if(!independently_idle) return ME_POLL_PENDING;
    const me_reply *r=&t->slot->reply;
    if(r->sequence!=t->sequence || r->complement!=~t->sequence ||
       r->status!=ME_REPLY_OK || r->jobs!=t->jobs) {
        me_quarantine(t);
        return ME_POLL_ERROR;
    }
    t->state=ME_READY;
    return ME_POLL_READY;
}
int me_release(me_ticket *t) {
    if(!t || t->state!=ME_READY) return 0;
    t->state=ME_IDLE;
    return 1;
}
