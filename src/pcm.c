#include "pcm.h"
#include <limits.h>
static int16_t quantize(int64_t x) {
    int64_t q=x/32768;
    if(x%32768<0) --q;
    if(q>INT16_MAX) return INT16_MAX;
    if(q<INT16_MIN) return INT16_MIN;
    return (int16_t)q;
}
int pcm_mix(int16_t *out,const int16_t *samples,const int16_t *left,const int16_t *right,size_t frames,unsigned voices) {
    if(voices>PCM_MAX_VOICES || frames>SIZE_MAX/2 || (voices && frames>SIZE_MAX/voices)) return -1;
    if(!frames) return 0;
    if(!out || (voices && (!samples || !left || !right))) return -1;
    for(size_t i=0;i<frames;i++) {
        int64_t l=0,r=0;
        for(unsigned v=0;v<voices;v++) {
            int32_t s=samples[v*frames+i];
            l+=(int64_t)s*left[v]; r+=(int64_t)s*right[v];
        }
        out[2*i]=quantize(l); out[2*i+1]=quantize(r);
    }
    return 0;
}

int pcm_mix_tiled(int16_t *out,const int16_t *samples,const int16_t *left,const int16_t *right,size_t frames,unsigned voices) {
    if(voices>PCM_MAX_VOICES || frames>SIZE_MAX/2 || (voices && frames>SIZE_MAX/voices)) return -1;
    if(!frames) return 0;
    if(!out || (voices && (!samples || !left || !right))) return -1;
    enum { TILE=32 };
    for(size_t start=0;start<frames;) {
        size_t count=frames-start<TILE?frames-start:TILE;
        int64_t l[TILE]={0},r[TILE]={0};
        for(unsigned v=0;v<voices;v++) {
            const int16_t *p=samples+v*frames+start;
            const int32_t gl=left[v],gr=right[v];
            for(size_t i=0;i<count;i++) {
                l[i]+=(int64_t)p[i]*gl; r[i]+=(int64_t)p[i]*gr;
            }
        }
        for(size_t i=0;i<count;i++) {
            out[2*(start+i)]=quantize(l[i]); out[2*(start+i)+1]=quantize(r[i]);
        }
        start+=count;
    }
    return 0;
}
