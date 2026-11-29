#ifndef PSPPERF_ACCEL_H
#define PSPPERF_ACCEL_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Experimental API: packed RGB555 has R in bits 0..4, G in 5..9,
 * B in 10..14. Bit 15 is independent metadata, NOT an alpha channel.
 * RGBA8888 is numeric 0xAABBGGRR (R,G,B,A bytes on little-endian PSP).
 * All buffers must be naturally aligned, non-overlapping and have count
 * elements. Zero count permits NULL. Invalid arguments return -1 before
 * writing. These are color conversion kernels, not PS1 blending semantics. */
typedef enum {
    PSPPERF_ALPHA_OPAQUE = 0,
    PSPPERF_ALPHA_ZERO_WORD_TRANSPARENT = 1
} pspperf_alpha_policy;

int pspperf_rgb555_to_rgba8888_ref(uint32_t *dst, const uint16_t *src,
                                  size_t count, pspperf_alpha_policy policy);
int pspperf_rgb555_to_rgba8888_packed(uint32_t *dst, const uint16_t *src,
                                     size_t count, pspperf_alpha_policy policy);

/* Truncate 8-bit RGB to the top five bits; ignore input alpha.
 * mask_bit explicitly sets bit 15 on every output (0 or 1). */
int pspperf_rgba8888_to_rgb555_ref(uint16_t *dst, const uint32_t *src,
                                  size_t count, unsigned mask_bit);
int pspperf_rgba8888_to_rgb555_packed(uint16_t *dst, const uint32_t *src,
                                     size_t count, unsigned mask_bit);
#ifdef __cplusplus
}
#endif
#endif
