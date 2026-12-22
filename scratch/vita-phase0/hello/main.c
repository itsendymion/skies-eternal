/* Phase 0, step 1: hello world on the Vita. */
#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <stdio.h>
#include <psp2/io/stat.h>
#include "debugScreen.h"

#define printf psvDebugScreenPrintf

int main(void) {
    sceIoMkdir("ux0:data/skies-phase0", 0777);
    FILE *f = fopen("ux0:data/skies-phase0/hello.txt", "w");
    if (f) { fputs("hello ran\n", f); fclose(f); }
    psvDebugScreenInit();
    printf("Skies Eternal, Vita phase 0: hello world\n\n");
    printf("Built with VitaSDK on the Mac.\n");
    printf("Press START to exit.\n");
    SceCtrlData pad;
    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons & SCE_CTRL_START) break;
        sceKernelDelayThread(16 * 1000);
    }
    sceKernelExitProcess(0);
    return 0;
}
