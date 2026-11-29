#ifndef PCM_H
#define PCM_H
#include <stddef.h>
#include <stdint.h>
#define PCM_MAX_VOICES 24
/* voice-major mono PCM; gains are signed Q15; output interleaved stereo.
 * Buffers must not overlap. Caller provides frames*voices inputs and frames*2 outputs.
 * Zero voices writes silence. Returns -1 for invalid dimensions or pointers. */
int pcm_mix(int16_t *out,const int16_t *samples,const int16_t *left,const int16_t *right,size_t frames,unsigned voices);
/* Same contract as pcm_mix; bounded scratch space, contiguous voice reads. */
int pcm_mix_tiled(int16_t *out,const int16_t *samples,const int16_t *left,const int16_t *right,size_t frames,unsigned voices);
#endif
