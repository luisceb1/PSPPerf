#include "vector.h"
#include <assert.h>
int main(void) {
    float a[]={1,-2,0,4}, b[]={2,3,-4,-4}, out[4], expected[]={3,1,-4,0};
    vector_add_scalar(out,a,b,4);
    assert(vector_equal(out,expected,4));
    out[0]=0; assert(!vector_equal(out,expected,4));
    return 0;
}
