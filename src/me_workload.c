#include "me_workload.h"
void me_workload(uint32_t *out,const uint32_t *seeds,size_t jobs,unsigned iterations) {
    for(size_t j=0;j<jobs;j++) {
        uint32_t x=seeds[j];
        for(unsigned i=0;i<iterations;i++) { x^=x<<13; x^=x>>17; x^=x<<5; }
        out[j]=x;
    }
}
