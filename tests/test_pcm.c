#include "pcm.h"
#include <assert.h>
#include <limits.h>
#include <string.h>
int main(void) {
    int16_t s[]={1000,-1001,32767,-32768, 1000,-1001,32767,-32768};
    int16_t l[]={16384,16384}, r[]={0,-16384}, o[9]={0,0,0,0,0,0,0,0,123};
    assert(pcm_mix(o,s,l,r,4,2)==0);
    assert(o[0]==1000 && o[1]==-500);
    assert(o[2]==-1001 && o[3]==500);
    assert(o[4]==32767 && o[5]==-16384);
    assert(o[6]==-32768 && o[7]==16384 && o[8]==123);
    int16_t full[24], gain[24];
    for(unsigned i=0;i<24;i++) {full[i]=32767;gain[i]=32767;}
    assert(pcm_mix(o,full,gain,gain,1,24)==0 && o[0]==32767 && o[1]==32767);
    for(unsigned i=0;i<24;i++) full[i]=-32768;
    assert(pcm_mix(o,full,gain,gain,1,24)==0 && o[0]==-32768 && o[1]==-32768);
    assert(pcm_mix(o,0,0,0,4,0)==0);
    for(unsigned i=0;i<8;i++) assert(o[i]==0);
    assert(pcm_mix(o,s,l,r,4,25)==-1);
    assert(pcm_mix(0,s,l,r,4,2)==-1);
    assert(pcm_mix(0,0,0,0,0,0)==0);
    static int16_t inputs[24*257], gains_l[24], gains_r[24], ref[515], opt[515];
    uint32_t state=123;
    for(unsigned i=0;i<24*257;i++) { state=state*1664525u+1013904223u; inputs[i]=(int16_t)((int32_t)(state>>16)-32768); }
    for(unsigned i=0;i<24;i++) { gains_l[i]=(i%2)?INT16_MIN:INT16_MAX; gains_r[i]=(int16_t)((int)i*2048-24576); }
    const size_t sizes[]={1,31,32,33,63,64,65,255,256,257};
    for(unsigned v=0;v<=24;v++) for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++) {
        size_t n=sizes[k]; ref[2*n]=opt[2*n]=123;
        assert(pcm_mix(ref,inputs,gains_l,gains_r,n,v)==0);
        assert(pcm_mix_tiled(opt,inputs,gains_l,gains_r,n,v)==0);
        assert(memcmp(ref,opt,2*n*sizeof(int16_t))==0 && opt[2*n]==123);
    }
    /* Exercise safe and unsafe signed accumulation boundaries. In
     * particular, 8 positive gains of 8192 allow INT32_MIN but not
     * overflow; the same negative gains can produce +2^31. */
    const int16_t edge_gains[][3]={{32767,32767,2},{32767,32767,3},
        {-32768,-32767,0},{-32768,-32768,0},{32767,-32768,0},
        {16384,-16384,16384},{0,0,0}};
    for(unsigned g=0;g<sizeof edge_gains/sizeof edge_gains[0];g++) {
        for(unsigned i=0;i<3*33;i++) inputs[i]=(i%3==0)?INT16_MIN:(i%3==1)?INT16_MAX:-1;
        for(unsigned i=0;i<3;i++) gains_r[i]=edge_gains[g][2-i];
        assert(pcm_mix(ref,inputs,edge_gains[g],gains_r,33,3)==0);
        assert(pcm_mix_tiled(opt,inputs,edge_gains[g],gains_r,33,3)==0);
        assert(!memcmp(ref,opt,66*sizeof(int16_t)));
    }
    for(unsigned v=1;v<=24;v++) for(unsigned trial=0;trial<32;trial++) {
        size_t n=sizes[trial%(sizeof sizes/sizeof sizes[0])];
        int limit=trial%2?32768:32768/(int)v;
        for(unsigned i=0;i<v;i++) {
            state=state*1664525u+1013904223u;
            gains_l[i]=(int16_t)((int)(state%(2u*limit))-limit);
            state=state*1664525u+1013904223u;
            gains_r[i]=(int16_t)((int)(state%(2u*limit))-limit);
        }
        for(size_t i=0;i<v*n;i++) {
            state=state*1664525u+1013904223u;
            inputs[i]=(int16_t)((int32_t)(state>>16)-32768);
        }
        ref[2*n]=opt[2*n]=123;
        assert(pcm_mix(ref,inputs,gains_l,gains_r,n,v)==0);
        assert(pcm_mix_tiled(opt,inputs,gains_l,gains_r,n,v)==0);
        assert(!memcmp(ref,opt,2*n*sizeof(int16_t))&&opt[2*n]==123);
    }
    /* Explicit extrema at exact positive/negative admission boundaries. */
    for(unsigned i=0;i<8;i++){full[i]=INT16_MIN;gain[i]=8192;}
    assert(pcm_mix_tiled(o,full,gain,gain,1,8)==0&&o[0]==INT16_MIN&&o[1]==INT16_MIN);
    for(unsigned i=0;i<8;i++)gain[i]=-8192;
    assert(pcm_mix_tiled(o,full,gain,gain,1,8)==0&&o[0]==INT16_MAX&&o[1]==INT16_MAX);
    assert(pcm_mix_tiled(o,0,0,0,4,0)==0);
    for(unsigned i=0;i<8;i++) assert(o[i]==0);
    assert(pcm_mix_tiled(o,s,l,r,4,25)==-1);
    assert(pcm_mix_tiled(0,s,l,r,4,2)==-1);
    assert(pcm_mix_tiled(0,0,0,0,0,0)==0);
    assert(pcm_mix_tiled(o,s,l,r,SIZE_MAX,2)==-1);
    return 0;
}
