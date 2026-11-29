#include "vector.h"
void vector_add_scalar(float *out,const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++) out[i]=a[i]+b[i];
}
int vector_equal(const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++) if(a[i]!=b[i]) return 0;
    return 1;
}

void vector_dot_scalar(float *out,const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++,a+=4,b+=4)
        out[i]=((a[0]*b[0]+a[1]*b[1])+a[2]*b[2])+a[3]*b[3];
}

void transform4_scalar(float *out,const float *m,const float *v,size_t n) {
    for(size_t i=0;i<n;i++,v+=4,out+=4)
        for(size_t r=0;r<4;r++) {
            const float *a=m+4*r;
            out[r]=((a[0]*v[0]+a[1]*v[1])+a[2]*v[2])+a[3]*v[3];
        }
}
