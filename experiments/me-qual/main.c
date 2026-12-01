/* SPDX-License-Identifier: MIT */
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <psppower.h>
#include <pspmodulemgr.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

PSP_MODULE_INFO("PSPPerf ME Qualification",0,0,1);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
static const char *dirs[]={"ms0:/PSP/GAME/PSPPerfMEQual/","ef0:/PSP/GAME/PSPPerfMEQual/"};
static char report[128],module[128],kernel_report[128];
static int append(const char *key,int value) {
    char line[96];
    int n=snprintf(line,sizeof(line),"%s=%08x\n",key,(unsigned)value);
    if(n<0 || (unsigned)n>=sizeof(line))return 0;
    SceUID f=sceIoOpen(report,PSP_O_WRONLY|PSP_O_APPEND,0666);
    if(f<0)return 0;
    int ok=sceIoWrite(f,line,n)==n;
    if(sceIoClose(f)<0)ok=0;
    pspDebugScreenPrintf("%s",line);
    return ok;
}
static unsigned press(void) {
    SceCtrlData p;
    do { sceCtrlReadBufferPositive(&p,1);sceKernelDelayThread(20000); }
    while(p.Buttons&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE));
    do { sceCtrlReadBufferPositive(&p,1);sceKernelDelayThread(20000); }
    while(!(p.Buttons&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)));
    return p.Buttons;
}
int main(int argc,char **argv) {
    pspDebugScreenInit();
    pspDebugScreenPrintf("PSPPerf ME qualification 0.1\nRead-only identity / transient PRX test\n");
    int dev=-1;
    if(argc>0 && argv && argv[0]){
        for(int i=0;i<2;++i){
            char expected[128];
            snprintf(expected,sizeof(expected),"%sEBOOT.PBP",dirs[i]);
            if(!strcasecmp(argv[0],expected))dev=i;
        }
    }
    if(dev<0){
        pspDebugScreenPrintf("Install in PSP/GAME/PSPPerfMEQual.\nCIRCLE to exit.\n");
        goto done;
    }
    snprintf(report,sizeof(report),"%sMEQUAL.TXT",dirs[dev]);
    snprintf(module,sizeof(module),"%smequal.prx",dirs[dev]);
    snprintf(kernel_report,sizeof(kernel_report),"%sMEQUAL-K.TXT",dirs[dev]);
    SceIoStat st;
    if(sceIoGetstat(kernel_report,&st)>=0){
        pspDebugScreenPrintf("Previous kernel report exists. Archive first.\n");
        goto done;
    }
    pspDebugScreenPrintf("No MIST init, no ME writes, no flash writes.\n");
    pspDebugScreenPrintf("A fixed firmware witness read is experimental.\n");
    pspDebugScreenPrintf("CROSS: test once / CIRCLE: cancel\n");
    if(press()&PSP_CTRL_CIRCLE)goto exit_now;
    SceUID f=sceIoOpen(report,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_EXCL,0666);
    if(f<0){
        pspDebugScreenPrintf("Report exists or cannot be created.\n");
        goto done;
    }
    if(sceIoClose(f)<0)goto done;
    if(!append("schema",1)||!append("devkit_user",sceKernelDevkitVersion())||
       !append("cpu_mhz",scePowerGetCpuClockFrequencyInt())||
       !append("bus_mhz",scePowerGetBusClockFrequencyInt())||
       !append("load_attempt",1))goto done;
    SceKernelLMOption opt={0};
    opt.size=sizeof(opt);
    opt.mpidtext=PSP_MEMORY_PARTITION_KERNEL;
    opt.mpiddata=PSP_MEMORY_PARTITION_KERNEL;
    SceUID id=sceKernelLoadModule(module,0,&opt);
    append("load_rc",id);
    if(id<0)goto done;
    unsigned char arg=(unsigned char)dev;
    int status=-1;
    append("start_attempt",1);
    int rc=sceKernelStartModule(id,1,&arg,&status,NULL);
    append("start_rc",rc);append("start_status",status);
    if(rc>0 && status==0){
        status=-1;
        rc=sceKernelStopModule(id,0,NULL,&status,NULL);
        append("stop_rc",rc);append("stop_status",status);
        if(rc>=0 && status==0){
            rc=sceKernelUnloadModule(id);
            append("unload_rc",rc);
            append("lifecycle_complete",rc>=0);
        }
    }else if(rc<0){
        /* No worker or hardware state exists; a failed start is still
         * not proof of resident-module state. Record, do not retry. */
        append("lifecycle_complete",0);
    }
done:
    pspDebugScreenPrintf("\nCopy both reports to PC. CIRCLE to exit.\n");
    while(!(press()&PSP_CTRL_CIRCLE)){}
exit_now:
    sceKernelExitGame();
    return 0;
}
