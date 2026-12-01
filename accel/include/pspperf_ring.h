/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Luis Cebrian
 * See LICENSE for the complete MIT license. */
#ifndef PSPPERF_RING_H
#define PSPPERF_RING_H
#include <stdint.h>

/* Ring indices are in elements, relative to the ring origin, not pointers.
 * A tap reads/writes width adjacent elements for each advancing cursor.
 * Return the number of consecutive cursor steps before that tap would
 * cross the ring boundary. On invalid input or an initially split tap,
 * return zero without writing position. Cursor and offset are normalized.
 * No addition can overflow, even for size == UINT32_MAX. */
static inline uint32_t pspperf_ring_tap_span(uint32_t size,uint32_t cursor,
    uint32_t offset,uint32_t width,uint32_t *position)
{
    if(!size||cursor>=size||offset>=size||!width||width>size||!position)return 0;
    const uint32_t wrap=size-offset;
    const uint32_t pos=cursor>=wrap?cursor-wrap:cursor+offset;
    const uint32_t room=size-pos;
    if(room<width)return 0;
    *position=pos;
    return room-width+1u;
}
#endif
