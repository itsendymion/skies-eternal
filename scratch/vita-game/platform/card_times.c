/* How long the card takes: now and then one call on it lasts a second or more. Each that takes over a tenth of one is
 * kept here and said by the thread that writes the messages (main_vita.c), since the messages go to the card too. */
#include "vita_game.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdatomic.h>
#include <stdio.h>

static struct { const char *what; unsigned bytes, ms, at; int thread; } slow[32];
static atomic_uint slow_count;
static unsigned said;

static void took(const char *what, unsigned bytes, unsigned start) {
    const unsigned now = sceKernelGetProcessTimeLow();
    if (now - start > 100000) {
        const unsigned i = atomic_fetch_add(&slow_count, 1) % 32;
        slow[i].what = what, slow[i].bytes = bytes, slow[i].ms = (now - start) / 1000, slow[i].at = now / 1000;
        slow[i].thread = sceKernelGetThreadId();
    }
}
void vita_say_slow_card(void) {
    for (; said != atomic_load(&slow_count); said++) {
        SceKernelThreadInfo info = {.size = sizeof(info)};
        sceKernelGetThreadInfo(slow[said % 32].thread, &info);
        fprintf(stderr, "card: %s of %u bytes took %u ms, until %u ms, for %s\n", slow[said % 32].what, slow[said % 32].bytes,
                slow[said % 32].ms, slow[said % 32].at, info.name);
    }
}

#define TIMED(result, name, bytes, parameters, arguments) \
    result __real_##name parameters;                      \
    result __wrap_##name parameters {                     \
        const unsigned start = sceKernelGetProcessTimeLow(); \
        const result done = __real_##name arguments;      \
        took(#name, (unsigned)(bytes), start);            \
        return done;                                      \
    }
TIMED(SceUID, sceIoOpen, 0, (const char *file, int flags, SceMode mode), (file, flags, mode))
TIMED(int, sceIoClose, 0, (SceUID fd), (fd))
TIMED(SceSSize, sceIoRead, size, (SceUID fd, void *data, SceSize size), (fd, data, size))
TIMED(int, sceIoPread, size, (SceUID fd, void *data, SceSize size, SceOff offset), (fd, data, size, offset))
TIMED(SceSSize, sceIoWrite, size, (SceUID fd, const void *data, SceSize size), (fd, data, size))
TIMED(int, sceIoPwrite, size, (SceUID fd, const void *data, SceSize size, SceOff offset), (fd, data, size, offset))
TIMED(int, sceIoGetstat, 0, (const char *file, SceIoStat *stat), (file, stat))
TIMED(int, sceIoSyncByFd, 0, (SceUID fd, int flag), (fd, flag))
