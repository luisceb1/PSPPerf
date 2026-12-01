/* SPDX-License-Identifier: MIT */
#include "pspperf_accel.h"
#include <assert.h>
#include <stdio.h>

static uint32_t rng=0x65c9123u;
static uint32_t next(void){rng=rng*1664525u+1013904223u;return rng;}
static void check(uint32_t size,uint32_t cursor,uint32_t offset,uint32_t width){
    const uint32_t pos=(uint32_t)(((uint64_t)cursor+offset)%size);
    const uint32_t want=(uint64_t)pos+width<=size?size-pos-width+1u:0;
    uint32_t actual=UINT32_MAX;
    assert(pspperf_ring_tap_span(size,cursor,offset,width,&actual)==want);
    assert(actual==(want?pos:UINT32_MAX));
}
int main(void){
    unsigned long cases=0;
    for(uint32_t size=1;size<=48;++size)
        for(uint32_t c=0;c<size;++c)for(uint32_t o=0;o<size;++o)
            for(uint32_t w=1;w<=size;++w){check(size,c,o,w);++cases;}
    for(unsigned i=0;i<100000;++i){
        const uint32_t size=UINT32_MAX-(next()&0xffffu);
        uint32_t c=next()%size,o=next()%size,w=1+next()%size;
        check(size,c,o,w);++cases;
    }
    for(unsigned i=0;i<10000;++i){
        uint32_t size=1+next()%127,c=next()%size,requested=1+next()%256;
        uint32_t o[24],w[24],p[24],reference[24],limit=requested;
        for(unsigned j=0;j<24;++j){
            o[j]=next()%size;w[j]=1+next()%(size<4?size:4);p[j]=UINT32_MAX;
            reference[j]=(uint32_t)(((uint64_t)c+o[j])%size);
            uint32_t n=reference[j]+w[j]>size?0:size-reference[j]-w[j]+1;
            if(n<limit)limit=n;
        }
        assert(pspperf_ring_span(size,c,o,w,24,requested,p)==limit);
        for(unsigned j=0;j<24;++j)assert(p[j]==(limit?reference[j]:UINT32_MAX));
        ++cases;
    }
    uint32_t pos=99,offsets[]={0,9},widths[]={1,2},p[]={99,99};
    assert(!pspperf_ring_tap_span(0,0,0,1,&pos)&&pos==99);
    assert(!pspperf_ring_tap_span(10,10,0,1,&pos)&&pos==99);
    assert(!pspperf_ring_tap_span(10,0,10,1,&pos)&&pos==99);
    assert(!pspperf_ring_tap_span(10,0,0,0,&pos)&&pos==99);
    assert(!pspperf_ring_tap_span(10,0,0,11,&pos)&&pos==99);
    assert(!pspperf_ring_tap_span(10,0,0,1,0));
    assert(!pspperf_ring_span(10,0,offsets,widths,2,1,p)&&p[0]==99&&p[1]==99);
    assert(pspperf_ring_span(10,0,0,0,0,100,0)==100);
    assert(!pspperf_ring_span(10,0,0,0,1,1,p)&&p[0]==99);
    printf("PASS circular tap span: %lu cases, wrap, invalid arguments and no partial writes\n",cases);
}
