#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <psppower.h>
#include <stdio.h>
#include <errno.h>
#include "menu_logic.h"

PSP_MODULE_INFO("PSPPerfUnified",0,0,7);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);

int baseline_suite_run(void);
int pixel_suite_run(void);

static int exit_callback(int a,int b,void *p) {
    (void)a;(void)b;(void)p; sceKernelExitGame(); return 0;
}
static int callback_thread(SceSize a,void *p) {
    (void)a;(void)p;
    int cb=sceKernelCreateCallback("Exit",exit_callback,0);
    if(cb>=0) sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}
static unsigned buttons(void) {
    SceCtrlData p={0};
    if(sceCtrlReadBufferPositive(&p,1)<=0) return 0;
    return p.Buttons&(PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_CROSS|PSP_CTRL_CIRCLE);
}
static unsigned next_press(void) {
    unsigned b;
    while(buttons()) sceKernelDelayThread(20000);
    while(!(b=buttons())) sceKernelDelayThread(20000);
    return b;
}
/* Protect existing data. A read error other than missing file is treated
   conservatively as unavailable; never deliberately overwrite a known CSV. */
static int output_unavailable(const char *name) {
    errno=0;
    FILE *f=fopen(name,"rb");
    if(f) { fclose(f); return 1; }
    return errno!=ENOENT;
}
static unsigned unavailable(unsigned attempted) {
    if(output_unavailable("PSPPERF.CSV")) attempted|=SUITE_BASELINE;
    if(output_unavailable("PSPPIXEL.CSV")) attempted|=SUITE_PIXELS;
    return attempted;
}
static void draw(unsigned selected,unsigned blocked) {
    static const char *labels[]={"Baseline: CPU / VFPU / GE / audio / storage",
      "Pixel Lab: RGB555 <-> RGBA8888","Run both suites","Exit"};
    pspDebugScreenInit();
    pspDebugScreenPrintf("PSPPerf 0.7-dev | Unified Lab\n");
    pspDebugScreenPrintf("Experimental - physical validation pending\n\n");
    pspDebugScreenPrintf("CPU %d MHz | BUS %d MHz\n\n",scePowerGetCpuClockFrequencyInt(),scePowerGetBusClockFrequencyInt());
    for(unsigned i=0;i<MENU_COUNT;++i) {
        unsigned m=menu_mask(i);
        pspDebugScreenPrintf("%c %s%s\n",selected==i?'>':' ',labels[i],
                            m&&(m&blocked)?" [CSV protected]":"");
    }
    pspDebugScreenPrintf("\nUP/DOWN: select | CROSS: run | CIRCLE: exit\n");
    pspDebugScreenPrintf("Copy CSVs to PC and remove them before reruns.\n");
    pspDebugScreenPrintf("Use baseline first. No clock or firmware changes.\n");
}
int main(void) {
    int th=sceKernelCreateThread("callbacks",callback_thread,0x11,0x1000,0,0);
    if(th>=0) sceKernelStartThread(th,0,0);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    unsigned selected=0,attempted=0;
    for(;;) {
        unsigned blocked=unavailable(attempted);
        draw(selected,blocked);
        unsigned b=next_press();
        if(b&PSP_CTRL_CIRCLE) break;
        if(b&PSP_CTRL_UP) { selected=menu_step(selected,-1); continue; }
        if(b&PSP_CTRL_DOWN) { selected=menu_step(selected,1); continue; }
        if(!(b&PSP_CTRL_CROSS)) continue;
        if(selected==MENU_EXIT) break;
        unsigned requested=menu_mask(selected);
        if(!menu_can_run(requested,blocked)) {
            pspDebugScreenPrintf("\nCSV exists or cannot be checked. Exit and back up.\nPress CROSS or CIRCLE.\n");
            do { b=next_press(); } while(!(b&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)));
            if(b&PSP_CTRL_CIRCLE) break;
            continue;
        }
        int rc=0;
        if(requested&SUITE_BASELINE) {
            attempted|=SUITE_BASELINE;
            rc=baseline_suite_run();
        }
        if(!rc && (requested&SUITE_PIXELS)) {
            attempted|=SUITE_PIXELS;
            rc=pixel_suite_run();
        }
        pspDebugScreenPrintf("\n%s\n",rc?"Suite I/O failed; inspect files.":"Suite finished; inspect CSV for failed rows.");
        pspDebugScreenPrintf("CROSS: menu | CIRCLE: exit\n");
        do { b=next_press(); } while(!(b&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)));
        if(b&PSP_CTRL_CIRCLE) break;
    }
    sceKernelExitGame(); return 0;
}
