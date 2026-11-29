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
