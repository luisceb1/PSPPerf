#ifndef STORAGE_H
#define STORAGE_H
#include <stdint.h>
#include <stdio.h>
#define STORAGE_MIN_BYTES (16u*1024u*1024u)
int storage_read(FILE *f, unsigned char *buf, unsigned block, unsigned reads, int random, uint32_t *sum);
#endif
