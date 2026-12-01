/* SPDX-License-Identifier: MIT */
#ifndef PSPPERF_ME_EXCHANGE_H
#define PSPPERF_ME_EXCHANGE_H
#include <stdint.h>
#include <stddef.h>

#define ME_CACHE_LINE 64u
#define ME_MAX_JOBS 256u
#define ME_MAX_ITERATIONS 16384u
#define ME_REQUEST_MAGIC UINT32_C(0x5053504d)
#define ME_REPLY_OK UINT32_C(0x4d454f4b)
#define ME_REPLY_INVALID UINT32_C(0x4d454e4f)

/* Distinct complete cache lines for request, input, reply and output.
 * SC owns the slot before submit, ME owns it until independently
 * confirmed idle; a completion token alone is not an idle guarantee. */
typedef struct {
    uint32_t sequence, jobs, iterations, magic;
    uint32_t reserved[12];
} me_request;
typedef struct {
    uint32_t sequence, complement, status, jobs;
    uint32_t reserved[12];
} me_reply;
typedef struct __attribute__((aligned(64))) {
    me_request request;
    uint32_t seeds[ME_MAX_JOBS];
    me_reply reply;
    uint32_t output[ME_MAX_JOBS];
} me_mailbox;
typedef char me_request_line[(sizeof(me_request)==64)?1:-1];
typedef char me_reply_line[(sizeof(me_reply)==64)?1:-1];
typedef char me_input_offset[(offsetof(me_mailbox,seeds)==64)?1:-1];
typedef char me_reply_offset[(offsetof(me_mailbox,reply)==1088)?1:-1];
typedef char me_output_offset[(offsetof(me_mailbox,output)==1152)?1:-1];
typedef char me_mailbox_size[(sizeof(me_mailbox)==2176)?1:-1];

enum me_state { ME_IDLE, ME_PREPARED, ME_RUNNING, ME_READY, ME_QUARANTINED };
enum me_poll { ME_POLL_ERROR=-1, ME_POLL_PENDING=0, ME_POLL_READY=1 };
/* Private SC state: never shared with the worker or reinitialized while
 * the backend owns a job. Bind the ticket to exactly one mailbox. */
typedef struct {
    enum me_state state;
    uint32_t sequence, jobs;
    me_mailbox *slot;
} me_ticket;

int me_prepare(me_ticket *t, me_mailbox *slot, const uint32_t *seeds,
               uint32_t jobs, uint32_t iterations);
int me_begin(me_ticket *t);
void me_quarantine(me_ticket *t);
enum me_poll me_collect(me_ticket *t, int independently_idle);
int me_release(me_ticket *t);

/* Freestanding worker code: no SDK, global storage, libc or callbacks.
 * Native adapter invalidates request/input before compute, writes back
 * output BEFORE publishing the reply, then calls backend finish. */
static inline uint32_t me_worker_compute(me_mailbox *slot) {
    const me_request *r=&slot->request;
    if(r->magic!=ME_REQUEST_MAGIC || !r->sequence || !r->jobs ||
       r->jobs>ME_MAX_JOBS || r->iterations>ME_MAX_ITERATIONS)
        return ME_REPLY_INVALID;
    for(uint32_t j=0;j<r->jobs;++j) {
        uint32_t x=slot->seeds[j];
        for(uint32_t i=0;i<r->iterations;++i) {
            x^=x<<13; x^=x>>17; x^=x<<5;
        }
        slot->output[j]=x;
    }
    return ME_REPLY_OK;
}
static inline void me_worker_reply(me_mailbox *slot, uint32_t status) {
    const uint32_t seq=slot->request.sequence;
    slot->reply.sequence=seq;
    slot->reply.complement=~seq;
    slot->reply.jobs=status==ME_REPLY_OK?slot->request.jobs:0;
    slot->reply.status=status;
}
#endif
