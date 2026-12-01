/* SPDX-License-Identifier: MIT */
#include "pspperf_accel.h"

uint32_t pspperf_ring_span(uint32_t size,uint32_t cursor,
    const uint32_t *offsets,const uint32_t *widths,size_t count,
    uint32_t requested,uint32_t *positions)
{
    if(!size||cursor>=size||!requested||(count&&(!offsets||!widths||!positions)))return 0;
    uint32_t span=requested;
    for(size_t i=0;i<count;++i){
        uint32_t pos;
        const uint32_t n=pspperf_ring_tap_span(size,cursor,offsets[i],widths[i],&pos);
        if(!n)return 0;
        if(n<span)span=n;
    }
    for(size_t i=0;i<count;++i)
        (void)pspperf_ring_tap_span(size,cursor,offsets[i],widths[i],positions+i);
    return span;
}
