#ifndef FIXED_H
#define FIXED_H
#include <stdint.h>
#include <stddef.h>
/* Generic Q12 transform: floor(acc/4096), then signed 16-bit saturation.
   Not a PS1 GTE implementation. */
int16_t fixed_q12_clamp(int64_t acc);
void fixed_transform3(int16_t *out,const int16_t m[9],const int32_t t[3],const int16_t *v,size_t n);
#endif
