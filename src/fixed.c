#include "fixed.h"
#include <limits.h>
int16_t fixed_q12_clamp(int64_t acc) {
    int64_t q=acc/4096;
    if(acc%4096<0) --q;
    if(q>INT16_MAX) return INT16_MAX;
    if(q<INT16_MIN) return INT16_MIN;
    return (int16_t)q;
}
void fixed_transform3(int16_t *out,const int16_t m[9],const int32_t t[3],const int16_t *v,size_t n) {
    for(size_t i=0;i<n;i++,v+=3,out+=3)
        for(size_t r=0;r<3;r++) {
            int64_t acc=(int64_t)t[r]*4096;
            for(size_t c=0;c<3;c++) acc+=(int64_t)m[3*r+c]*v[c];
            out[r]=fixed_q12_clamp(acc);
        }
}
