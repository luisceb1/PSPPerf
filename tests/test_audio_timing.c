#include <assert.h>
#include "audio_timing.h"
static uint64_t tick;
static int calls, releases, polls, reserve_fail, submit_fail, release_fail, stuck;
static unsigned size;
static int reserve(unsigned frames) { size=frames; return reserve_fail ? -1 : 3; }
static int submit(int channel) {
    assert(channel==3); ++calls; tick+=calls==1?10:100;
    return calls==submit_fail ? -1 : (int)size;
}
static int remaining(int channel) { assert(channel==3); return stuck || polls++<2 ? 1 : 0; }
static int release(int channel) { assert(channel==3); ++releases; return release_fail?-1:0; }
static uint64_t now(void) { return tick; }
static void pause_poll(void) { tick+=1000; }
static void reset(void) { tick=0; calls=releases=polls=reserve_fail=submit_fail=release_fail=stuck=0; }
int main(void) {
    const AudioOps ops={reserve,submit,remaining,release,now,pause_poll};
    AudioTiming t;
    const unsigned sizes[]={256,1024,2048};
    for (unsigned i=0;i<3;++i) {
        reset();
        assert(audio_measure(&ops,sizes[i],&t)==0);
        assert(calls==17 && releases==1 && t.first_us==10 && t.steady_us==1600 && t.drain_us==2000);
    }
    reset(); assert(audio_measure(&ops,257,&t)==-1 && releases==0);
    reset(); reserve_fail=1; assert(audio_measure(&ops,256,&t)==-1 && calls==0 && releases==0);
    reset(); submit_fail=1; assert(audio_measure(&ops,256,&t)==-1 && calls==1 && releases==1);
    reset(); submit_fail=5; assert(audio_measure(&ops,256,&t)==-1 && calls==5 && releases==1);
    reset(); stuck=1; assert(audio_measure(&ops,256,&t)==-1 && releases==1 && t.drain_us==AUDIO_DRAIN_TIMEOUT_US);
    reset(); release_fail=1; assert(audio_measure(&ops,256,&t)==-2 && releases==1);
    return 0;
}
