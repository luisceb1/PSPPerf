/* SPDX-License-Identifier: MIT */
#include <pspkernel.h>
#include <pspsysmem_kernel.h>
#include <pspiofilemgr.h>
#include "me_qual.h"

PSP_MODULE_INFO("PSPPerfMEQualK", PSP_MODULE_KERNEL, 0, 1);
PSP_NO_CREATE_MAIN_THREAD();

/* Only these two diagnostic destinations are allowed. No export of
 * arbitrary reads, writes or kernel call facilities. */
static const char *report_path(unsigned dev) {
    return dev==0?"ms0:/PSP/GAME/PSPPerfMEQual/MEQUAL-K.TXT":
                  "ef0:/PSP/GAME/PSPPerfMEQual/MEQUAL-K.TXT";
}
static int hex_line(SceUID fd,const char *key,uint32_t value) {
    static const char digits[]="0123456789abcdef";
    char line[64];unsigned n=0;
    while(*key && n<48)line[n++]=*key++;
    line[n++]='=';
    for(int i=28;i>=0;i-=4)line[n++]=digits[(value>>i)&15u];
    line[n++]='\n';
    return sceIoWrite(fd,line,n)==(int)n;
}
int module_start(SceSize args,void *argp) {
    if(args!=1 || !argp || *(const unsigned char *)argp>1u)return 1;
    const char *path=report_path(*(const unsigned char *)argp);
    SceUID fd=sceIoOpen(path,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_EXCL,0666);
    if(fd<0)return 1;
    int model=sceKernelGetModel();
    uint32_t fw=(uint32_t)sceKernelDevkitVersion();
    int admitted=me_qual_can_read(model,fw);
    int ok=hex_line(fd,"model",(uint32_t)model) &&
           hex_line(fd,"devkit",fw) &&
           hex_line(fd,"witness_attempt",(uint32_t)admitted);
    if(sceIoClose(fd)<0 || !ok)return 1;
    if(!admitted)return 0;
    /* Single fixed read, following the upstream mapper's observation.
     * This is not a full image hash. Even on this model/firmware the
     * mapping has not been verified on physical hardware. */
    uint32_t word=*(volatile const uint32_t *)(uintptr_t)UINT32_C(0x88300018);
    fd=sceIoOpen(path,PSP_O_WRONLY|PSP_O_APPEND,0666);
    if(fd<0)return 1;
    ok=hex_line(fd,"witness",word) &&
       hex_line(fd,"witness_class",me_qual_witness_class(word)) &&
       hex_line(fd,"read_complete",1);
    if(sceIoClose(fd)<0 || !ok)return 1;
    return 0;
}
int module_stop(SceSize args,void *argp) {
    (void)args;(void)argp;return 0;
}
