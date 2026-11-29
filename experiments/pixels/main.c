#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <psppower.h>
#include <stdio.h>
#include <string.h>
#include "pspperf_accel.h"
#include "measurement.h"
#include "fixture.h"

#ifndef PSPPERF_SUITE_ONLY
PSP_MODULE_INFO("PSPPerfPixel",0,0,1);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
#endif
static uint16_t src16[PIXEL_MAX] __attribute__((aligned(64)));
static uint16_t ref16[PIXEL_MAX] __attribute__((aligned(64)));
static uint16_t out16[PIXEL_MAX] __attribute__((aligned(64)));
static uint32_t src32[PIXEL_MAX] __attribute__((aligned(64)));
static uint32_t ref32[PIXEL_MAX] __attribute__((aligned(64)));
static uint32_t out32[PIXEL_MAX] __attribute__((aligned(64)));

static int convert(unsigned reverse,unsigned packed,unsigned n) {
    if(reverse) return packed?pspperf_rgba8888_to_rgb555_packed(out16,src32,n,0)
                             :pspperf_rgba8888_to_rgb555_ref(out16,src32,n,0);
    return packed?pspperf_rgb555_to_rgba8888_packed(out32,src16,n,PSPPERF_ALPHA_OPAQUE)
                 :pspperf_rgb555_to_rgba8888_ref(out32,src16,n,PSPPERF_ALPHA_OPAQUE);
}
static int matches(unsigned reverse,unsigned n) {
    return reverse?memcmp(out16,ref16,n*sizeof *out16)==0
                  :memcmp(out32,ref32,n*sizeof *out32)==0;
}
static uint32_t checksum(unsigned reverse,unsigned n) {
    return reverse?pixel_hash16(out16,n):pixel_hash32(out32,n);
}
int pixel_suite_run(void) {
    pspDebugScreenInit();
    pspDebugScreenPrintf("PSPPerf Pixel Lab v1 - experimental\n");
    FILE *f=fopen("PSPPIXEL.CSV","w");
    if(!f) { pspDebugScreenPrintf("Cannot open PSPPIXEL.CSV\n"); return -1; }
    fprintf(f,"schema,test,trial,cpu_mhz,bus_mhz,work_units,elapsed_us,checksum\n");
    pixel_input(src16,src32,PIXEL_MAX);
    for(unsigned s=0;s<sizeof pixel_sizes/sizeof pixel_sizes[0];++s) {
        unsigned n=pixel_sizes[s], reps=PIXEL_WORK/n;
        for(unsigned reverse=0;reverse<2;++reverse) {
            int rc=reverse?pspperf_rgba8888_to_rgb555_ref(ref16,src32,n,0)
                          :pspperf_rgb555_to_rgba8888_ref(ref32,src16,n,PSPPERF_ALPHA_OPAQUE);
            uint32_t expected=reverse?pixel_reverse_hash[s]:pixel_forward_hash[s];
            int ready=rc==0 && (reverse?pixel_hash16(ref16,n):pixel_hash32(ref32,n))==expected;
            for(unsigned trial=0;trial<7;++trial) for(unsigned order=0;order<2;++order) {
                unsigned packed=(trial+order)%2;
                int ok=ready && convert(reverse,packed,n)==0 && matches(reverse,n);
                if(reverse) memset(out16,0xa5,n*sizeof *out16);
                else memset(out32,0xa5,n*sizeof *out32);
                int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
                uint64_t t=sceKernelGetSystemTimeWide();
                if(ok) for(unsigned rep=0;rep<reps;++rep)
                    if(convert(reverse,packed,n)!=0) { ok=0; break; }
                uint64_t us=sceKernelGetSystemTimeWide()-t;
                uint32_t sum=checksum(reverse,n);
                measurement(f,trial,cpu,bus,PIXEL_WORK,us,sum,ok && sum==expected && matches(reverse,n),
                    "pixel_%s_%u_%s",reverse?"reverse":"forward",n,packed?"packed":"reference");
            }
            fflush(f);
        }
        pspDebugScreenPrintf("Pixel size %u complete\n",n);
    }
    int error=ferror(f);
    if(fclose(f)!=0) error=1;
    pspDebugScreenPrintf(error?"CSV write failed\n":"Saved PSPPIXEL.CSV\n");
    return error ? -1 : 0;
}

#ifndef PSPPERF_SUITE_ONLY
static int exit_callback(int a,int b,void *p) { (void)a;(void)b;(void)p; sceKernelExitGame(); return 0; }
static int callback_thread(SceSize a,void *p) {
    (void)a;(void)p;
    int cb=sceKernelCreateCallback("Exit",exit_callback,0);
    if(cb>=0) sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}
int main(void) {
    int th=sceKernelCreateThread("callbacks",callback_thread,0x11,0x1000,0,0);
    if(th>=0) sceKernelStartThread(th,0,0);
    (void)pixel_suite_run();
    pspDebugScreenPrintf("Press CROSS to exit\n");
    for(;;) { SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1); if(pad.Buttons&PSP_CTRL_CROSS) break; sceKernelDelayThread(20000); }
    sceKernelExitGame(); return 0;
}
#endif
