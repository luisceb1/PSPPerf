#include "ge_transfer.h"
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
    sceGuTerm();
}
