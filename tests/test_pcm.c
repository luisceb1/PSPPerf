#include "pcm.h"
#include <assert.h>
#include <limits.h>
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
    return 0;
}
