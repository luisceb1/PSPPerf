#ifndef VECTOR_H
#define VECTOR_H
#include <stddef.h>
void vector_add_scalar(float *out,const float *a,const float *b,size_t n);
/* All arrays must be 16-byte aligned, non-overlapping; n multiple of four. */
void vector_add_vfpu(float *out,const float *a,const float *b,size_t n);
int vector_equal(const float *a,const float *b,size_t n);
#endif
