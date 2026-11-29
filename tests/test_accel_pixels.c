#include "pspperf_accel.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

static uint16_t all[65536], back[65536];
static uint32_t ref[65536], packed[65536];

static void exhaustive_rgb555(void) {
    for(unsigned p=0;p<65536;p++) all[p]=(uint16_t)p;
    for(unsigned policy=0;policy<2;policy++) {
        assert(pspperf_rgb555_to_rgba8888_ref(ref,all,65536,(pspperf_alpha_policy)policy)==0);
        assert(pspperf_rgb555_to_rgba8888_packed(packed,all,65536,(pspperf_alpha_policy)policy)==0);
        assert(memcmp(ref,packed,sizeof ref)==0);
        for(unsigned p=0;p<65536;p++) {
            unsigned r=p&31u,g=(p>>5)&31u,b=(p>>10)&31u;
            uint32_t expected=(r<<3)|(r>>2)|(((g<<3)|(g>>2))<<8)|(((b<<3)|(b>>2))<<16);
            if(!policy || p!=0) expected|=0xff000000u;
            assert(packed[p]==expected);
        }
        for(unsigned mask=0;mask<2;mask++) {
            assert(pspperf_rgba8888_to_rgb555_packed(back,packed,65536,mask)==0);
            for(unsigned p=0;p<65536;p++) assert(back[p]==((p&0x7fffu)|(mask<<15)));
        }
    }
    assert(packed[0]==0u && packed[0x8000]==0xff000000u);
    assert(packed[0x001f]==0xff0000ffu && packed[0x7c00]==0xffff0000u);
}

static void exhaustive_rgb888(void) {
    uint32_t source[256];
    uint16_t a[256], b[256];
    for(unsigned red=0;red<256;red++) for(unsigned green=0;green<256;green++) {
        for(unsigned blue=0;blue<256;blue++)
            source[blue]=red|(green<<8)|(blue<<16)|(((red^green^blue)&255u)<<24);
        for(unsigned mask=0;mask<2;mask++) {
            assert(pspperf_rgba8888_to_rgb555_ref(a,source,256,mask)==0);
            assert(pspperf_rgba8888_to_rgb555_packed(b,source,256,mask)==0);
            assert(memcmp(a,b,sizeof a)==0);
            for(unsigned blue=0;blue<256;blue++)
                assert(b[blue]==((red/8)|((green/8)<<5)|((blue/8)<<10)|(mask<<15)));
        }
    }
}

static void edges(void) {
    uint16_t in[]={0,1,0x8000,0xffff,0x7fff}, out[]={123,123,123,123,123,123,123};
    uint32_t dst[]={0xdeadbeefu,0,0,0,0,0,0xdeadbeefu};
    assert(pspperf_rgb555_to_rgba8888_packed(dst+1,in,5,PSPPERF_ALPHA_OPAQUE)==0);
    assert(dst[0]==0xdeadbeefu && dst[6]==0xdeadbeefu);
    assert(pspperf_rgba8888_to_rgb555_packed(out+1,dst+1,5,0)==0);
    assert(out[0]==123 && out[6]==123);
    assert(pspperf_rgb555_to_rgba8888_ref(NULL,NULL,0,PSPPERF_ALPHA_OPAQUE)==0);
    assert(pspperf_rgba8888_to_rgb555_ref(NULL,NULL,0,1)==0);
    assert(pspperf_rgb555_to_rgba8888_packed(dst,NULL,1,PSPPERF_ALPHA_OPAQUE)==-1);
    assert(pspperf_rgb555_to_rgba8888_packed(dst,in,1,(pspperf_alpha_policy)2)==-1);
    assert(pspperf_rgba8888_to_rgb555_packed(out,dst,1,2)==-1);
    assert(pspperf_rgba8888_to_rgb555_packed(out,dst,SIZE_MAX,0)==-1);
    assert(out[0]==123 && dst[0]==0xdeadbeefu);
}

int main(void) {
    exhaustive_rgb555();
    exhaustive_rgb888();
    edges();
    return 0;
}
