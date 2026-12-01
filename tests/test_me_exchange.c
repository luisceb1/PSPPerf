/* SPDX-License-Identifier: MIT */
#include "me_exchange.h"
#include "me_workload.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static me_mailbox slot,other;
static uint32_t seeds[ME_MAX_JOBS],expected[ME_MAX_JOBS];
static void complete(me_ticket *t) {
    uint32_t status=me_worker_compute(t->slot);
    me_worker_reply(t->slot,status);
}
int main(void) {
    static const unsigned counts[]={1,16,256};
    static const unsigned iterations[]={0,64,1024,16384};
    for(unsigned i=0;i<ME_MAX_JOBS;++i)
        seeds[i]=i*UINT32_C(0x9e3779b9);
    me_ticket t={0};
    unsigned cases=0;
    for(unsigned repeat=0;repeat<3;++repeat)
      for(unsigned j=0;j<3;++j)
        for(unsigned k=0;k<4;++k) {
            unsigned n=counts[j],it=iterations[k];
            assert(me_prepare(&t,&slot,seeds,n,it));
            assert(!me_prepare(&t,&slot,seeds,n,it));
            assert(!me_release(&t));
            assert(me_begin(&t));
            assert(!me_begin(&t));
            assert(me_collect(&t,0)==ME_POLL_PENDING);
            complete(&t);
            assert(me_collect(&t,0)==ME_POLL_PENDING);
            assert(!me_release(&t));
            assert(me_collect(&t,1)==ME_POLL_READY);
            me_workload(expected,seeds,n,it);
            assert(!memcmp(expected,slot.output,n*sizeof(uint32_t)));
            assert(!memcmp(seeds,slot.seeds,n*sizeof(uint32_t)));
            for(unsigned x=n;x<ME_MAX_JOBS;++x)assert(!slot.output[x]);
            assert(me_release(&t));
            assert(!me_prepare(&t,&other,seeds,n,it));
            ++cases;
        }
    /* Stale/missing/malformed replies, false completion and timeout.
     * Each new ticket below models a separately initialized test session,
     * not recovery from quarantine on live hardware. */
    for(unsigned fault=0;fault<7;++fault) {
        me_ticket bad={0};
        assert(me_prepare(&bad,&slot,seeds,16,64));
        assert(me_begin(&bad));
        if(fault!=0)complete(&bad);
        if(fault==1)--slot.reply.sequence;
        if(fault==2)slot.reply.complement^=1u;
        if(fault==3)slot.reply.status=ME_REPLY_INVALID;
        if(fault==4)++slot.reply.jobs;
        if(fault==5||fault==6) {
            me_quarantine(&bad);
            if(fault==6)complete(&bad); /* late completion */
        }
        assert(me_collect(&bad,1)==ME_POLL_ERROR);
        assert(bad.state==ME_QUARANTINED);
        assert(!me_release(&bad)&&!me_begin(&bad));
        assert(!me_prepare(&bad,&slot,seeds,1,1));
    }
    me_ticket invalid={0};
    assert(!me_prepare(&invalid,&slot,seeds,0,1));
    assert(!me_prepare(&invalid,&slot,seeds,257,1));
    assert(!me_prepare(&invalid,&slot,seeds,1,16385));
    assert(!me_prepare(&invalid,&slot,NULL,1,1));
    assert(!me_prepare(&invalid,(me_mailbox *)((uintptr_t)&slot+1u),seeds,1,1));
    invalid.sequence=UINT32_MAX;
    assert(!me_prepare(&invalid,&slot,seeds,1,1));
    me_ticket corrupt={0};
    assert(me_prepare(&corrupt,&slot,seeds,16,64)&&me_begin(&corrupt));
    slot.request.jobs=257;
    complete(&corrupt);
    assert(slot.reply.status==ME_REPLY_INVALID);
    for(unsigned i=0;i<ME_MAX_JOBS;++i)assert(!slot.output[i]);
    assert(me_collect(&corrupt,1)==ME_POLL_ERROR);
    assert(cases==36);
    printf("PASS ME exchange: %u jobs with reference parity; stale replies, ownership, timeout and bounds\n",cases);
    return 0;
}
