#include "vector.h"
void vector_add_scalar(float *out,const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++) out[i]=a[i]+b[i];
}
int vector_equal(const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++) if(a[i]!=b[i]) return 0;
    return 1;
}
