#include "pspperf_accel.h"
#include "fixture.h"
#include <assert.h>
#include <string.h>
static uint16_t s16[PIXEL_MAX],a16[PIXEL_MAX],b16[PIXEL_MAX];
static uint32_t s32[PIXEL_MAX],a32[PIXEL_MAX],b32[PIXEL_MAX];
int main(void) {
    pixel_input(s16,s32,PIXEL_MAX);
    for(unsigned i=0;i<3;++i) {
        unsigned n=pixel_sizes[i];
        assert(PIXEL_WORK%n==0);
        assert(pspperf_rgb555_to_rgba8888_ref(a32,s16,n,PSPPERF_ALPHA_OPAQUE)==0);
        assert(pspperf_rgb555_to_rgba8888_packed(b32,s16,n,PSPPERF_ALPHA_OPAQUE)==0);
        assert(memcmp(a32,b32,n*sizeof *a32)==0);
        assert(pixel_hash32(b32,n)==pixel_forward_hash[i]);
        assert(pspperf_rgba8888_to_rgb555_ref(a16,s32,n,0)==0);
        assert(pspperf_rgba8888_to_rgb555_packed(b16,s32,n,0)==0);
        assert(memcmp(a16,b16,n*sizeof *a16)==0);
        assert(pixel_hash16(b16,n)==pixel_reverse_hash[i]);
    }
    return 0;
}
