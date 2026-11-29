#include "pspperf_accel.h"

static int valid(const void *dst, const void *src, size_t count) {
    return count <= SIZE_MAX / sizeof(uint32_t) && (!count || (dst && src));
}

static int valid_policy(pspperf_alpha_policy p) {
    return p == PSPPERF_ALPHA_OPAQUE || p == PSPPERF_ALPHA_ZERO_WORD_TRANSPARENT;
}

static uint32_t expand5(uint32_t v) {
    return v * 8u + v / 4u;
}

int pspperf_rgb555_to_rgba8888_ref(uint32_t *dst, const uint16_t *src,
                                  size_t count, pspperf_alpha_policy policy) {
    if (!valid(dst,src,count) || !valid_policy(policy)) return -1;
    for (size_t i=0;i<count;++i) {
        uint32_t p=src[i];
        uint32_t r=expand5(p & 31u), g=expand5((p/32u)&31u), b=expand5((p/1024u)&31u);
        uint32_t a=(policy==PSPPERF_ALPHA_ZERO_WORD_TRANSPARENT && p==0u)?0u:255u;
        dst[i]=r+g*256u+b*65536u+a*16777216u;
    }
    return 0;
}

int pspperf_rgb555_to_rgba8888_packed(uint32_t *dst, const uint16_t *src,
                                     size_t count, pspperf_alpha_policy policy) {
    if (!valid(dst,src,count) || !valid_policy(policy)) return -1;
    for (size_t i=0;i<count;++i) {
        uint32_t p=src[i];
        /* Place five significant bits in each byte, then replicate the top
           three bits into the low bits without cross-channel contamination. */
        uint32_t rgb=((p&0x001fu)<<3)|((p&0x03e0u)<<6)|((p&0x7c00u)<<9);
        rgb|=(rgb>>5)&0x00070707u;
        uint32_t a=(policy==PSPPERF_ALPHA_ZERO_WORD_TRANSPARENT && p==0u)?0u:0xff000000u;
        dst[i]=rgb|a;
    }
    return 0;
}

int pspperf_rgba8888_to_rgb555_ref(uint16_t *dst, const uint32_t *src,
                                  size_t count, unsigned mask_bit) {
    if (!valid(dst,src,count) || mask_bit>1u) return -1;
    for (size_t i=0;i<count;++i) {
        uint32_t p=src[i];
        uint32_t r=(p%256u)/8u, g=((p/256u)%256u)/8u, b=((p/65536u)%256u)/8u;
        dst[i]=(uint16_t)(r+g*32u+b*1024u+mask_bit*32768u);
    }
    return 0;
}

int pspperf_rgba8888_to_rgb555_packed(uint16_t *dst, const uint32_t *src,
                                     size_t count, unsigned mask_bit) {
    if (!valid(dst,src,count) || mask_bit>1u) return -1;
    uint32_t mask=mask_bit<<15;
    for (size_t i=0;i<count;++i) {
        uint32_t p=src[i];
        dst[i]=(uint16_t)(((p>>3)&0x001fu)|((p>>6)&0x03e0u)|((p>>9)&0x7c00u)|mask);
    }
    return 0;
}
