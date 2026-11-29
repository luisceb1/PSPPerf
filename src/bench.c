#include "bench.h"
#include <string.h>
uint32_t bench_integer(uint32_t x, unsigned iterations) {
    while (iterations--) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; }
    return x;
}
uint32_t bench_copy(unsigned char *dst, const unsigned char *src, size_t n, unsigned repetitions) {
    uint32_t checksum = 0;
    if (!n) return 0;
    for (unsigned i=0; i<repetitions; ++i) {
        memcpy(dst, src, n);
        checksum += dst[i % n];
        __asm__ volatile("" : : "r"(dst) : "memory");
    }
    return checksum;
}

/* Sattolo shuffle of a successor array: one cycle, no auxiliary allocation. */
int bench_ring_init(uint32_t *next, uint32_t count, uint32_t seed) {
    if (!next || count < 2 || !seed) return -1;
    for (uint32_t i=0; i<count; ++i) next[i]=i;
    for (uint32_t i=count-1; i>0; --i) {
        seed=bench_integer(seed,1);
        uint32_t j=seed%i, tmp=next[i];
        next[i]=next[j]; next[j]=tmp;
    }
    return 0;
}
uint32_t bench_chase(const uint32_t *next, uint32_t start, unsigned iterations) {
    while (iterations--) start=next[start];
    return start;
}
