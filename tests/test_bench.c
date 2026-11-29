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
    return 0;
}
