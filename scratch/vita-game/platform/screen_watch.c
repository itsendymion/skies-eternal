/* `env VITA_FLASHES=1`: looks at what the screen shows, 240 pixels of each picture, and says in errors.txt
 * which one differs from both its neighbours while those are alike: a flash of a single picture. It reads the
 * picture being shown and waits for nothing, so it leaves the game's and the GPU's timing as they are. */
#include <psp2/display.h>
#include <psp2/kernel/threadmgr.h>
#include <stdio.h>
#include <stdlib.h>

_Atomic unsigned vita_picture_number; /* stream_vita.c */

static int watch(SceSize size, void *arguments) {
    int before[3] = {0}, last[3] = {0}, now[3], i, seen = 0;
    unsigned number = 0;
    const void *base = NULL;
    (void)size, (void)arguments;
    for (;;) {
        SceDisplayFrameBuf shown = {sizeof(shown)};
        sceKernelDelayThread(3000);
        if (sceDisplayGetFrameBuf(&shown, SCE_DISPLAY_SETBUF_NEXTFRAME) < 0 || shown.base == NULL || shown.base == base) {
            continue;
        }
        base = shown.base;
        now[0] = now[1] = now[2] = 0;
        for (i = 0; i < 240; i++) {
            const unsigned pixel = ((const volatile unsigned *)base)[(unsigned)(18 + i / 20 * 45) * shown.pitch + (unsigned)(24 + i % 20 * 48)];
            now[0] += (int)(pixel & 255), now[1] += (int)(pixel >> 8 & 255), now[2] += (int)(pixel >> 16 & 255);
        }
        for (i = 0; i < 3; i++) {
            now[i] /= 240;
        }
        if (seen > 2) {
            int away = 0, alike = 1;
            for (i = 0; i < 3; i++) {
                away |= abs(last[i] - before[i]) > 30 && abs(last[i] - now[i]) > 30;
                alike &= abs(before[i] - now[i]) < 10;
            }
            if (away && alike) {
                fprintf(stderr, "FLASH about frame %u: %d %d %d between %d %d %d and %d %d %d\n", number, last[0], last[1], last[2],
                        before[0], before[1], before[2], now[0], now[1], now[2]);
            }
        }
        for (i = 0; i < 3; i++) {
            before[i] = last[i], last[i] = now[i];
        }
        number = vita_picture_number;
        if (++seen % 1000 == 0) {
            fprintf(stderr, "flashes: %d pictures looked at, the last %d %d %d\n", seen, now[0], now[1], now[2]);
        }
    }
}

void vita_screen_watch_start(void) {
    if (getenv("VITA_FLASHES") != NULL) {
        sceKernelStartThread(sceKernelCreateThread("flashes", watch, 64, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), 0, NULL);
    }
}
