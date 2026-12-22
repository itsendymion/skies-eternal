/* cpubench on the Vita: runs the float micro-benchmark with fmaf as the library call and
 * as a plain multiply-add, at 444 MHz, to the screen and ux0:data/skies-phase0/cpubench.txt. */
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <stdio.h>
#include "debugScreen.h"

unsigned long long bench_now_us(void) { return sceKernelGetProcessTimeWide(); }
void cpubench_run(void (*print)(const char *));
void cpubench_run_nofma(void (*print)(const char *));

static FILE *out;
static void print(const char *line) {
    psvDebugScreenPrintf("%s\n", line);
    if (out) { fprintf(out, "%s\n", line); fflush(out); }
}

int main(void) {
    char line[96];
    psvDebugScreenInit();
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    sceIoMkdir("ux0:data/skies-phase0", 0777);
    out = fopen("ux0:data/skies-phase0/cpubench.txt", "w");
    snprintf(line, sizeof line, "Skies Eternal cpubench, CPU %d MHz", scePowerGetArmClockFrequency());
    print(line);
    print("[fmaf as the library call, as the port compiles it]");
    cpubench_run(print);
    print("[fmaf as a plain multiply-add]");
    cpubench_run_nofma(print);
    print("Done. Press START to exit.");
    if (out) fclose(out);
    SceCtrlData pad;
    do { sceCtrlPeekBufferPositive(0, &pad, 1); sceKernelDelayThread(50000); } while (!(pad.buttons & SCE_CTRL_START));
    sceKernelExitProcess(0);
    return 0;
}
