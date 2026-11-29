#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <psppower.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bench.h"
#include "measurement.h"
#include "storage.h"
#include "vector.h"
#include "fixed.h"
#include "pcm.h"
#include "audio_output.h"
#include "ge_transfer.h"
#ifndef PSPPERF_SUITE_ONLY
PSP_MODULE_INFO("PSPPerf", 0, 0, 6);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
#endif
#define N (1024*1024)
static unsigned char src[N] __attribute__((aligned(64)));
static unsigned char dst[N] __attribute__((aligned(64)));
static uint32_t ring[N/sizeof(uint32_t)] __attribute__((aligned(64)));
#define VN 1024
static float va[VN] __attribute__((aligned(16))), vb[VN] __attribute__((aligned(16)));
static float vc[VN] __attribute__((aligned(16))), vd[VN] __attribute__((aligned(16)));
int baseline_suite_run(void) {
    pspDebugScreenInit();
    pspDebugScreenPrintf("PSPPerf 0.6 RC1 - experimental\n");
    FILE *f=fopen("PSPPERF.CSV","w");
    if(!f) { pspDebugScreenPrintf("Cannot open PSPPERF.CSV\n"); return -1; }
    fprintf(f,"schema,test,trial,cpu_mhz,bus_mhz,work_units,elapsed_us,checksum\n");
    for(unsigned i=0;i<N;i++) src[i]=(unsigned char)i;
    (void)bench_integer(1,100000); (void)bench_copy(dst,src,N,4);
    for(unsigned trial=0;trial<7;trial++) {
        int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
        uint64_t t=sceKernelGetSystemTimeWide();
        uint32_t sum=bench_integer(1,2000000);
        uint64_t us=sceKernelGetSystemTimeWide()-t;
        measurement(f,trial,cpu,bus,2000000,us,sum,sum==3781158709u,"integer_xorshift");
        cpu=scePowerGetCpuClockFrequencyInt(); bus=scePowerGetBusClockFrequencyInt();
        t=sceKernelGetSystemTimeWide(); sum=bench_copy(dst,src,N,32); us=sceKernelGetSystemTimeWide()-t;
        measurement(f,trial,cpu,bus,33554432,us,sum,sum==496 && memcmp(dst,src,N)==0,"memcpy_1m");
        pspDebugScreenPrintf("Trial %u/7 complete\n",trial+1);
    }
    for(unsigned bytes=1024;bytes<=N;bytes*=2) {
        uint32_t count=bytes/sizeof(uint32_t);
        if(bench_ring_init(ring,count,123)!=0) break;
        uint32_t start=bench_chase(ring,0,count+1);
        for(unsigned trial=0;trial<7;trial++) {
            int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            uint32_t sum=bench_chase(ring,start,1048576);
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            measurement(f,trial,cpu,bus,1048576,us,sum,sum==start,"chase_%uB",bytes);
        }
        pspDebugScreenPrintf("Cache %u KiB complete\n",bytes/1024);
    }
    FILE *input=fopen("PSPPERF.BIN","rb");
    if(input && fseek(input,0,SEEK_END)==0 && ftell(input)>= (long)STORAGE_MIN_BYTES) {
        const unsigned blocks[]={2048,4096,32768,131072};
        for(unsigned b=0;b<sizeof blocks/sizeof blocks[0];b++) {
            unsigned block=blocks[b], reads=1048576/block;
            for(unsigned trial=0;trial<7;trial++) for(int random=0;random<2;random++) {
                int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
                uint32_t sum=0;
                uint64_t t=sceKernelGetSystemTimeWide();
                int rc=storage_read(input,dst,block,reads,random,&sum);
                uint64_t us=sceKernelGetSystemTimeWide()-t;
                measurement(f,trial,cpu,bus,1048576,us,sum,rc==0,"storage_%s_%uB",random?"random":"seq",block);
                if(rc!=0) pspDebugScreenPrintf("Storage read failed: %u/%u/%d\n",block,trial,random);
            }
        }
        pspDebugScreenPrintf("Storage sweep complete\n");
    } else { fprintf(f,"1,storage_skipped,0,0,0,0,0,0\n"); pspDebugScreenPrintf("Storage skipped: need PSPPERF.BIN >=16 MiB\n"); }
    if(input) fclose(input);
    for(unsigned i=0;i<VN;i++) { va[i]=(float)((int)(i%127)-63); vb[i]=(float)((int)(i%31)-15); }
    vector_add_scalar(vc,va,vb,VN);
    vector_add_vfpu(vd,va,vb,VN);
    if(vector_equal(vc,vd,VN)) {
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned vfpu=(trial+order)%2;
            int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<1024;rep++) {
                if(vfpu) vector_add_vfpu(vd,va,vb,VN);
                else vector_add_scalar(vd,va,vb,VN);
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            measurement(f,trial,cpu,bus,1048576,us,1,vector_equal(vc,vd,VN),"vector_add_%s",vfpu?"vfpu":"scalar");
        }
    } else {
        fprintf(f,"1,vector_add_vfpu_failed,0,0,0,0,0,0\n");
        pspDebugScreenPrintf("VFPU validation failed; skipped\n");
    }
    vector_dot_scalar(vc,va,vb,VN/4);
    vector_dot_vfpu(vd,va,vb,VN/4);
    if(vector_equal(vc,vd,VN/4)) {
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned vfpu=(trial+order)%2;
            int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<1024;rep++) {
                if(vfpu) vector_dot_vfpu(vd,va,vb,VN/4);
                else vector_dot_scalar(vd,va,vb,VN/4);
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            measurement(f,trial,cpu,bus,262144,us,1,vector_equal(vc,vd,VN/4),"vector_dot4_%s",vfpu?"vfpu":"scalar");
        }
    } else {
        fprintf(f,"1,vector_dot4_vfpu_failed,0,0,0,0,0,0\n");
        pspDebugScreenPrintf("VFPU dot validation failed; skipped\n");
    }
    static const float matrix[16] __attribute__((aligned(16)))={
        2,1,0,3, 0,-1,2,4, 1,0,1,-2, 0,0,0,1
    };
    transform4_scalar(vc,matrix,va,VN/4);
    transform4_vfpu(vd,matrix,va,VN/4);
    if(vector_equal(vc,vd,VN)) {
        for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
            unsigned vfpu=(trial+order)%2;
            int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
            uint64_t t=sceKernelGetSystemTimeWide();
            for(unsigned rep=0;rep<1024;rep++) {
                if(vfpu) transform4_vfpu(vd,matrix,va,VN/4);
                else transform4_scalar(vd,matrix,va,VN/4);
            }
            uint64_t us=sceKernelGetSystemTimeWide()-t;
            measurement(f,trial,cpu,bus,262144,us,1,vector_equal(vc,vd,VN),"transform4_%s",vfpu?"vfpu":"scalar");
        }
    } else {
        fprintf(f,"1,transform4_vfpu_failed,0,0,0,0,0,0\n");
        pspDebugScreenPrintf("VFPU transform validation failed; skipped\n");
    }
    static const int16_t fm[9]={4096,2048,0,0,-4096,0,0,0,4096};
    static const int32_t ft[3]={3,-2,0};
    static int16_t fv[768], fo[768];
    for(unsigned i=0;i<768;i++) fv[i]=(int16_t)((int)(i%127)-63);
    for(unsigned trial=0;trial<7;trial++) {
        int cpu=scePowerGetCpuClockFrequencyInt(), bus=scePowerGetBusClockFrequencyInt();
        uint64_t t=sceKernelGetSystemTimeWide();
        for(unsigned rep=0;rep<1024;rep++) fixed_transform3(fo,fm,ft,fv,256);
        uint64_t us=sceKernelGetSystemTimeWide()-t;
        uint32_t sum=0;
        for(unsigned i=0;i<768;i++) sum+=(uint16_t)fo[i];
        measurement(f,trial,cpu,bus,262144,us,sum,sum==25034762u,"fixed_q12_transform3");
    }
    {
        static int16_t samples[PCM_MAX_VOICES*256], left[PCM_MAX_VOICES], right[PCM_MAX_VOICES], mixed[512], reference[512];
        for(unsigned i=0;i<PCM_MAX_VOICES*256;i++) samples[i]=(int16_t)((int)(i%1021)-510);
        for(unsigned i=0;i<PCM_MAX_VOICES;i++) { left[i]=8192; right[i]=(i%2)?-4096:4096; }
        for(unsigned voices=1;voices<=24;voices=(voices==1?8:voices==8?24:25)) {
            pcm_mix(reference,samples,left,right,256,voices);
            for(unsigned trial=0;trial<7;trial++) for(unsigned order=0;order<2;order++) {
                unsigned tiled=(trial+order)%2;
                memset(mixed,0,sizeof mixed);
                int cpu=scePowerGetCpuClockFrequencyInt(),bus=scePowerGetBusClockFrequencyInt();
                uint64_t t=sceKernelGetSystemTimeWide();
                for(unsigned rep=0;rep<256;rep++) {
                    if(tiled) pcm_mix_tiled(mixed,samples,left,right,256,voices);
                    else pcm_mix(mixed,samples,left,right,256,voices);
                }
                uint64_t us=sceKernelGetSystemTimeWide()-t;
                const char *mode=tiled?"tiled":"reference";
                if(memcmp(mixed,reference,sizeof mixed)==0) {
                    uint32_t sum=2166136261u;
                    for(unsigned i=0;i<512;i++) sum=(sum^(uint16_t)mixed[i])*16777619u;
                    measurement(f,trial,cpu,bus,65536,us,sum,1,"pcm_mix_%uvoices_%s",voices,mode);
                } else fprintf(f,"1,pcm_mix_%uvoices_%s_failed,%u,%d,%d,0,0,0\n",voices,mode,trial,cpu,bus);
            }
        }
        pspDebugScreenPrintf("PCM mixer complete\n");
    }
    fflush(f);
    audio_output_bench(f);
    fflush(f);
    pspDebugScreenPrintf("Starting final GE transfer benchmark\n");
    ge_transfer_bench(f);
    pspDebugScreenInit();
    int error=ferror(f); if(fclose(f)!=0) error=1;
    pspDebugScreenPrintf(error?"CSV write failed\n":"Saved PSPPERF.CSV\n");
    return error ? -1 : 0;
}

#ifndef PSPPERF_SUITE_ONLY
static int exit_callback(int a, int b, void *p) { (void)a; (void)b; (void)p; sceKernelExitGame(); return 0; }
static int callback_thread(SceSize a, void *p) { (void)a; (void)p; int cb=sceKernelCreateCallback("Exit",exit_callback,0); if(cb>=0) sceKernelRegisterExitCallback(cb); sceKernelSleepThreadCB(); return 0; }
int main(void) {
    int th=sceKernelCreateThread("callbacks",callback_thread,0x11,0x1000,0,0);
    if(th>=0) sceKernelStartThread(th,0,0);
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    (void)baseline_suite_run();
    pspDebugScreenPrintf("Press CROSS to exit\n");
    for(;;) { SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1); if(pad.Buttons&PSP_CTRL_CROSS) break; sceKernelDelayThread(20000); }
    sceKernelExitGame(); return 0;
}
#endif
