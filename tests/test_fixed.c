#include "fixed.h"
#include <assert.h>
#include <limits.h>
int main(void) {
    assert(fixed_q12_clamp(0)==0);
    assert(fixed_q12_clamp(4095)==0);
    assert(fixed_q12_clamp(4096)==1);
    assert(fixed_q12_clamp(-1)==-1);
    assert(fixed_q12_clamp(-4096)==-1);
    assert(fixed_q12_clamp(-4097)==-2);
    assert(fixed_q12_clamp(INT64_MIN)==INT16_MIN);
    assert(fixed_q12_clamp(INT64_MAX)==INT16_MAX);
    assert(fixed_q12_clamp(32767LL*4096)==32767);
    assert(fixed_q12_clamp(-32768LL*4096)==-32768);
    assert(fixed_q12_clamp(32768LL*4096)==32767);
    assert(fixed_q12_clamp(-32768LL*4096-1)==-32768);
    const int16_t m[9]={4096,2048,0,0,-4096,0,0,0,4096};
    const int32_t t[3]={3,-2,0};
    const int16_t v[6]={2,3,-4,-2,-3,4};
    int16_t out[7]={0,0,0,0,0,0,123};
    fixed_transform3(out,m,t,v,2);
    assert(out[0]==6 && out[1]==-5 && out[2]==-4);
    assert(out[3]==-1 && out[4]==1 && out[5]==4 && out[6]==123);
    const int32_t extreme[3]={INT32_MAX,INT32_MIN,0};
    fixed_transform3(out,m,extreme,v,1);
    assert(out[0]==INT16_MAX && out[1]==INT16_MIN && out[2]==-4);
    fixed_transform3(out,m,t,v,0);
    assert(out[0]==INT16_MAX);
    return 0;
}
