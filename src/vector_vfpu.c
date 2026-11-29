#include "vector.h"
void vector_add_vfpu(float *out,const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i+=4) {
        __asm__ volatile(
            "lv.q C000, 0(%0)\n\t"
            "lv.q C010, 0(%1)\n\t"
            "vadd.q C020, C000, C010\n\t"
            "sv.q C020, 0(%2)\n\t"
            : : "r"(a+i),"r"(b+i),"r"(out+i) : "memory");
    }
}

void vector_dot_vfpu(float *out,const float *a,const float *b,size_t n) {
    for(size_t i=0;i<n;i++,a+=4,b+=4) {
        __asm__ volatile(
            "lv.q C000, 0(%0)\n\t"
            "lv.q C010, 0(%1)\n\t"
            "vdot.q S020, C000, C010\n\t"
            "sv.s S020, 0(%2)\n\t"
            : : "r"(a),"r"(b),"r"(out+i) : "memory");
    }
}

void transform4_vfpu(float *out,const float *m,const float *v,size_t n) {
    /* Keep four matrix rows in VFPU registers for the entire batch.
       No external calls or compiler-generated VFPU operations in this loop. */
    __asm__ volatile(
        "lv.q C000, 0(%0)\n\t"
        "lv.q C010, 16(%0)\n\t"
        "lv.q C020, 32(%0)\n\t"
        "lv.q C030, 48(%0)\n\t"
        : : "r"(m) : "memory");
    for(size_t i=0;i<n;i++,v+=4,out+=4) {
        __asm__ volatile(
            "lv.q C100, 0(%0)\n\t"
            "vdot.q S110, C000, C100\n\t"
            "vdot.q S111, C010, C100\n\t"
            "vdot.q S112, C020, C100\n\t"
            "vdot.q S113, C030, C100\n\t"
            "sv.q C110, 0(%1)\n\t"
            : : "r"(v),"r"(out) : "memory");
    }
}
