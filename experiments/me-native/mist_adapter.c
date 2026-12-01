/* SPDX-License-Identifier: MIT */
/* Compile-only adapter against pinned mcidclan MIST and custom-core APIs.
 * These external MIT projects retain their copyright and license.
 * NOT linked to any EBOOT. No initialization, injection or teardown
 * here: those require a verified firmware-specific lifecycle.
 */
#include <stdbool.h>
#include <pspkernel.h>
#include <me-mist/me-mist.h>
#include "me_exchange.h"

static inline void exchange_barrier(void) {
    __asm__ volatile("sync" ::: "memory");
}

/* Entry point for a future audited MIST registration. ME cache functions
 * use the externally selected system table. Backend must publish mapping
 * and instruction/data caches before invoking this callback. */
int pspperf_mist_worker(int index, void *param) {
    (void)index;
    me_mailbox *slot=(me_mailbox *)param;
    if(slot && !((uintptr_t)slot&63u)) {
        meCoreDcacheInvalidateRange(slot,sizeof(*slot));
        exchange_barrier();
        uint32_t status=me_worker_compute(slot);
        if(status==ME_REPLY_OK)
            meCoreDcacheWritebackRange(slot->output,sizeof(slot->output));
        exchange_barrier();
        me_worker_reply(slot,status);
        meCoreDcacheWritebackRange(&slot->reply,sizeof(slot->reply));
        exchange_barrier();
    }
    return meMistFinish();
}

/* Requires a separately audited, exclusively owned and already installed
 * native callback. No default syscall index, no automatic registration.
 * A negative trigger result is uncertain ownership, not a cancellation.
 * The current upstream lacks the idle/restore proof; no caller exists. */
int pspperf_mist_submit(me_ticket *t,int installed_index) {
    if(installed_index<0 || !me_begin(t)) return 0;
    sceKernelDcacheWritebackInvalidateRange(t->slot,sizeof(*t->slot));
    exchange_barrier();
    MistTrigger trigger={installed_index,t->slot};
    if(meMistTrigger(&trigger)<0) {
        me_quarantine(t);
        return 0;
    }
    return 1;
}

/* idle_verified MUST originate from a future independent backend proof,
 * not meMistWait() returning or the reply token alone. */
enum me_poll pspperf_mist_collect(me_ticket *t,int idle_verified) {
    if(t && t->state==ME_RUNNING && idle_verified) {
        sceKernelDcacheInvalidateRange(&t->slot->reply,sizeof(t->slot->reply));
        sceKernelDcacheInvalidateRange(t->slot->output,sizeof(t->slot->output));
        exchange_barrier();
    }
    return me_collect(t,idle_verified);
}
