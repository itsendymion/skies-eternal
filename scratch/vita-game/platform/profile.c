/* A sampling profiler for a build with VITA_PROFILE=1 (-finstrument-functions): each game-thread
 * function keeps its place on a shadow stack, and a thread on another core notes that stack every
 * 0.4 ms. `env VITA_PROFILE=FROM:TO` names the frames; profile.py reads profile.txt.
 * `env VITA_COUNTS=1` counts every function's calls as well, which distorts the times.
 * `env VITA_PROFILE_READER=1` follows core 1's thread, the stream's reader, instead of the game's;
 * `env VITA_PROFILE_BOTH=1` follows the reader for as many frames again after the game's, into profile-reader.txt. */
#include "vita_game.h"
#include <psp2/kernel/threadmgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PLAIN __attribute__((no_instrument_function))
enum { DEEP = 256, SLOTS = 8192 };
static void *volatile stack[DEEP];
static volatile unsigned depth;
static char *low, *high; /* the game thread's own stack */
static volatile int on;
static int from = -1, to = -1;
static struct Slot { void *function; unsigned self, under, calls, made; } slots[SLOTS];
static unsigned samples, lost;
static int counting;
PLAIN static struct Slot *slot_of(void *function);

PLAIN void __cyg_profile_func_enter(void *function, void *site) {
    char here;
    (void)site;
    if (&here > low && &here < high) {
        const unsigned d = depth;
        if (d < DEEP) {
            stack[d] = function;
        }
        depth = d + 1;
        if (counting && on) {
            slot_of(function)->calls++;
            if (d != 0 && d <= DEEP) {
                slot_of(stack[d - 1])->made++;
            }
        }
    }
}
PLAIN void __cyg_profile_func_exit(void *function, void *site) {
    char here;
    (void)function, (void)site;
    if (&here > low && &here < high && depth != 0) {
        depth--;
    }
}
PLAIN static struct Slot *slot_of(void *function) {
    unsigned at = ((unsigned)function >> 1) * 2654435761u >> 19;
    for (;; at = (at + 1) % SLOTS) {
        if (slots[at].function == function || slots[at].function == NULL) {
            slots[at].function = function;
            return &slots[at];
        }
    }
}
PLAIN static int sample(SceSize size, void *arguments) {
    (void)size, (void)arguments;
    for (;;) {
        sceKernelDelayThread(on ? 400 : 20000);
        unsigned d = depth;
        if (!on || d == 0) {
            continue;
        }
        if (d > DEEP) {
            lost++;
            d = DEEP;
        }
        samples++;
        slot_of(stack[d - 1])->self++;
        for (unsigned i = 0; i < d; i++) {
            unsigned k = i + 1;
            while (k < d && stack[k] != stack[i]) {
                k++;
            }
            if (k == d) { /* once a sample, however often it calls itself */
                slot_of(stack[i])->under++;
            }
        }
    }
    return 0;
}
static SceUID followed, reader; /* the reader's thread, once it has shown a frame */
PLAIN void vita_profile_reader(void) { /* stream_vita.c, on the reader's thread */
    if (followed == 0) {
        reader = sceKernelGetThreadId();
        followed = getenv("VITA_PROFILE_READER") != NULL ? sceKernelGetThreadId() : -1;
    }
}
PLAIN void vita_profile_frame(unsigned frame) {
    if (from < 0 && frame > 100) {
        const char *range = getenv("VITA_PROFILE");
        from = to = 0;
        counting = getenv("VITA_COUNTS") != NULL;
        if (range != NULL && sscanf(range, "%d:%d", &from, &to) == 2) {
            SceKernelThreadInfo info = {.size = sizeof(info)};
            sceKernelGetThreadInfo(followed > 0 ? followed : sceKernelGetThreadId(), &info);
            low = info.stack, high = low + info.stackSize;
            sceKernelStartThread(sceKernelCreateThread("profile", sample, 64, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), 0, NULL);
        }
    }
    if (to > 0) {
        on = (int)frame >= from && (int)frame < to;
        if ((int)frame == to) {
            static int second;
            FILE *f = fopen(second ? "ux0:/data/skies-game/profile-reader.txt" : "ux0:/data/skies-game/profile.txt", "w");
            fprintf(f, "%u samples %u lost %d frames %p vita_profile_frame\n", samples, lost, to - from, (void *)vita_profile_frame);
            for (unsigned i = 0; i < SLOTS; i++) {
                if (slots[i].function != NULL) {
                    fprintf(f, "%p %u %u %u %u\n", slots[i].function, slots[i].self, slots[i].under, slots[i].calls, slots[i].made);
                }
            }
            fclose(f);
            if (!second && getenv("VITA_PROFILE_BOTH") != NULL && followed <= 0 && reader > 0) {
                SceKernelThreadInfo info = {.size = sizeof(info)};
                const int frames = to - from;
                sceKernelGetThreadInfo(reader, &info);
                low = high = NULL;
                second = 1, samples = lost = depth = 0;
                memset(slots, 0, sizeof(slots));
                low = info.stack, high = low + info.stackSize;
                from = to + 5, to = from + frames;
            }
        }
    }
}
