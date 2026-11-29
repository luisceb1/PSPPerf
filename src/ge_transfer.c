#include "ge_transfer.h"
#include "bench.h"
#include <pspgu.h>
#include <pspge.h>
#include <pspkernel.h>
#include <psppower.h>
#include <stdint.h>
#include <string.h>

#define WIDTH 256
#define HEIGHT 256
#define BYTES (WIDTH*HEIGHT*4u)
#define REPS 32
/* Leave debug framebuffer (512 x 272 x 4) and its immediate surroundings alone. */
#define OFFSET 0x100000u
static uint32_t pixels[WIDTH*HEIGHT] __attribute__((aligned(64)));
static unsigned int list[4096] __attribute__((aligned(64)));

static int verify(const volatile uint32_t *p) {
    for(unsigned i=0;i<WIDTH*HEIGHT;i++) if(p[i]!=pixels[i]) return 0;
    return 1;
}
void ge_transfer_bench(FILE *f) {
    if(sceGeEdramGetSize()<OFFSET+BYTES) {
        fprintf(f,"1,ge_transfer_skipped,0,0,0,0,0,0\n");
        return;
    }
    uintptr_t base=(uintptr_t)sceGeEdramGetAddr();
    void *target=(void *)(base+OFFSET);
    volatile uint32_t *uncached=(volatile uint32_t *)((base+OFFSET)|0x40000000u);
    for(unsigned i=0;i<WIDTH*HEIGHT;i++) pixels[i]=0x12345678u ^ (i*2654435761u);
    sceKernelDcacheWritebackRange(pixels,BYTES);
    sceGuInit();
    for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
        unsigned ge=(trial+order)%2;
        for(unsigned i=0;i<WIDTH*HEIGHT;i++) uncached[i]=~pixels[i];
        int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
        uint64_t t=sceKernelGetSystemTimeWide();
        for(unsigned rep=0;rep<REPS;rep++) {
            if(ge) {
                sceGuStart(GU_DIRECT,list);
                sceGuCopyImage(GU_PSM_8888,0,0,WIDTH,HEIGHT,WIDTH,pixels,0,0,WIDTH,target);
                sceGuFinish();
                sceGuSync(0,0);
            } else {
                memcpy((void *)uncached,pixels,BYTES);
                __asm__ volatile("sync" ::: "memory");
            }
        }
        uint64_t us=sceKernelGetSystemTimeWide()-t;
        if(verify(uncached))
            fprintf(f,"1,ram_vram_%s,%u,%d,%d,%u,%llu,1\n",ge?"ge":"cpu",trial,cpu,bus,BYTES*REPS,(unsigned long long)us);
        else fprintf(f,"1,ram_vram_%s_failed,%u,%d,%d,0,0,0\n",ge?"ge":"cpu",trial,cpu,bus);
    }
    /* Four disjoint 256 KiB destinations occupy the upper 1 MiB of EDRAM.
       Distinct source patterns prevent a final repeated copy masking missing commands. */
    if(sceGeEdramGetSize()>=OFFSET+4*BYTES) {
        static uint32_t batch_pixels[4][WIDTH*HEIGHT] __attribute__((aligned(64)));
        for(unsigned j=0;j<4;j++) for(unsigned i=0;i<WIDTH*HEIGHT;i++)
            batch_pixels[j][i]=pixels[i] ^ (0x11111111u*(j+1));
        sceKernelDcacheWritebackRange(batch_pixels,sizeof batch_pixels);
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned batched=(trial+order)%2;
            for(unsigned j=0;j<4;j++) for(unsigned i=0;i<WIDTH*HEIGHT;i++)
                uncached[j*WIDTH*HEIGHT+i]=~batch_pixels[j][i];
            __asm__ volatile("sync" ::: "memory");
            int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<REPS/4;rep++) {
                if(batched) sceGuStart(GU_DIRECT,list);
                for(unsigned j=0;j<4;j++) {
                    if(!batched) sceGuStart(GU_DIRECT,list);
                    sceGuCopyImage(GU_PSM_8888,0,0,WIDTH,HEIGHT,WIDTH,batch_pixels[j],0,0,WIDTH,(void *)(base+OFFSET+j*BYTES));
                    if(!batched) { sceGuFinish(); sceGuSync(0,0); }
                }
                if(batched) { sceGuFinish(); sceGuSync(0,0); }
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            int ok=1;
            for(unsigned j=0;j<4;j++) for(unsigned i=0;i<WIDTH*HEIGHT;i++)
                if(uncached[j*WIDTH*HEIGHT+i]!=batch_pixels[j][i]) ok=0;
            if(ok) fprintf(f,"1,ge_copy4_%s,%u,%d,%d,%u,%llu,1\n",batched?"batch":"single",trial,cpu,bus,BYTES*REPS,(unsigned long long)us);
            else fprintf(f,"1,ge_copy4_%s_failed,%u,%d,%d,0,0,0\n",batched?"batch":"single",trial,cpu,bus);
        }
    } else fprintf(f,"1,ge_copy4_skipped,0,0,0,0,0,0\n");
    /* Offscreen 256x256 framebuffer. 64 non-overlapping 32x32 sprites. */
    {
        typedef struct { uint32_t color; int16_t x,y,z,pad; } Vertex;
        static Vertex vertices[128] __attribute__((aligned(64)));
        for(unsigned j=0;j<64;j++) {
            uint32_t color=0xff000000u | ((j*123457u+1u)&0xffffffu);
            int16_t x=(int16_t)((j%8)*32), y=(int16_t)((j/8)*32);
            vertices[2*j]=(Vertex){color,x,y,0,0};
            vertices[2*j+1]=(Vertex){color,(int16_t)(x+32),(int16_t)(y+32),0,0};
        }
        /* GU color8888 + vertex16 uses 4-byte alignment, 12-byte stride. */
        sceKernelDcacheWritebackRange(vertices,sizeof vertices);
        sceGuStart(GU_DIRECT,list);
        sceGuDrawBuffer(GU_PSM_8888,(void *)(uintptr_t)OFFSET,WIDTH);
        sceGuOffset(0,0);
        sceGuViewport(128,128,WIDTH,HEIGHT);
        sceGuScissor(0,0,WIDTH,HEIGHT);
        sceGuEnable(GU_SCISSOR_TEST);
        sceGuDisable(GU_TEXTURE_2D);
        sceGuDisable(GU_BLEND);
        sceGuDisable(GU_DEPTH_TEST);
        sceGuDisable(GU_ALPHA_TEST);
        sceGuDisable(GU_COLOR_TEST);
        sceGuDisable(GU_STENCIL_TEST);
        sceGuDisable(GU_CULL_FACE);
        sceGuDisable(GU_LIGHTING);
        sceGuDisable(GU_DITHER);
        sceGuDisable(GU_FOG);
        sceGuPixelMask(0);
        sceGuFinish(); sceGuSync(0,0);
        const int flags=GU_COLOR_8888|GU_VERTEX_16BIT|GU_TRANSFORM_2D;
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned batched=(trial+order)%2;
            for(unsigned i=0;i<WIDTH*HEIGHT;i++) uncached[i]=0;
            __asm__ volatile("sync" ::: "memory");
            int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<32;rep++) {
                sceGuStart(GU_DIRECT,list);
                if(batched) sceGuDrawArray(GU_SPRITES,flags,128,0,vertices);
                else for(unsigned j=0;j<64;j++)
                    sceGuDrawArray(GU_SPRITES,flags,2,0,&vertices[2*j]);
                sceGuFinish(); sceGuSync(0,0);
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            int ok=1;
            for(unsigned y=0;y<HEIGHT;y++) for(unsigned x=0;x<WIDTH;x++)
                if((uncached[y*WIDTH+x]&0xffffffu)!=(vertices[2*((y/32)*8+x/32)].color&0xffffffu)) ok=0;
            if(ok) fprintf(f,"1,ge_sprites_%s,%u,%d,%d,2048,%llu,1\n",batched?"batch":"single",trial,cpu,bus,(unsigned long long)us);
            else fprintf(f,"1,ge_sprites_%s_failed,%u,%d,%d,0,0,0\n",batched?"batch":"single",trial,cpu,bus);
        }
    }
    /* Same GE transfer and dependent integer workload in both modes.
       Source, destination and command list remain untouched until sync. */
    {
        const unsigned iterations=65536;
        uint32_t expected=1;
        for(unsigned rep=0;rep<REPS;rep++) expected=bench_integer(expected,iterations);
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned overlap=(trial+order)%2;
            for(unsigned i=0;i<WIDTH*HEIGHT;i++) uncached[i]=~pixels[i];
            __asm__ volatile("sync" ::: "memory");
            uint32_t sum=1;
            int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<REPS;rep++) {
                sceGuStart(GU_DIRECT,list);
                sceGuCopyImage(GU_PSM_8888,0,0,WIDTH,HEIGHT,WIDTH,pixels,0,0,WIDTH,target);
                sceGuFinish();
                if(!overlap) sceGuSync(0,0);
                sum=bench_integer(sum,iterations);
                if(overlap) sceGuSync(0,0);
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            if(sum==expected && verify(uncached))
                fprintf(f,"1,ge_cpu_%s,%u,%d,%d,%u,%llu,%u\n",overlap?"overlap":"serial",trial,cpu,bus,REPS,(unsigned long long)us,(unsigned)sum);
            else fprintf(f,"1,ge_cpu_%s_failed,%u,%d,%d,0,0,0\n",overlap?"overlap":"serial",trial,cpu,bus);
        }
    }
    sceGuTerm();
}
