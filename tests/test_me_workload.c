#include "me_workload.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint32_t seeds[4]={1,2,0,0xffffffffu}, out[5]={0,0,0,0,123}, split[4];
    me_workload(out,seeds,4,0);
    assert(memcmp(out,seeds,sizeof seeds)==0 && out[4]==123);
    me_workload(out,seeds,4,1);
    assert(out[0]==270369u && out[1]==540738u && out[2]==0 && out[4]==123);
    me_workload(out,seeds,4,1024);
    me_workload(split,seeds,2,1024);
    me_workload(split+2,seeds+2,2,1024);
    assert(memcmp(out,split,sizeof split)==0);
    me_workload(out,seeds,0,1);
    assert(memcmp(out,split,sizeof split)==0);
    return 0;
}
