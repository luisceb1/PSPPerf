#ifndef BENCH_H
#define BENCH_H
#include <stdint.h>
#include <stddef.h>
uint32_t bench_integer(uint32_t seed, unsigned iterations);
uint32_t bench_copy(unsigned char *dst, const unsigned char *src, size_t n, unsigned repetitions);
int bench_ring_init(uint32_t *next, uint32_t count, uint32_t seed);
uint32_t bench_chase(const uint32_t *next, uint32_t start, unsigned iterations);
#endif
