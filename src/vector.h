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
/* Row-major 4x4 matrix, n input vectors of four floats.
   VFPU matrix/input/output 16-byte aligned; no overlapping arrays. */
void transform4_scalar(float *out,const float *m,const float *v,size_t n);
void transform4_vfpu(float *out,const float *m,const float *v,size_t n);
#endif
