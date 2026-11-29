#include "bench.h"
#include "fixed.h"
#include "pcm.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
static uint32_t ring[1048576/4];
static unsigned char src[1048576], dst[1048576];
int main(void) {
    assert(bench_integer(1,2000000)==3781158709u);
    assert(bench_integer(1,32*65536)==4264267730u);
    for(unsigned i=0;i<sizeof src;i++) src[i]=(unsigned char)i;
    assert(bench_copy(dst,src,sizeof src,32)==496);
    assert(memcmp(dst,src,sizeof src)==0);
    const uint32_t expected[]={45,96,34,1017,483,4636,5651,13401,7266,38861,45489};
    for(unsigned i=0;i<11;i++) {
        unsigned n=256u<<i;
        assert(bench_ring_init(ring,n,123)==0);
        uint32_t start=bench_chase(ring,0,n+1);
        assert(start==expected[i]);
        assert(bench_chase(ring,start,1048576)==start);
    }
    const int16_t fm[9]={4096,2048,0,0,-4096,0,0,0,4096};
    const int32_t ft[3]={3,-2,0};
    int16_t fv[768], fo[768];
    for(unsigned i=0;i<768;i++) fv[i]=(int16_t)((int)(i%127)-63);
    fixed_transform3(fo,fm,ft,fv,256);
    uint32_t sum=0;
    for(unsigned i=0;i<768;i++) sum+=(uint16_t)fo[i];
    assert(sum==25034762u);
    static int16_t samples[PCM_MAX_VOICES*256], left[PCM_MAX_VOICES], right[PCM_MAX_VOICES], mixed[512], reference[512];
    for(unsigned i=0;i<PCM_MAX_VOICES*256;i++) samples[i]=(int16_t)((int)(i%1021)-510);
    for(unsigned i=0;i<PCM_MAX_VOICES;i++) { left[i]=8192; right[i]=(i%2)?-4096:4096; }
    const unsigned voices[]={1,8,24};
    const uint32_t hashes[]={3049920005u,1459269962u,4201416277u};
    for(unsigned i=0;i<3;i++) {
        assert(pcm_mix(reference,samples,left,right,256,voices[i])==0);
        assert(pcm_mix_tiled(mixed,samples,left,right,256,voices[i])==0);
        assert(memcmp(reference,mixed,sizeof mixed)==0);
        sum=2166136261u;
        for(unsigned j=0;j<512;j++) sum=(sum^(uint16_t)mixed[j])*16777619u;
        assert(sum==hashes[i]);
    }
    return 0;
}
