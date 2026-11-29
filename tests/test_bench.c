#include "bench.h"
#include <assert.h>
#include <string.h>
int main(void) {
    unsigned char src[256], dst[256];
    for(unsigned i=0;i<256;i++) src[i]=(unsigned char)i;
    assert(bench_integer(1,0)==1);
    assert(bench_integer(1,1)==270369u);
    assert(bench_integer(1,2)==67634689u);
    assert(bench_copy(dst,src,256,32)==496u);
    assert(memcmp(src,dst,256)==0);
    assert(bench_copy(dst,src,0,1)==0);
    uint32_t ring[256], other[256];
    assert(bench_ring_init(ring,256,123)==0);
    assert(bench_ring_init(other,256,123)==0);
    assert(memcmp(ring,other,sizeof ring)==0);
    unsigned char seen[256]={0};
    uint32_t p=0;
    for(unsigned i=0;i<256;i++) {
        assert(p<256 && !seen[p]); seen[p]=1; p=ring[p];
    }
    assert(p==0);
    assert(bench_chase(ring,0,256)==0);
    assert(bench_chase(ring,0,257)==ring[0]);
    assert(bench_ring_init(ring,1,123)==-1);
    assert(bench_ring_init(ring,256,0)==-1);
    return 0;
}
