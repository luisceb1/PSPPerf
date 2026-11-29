#ifndef PIXEL_FIXTURE_H
#define PIXEL_FIXTURE_H
#include <stdint.h>
#include <stddef.h>
#define PIXEL_MAX 32768u
#define PIXEL_WORK 1048576u
static const unsigned pixel_sizes[]={64,1024,32768};
static const uint32_t pixel_forward_hash[]={265945317u,2717827013u,3702971845u};
static const uint32_t pixel_reverse_hash[]={2075949989u,1567176805u,3723657669u};
static inline void pixel_input(uint16_t *s16,uint32_t *s32,size_t n) {
    for(size_t i=0;i<n;++i) {
        s16[i]=(uint16_t)((uint32_t)i*40503u+17u);
        s32[i]=(uint32_t)i*2654435761u+0x12345678u;
    }
}
static inline uint32_t pixel_hash16(const uint16_t *v,size_t n) {
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;++i) h=(h^v[i])*16777619u;
    return h;
}
static inline uint32_t pixel_hash32(const uint32_t *v,size_t n) {
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;++i) h=(h^v[i])*16777619u;
    return h;
}
#endif
