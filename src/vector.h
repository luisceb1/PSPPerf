#ifndef VECTOR_H
#define VECTOR_H
#include <stddef.h>
void vector_add_scalar(float *out,const float *a,const float *b,size_t n);
/* All arrays must be 16-byte aligned, non-overlapping; n multiple of four. */
void vector_add_vfpu(float *out,const float *a,const float *b,size_t n);
int vector_equal(const float *a,const float *b,size_t n);
/* n is the number of four-float vectors; inputs aligned to 16 bytes.
   Output has n floats and must not overlap inputs. */
void vector_dot_scalar(float *out,const float *a,const float *b,size_t n);
void vector_dot_vfpu(float *out,const float *a,const float *b,size_t n);
#endif
