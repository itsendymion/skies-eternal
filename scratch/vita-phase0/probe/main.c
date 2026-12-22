/* Phase 0 probe: hello world, a clang-built object, card read speed, and (later) the
 * audio benchmark. Results go to the screen and to ux0:data/skies-phase0/results.txt. */
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/ctrl.h>
#include <psp2/power.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <malloc.h>
#include "debugScreen.h"

#define OUT_DIR "ux0:data/skies-phase0"

/* clang side */
int clang_enum_size(void);
int clang_struct_size(void);
double clang_mix(float a, double b, int64_t c);
int clang_format(char *out, size_t size);
int audio_bench_run(void (*log)(const char *fmt, ...));

int _newlib_heap_size_user = 128 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 1024 * 1024;

static FILE *results;

static void say(const char *fmt, ...) {
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    psvDebugScreenPrintf("%s", line);
    if (results) { fputs(line, results); fflush(results); }
}

static uint64_t now_us(void) { return sceKernelGetProcessTimeWide(); }

static void clang_checks(void) {
    char buf[64];
    int e = clang_enum_size(), s = clang_struct_size();
    double m = clang_mix(1.0f, 2.0, 9);
    int n = clang_format(buf, sizeof buf);
    int ok = e == 4 && s == 8 && m == 8.5 && n > 0 && strcmp(buf, "sqrtf(2)=1.414214") == 0;
    say("[clang] enum %d bytes, struct %d bytes, mix %.3f, \"%s\": %s\n", e, s, m, buf, ok ? "PASS" : "FAIL");
}

/* --- card read speed ----------------------------------------------------- */

static const char *find_big_file(char *path, size_t size, SceOff *length) {
    static const char *dirs[] = {"ux0:data/skies", "ux0:data/skies-phase0", "ux0:data"};
    SceOff best = 0;
    path[0] = 0;
    for (unsigned d = 0; d < sizeof dirs / sizeof dirs[0]; d++) {
        SceUID dir = sceIoDopen(dirs[d]);
        if (dir < 0) continue;
        SceIoDirent ent;
        while (sceIoDread(dir, &ent) > 0) {
            if (SCE_S_ISDIR(ent.d_stat.st_mode)) continue;
            if (ent.d_stat.st_size > best && ent.d_stat.st_size >= 64 * 1024 * 1024) {
                best = ent.d_stat.st_size;
                snprintf(path, size, "%s/%s", dirs[d], ent.d_name);
            }
        }
        sceIoDclose(dir);
    }
    *length = best;
    return path[0] ? path : NULL;
}

static void make_test_file(const char *path, SceOff length) {
    const size_t chunk = 1 << 20;
    uint8_t *buf = malloc(chunk);
    for (size_t i = 0; i < chunk; i++) buf[i] = (uint8_t)(i * 31 + 7);
    say("[card] writing a %lld MB test file...\n", (long long)(length >> 20));
    uint64_t t0 = now_us();
    SceUID fd = sceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    for (SceOff done = 0; done < length; done += chunk) sceIoWrite(fd, buf, chunk);
    sceIoClose(fd);
    double s = (now_us() - t0) / 1e6;
    say("[card] write: %.1f MB/s\n", (length >> 20) / s);
    free(buf);
}

static void card_read_speed(void) {
    char path[256];
    SceOff length;
    if (!find_big_file(path, sizeof path, &length)) {
        snprintf(path, sizeof path, OUT_DIR "/readtest.bin");
        length = 256ll << 20;
        make_test_file(path, length);
    }
    say("[card] reading %s (%lld MB)\n", path, (long long)(length >> 20));
    const size_t chunk = 1 << 20;
    uint8_t *buf = memalign(64, chunk);
    uint32_t sum = 0;

    /* Sequential, 1 MB reads through sceIo: up to 512 MB. */
    SceOff limit = length < (512ll << 20) ? length : (512ll << 20);
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    uint64_t t0 = now_us();
    for (SceOff done = 0; done < limit; done += chunk) {
        int got = sceIoRead(fd, buf, chunk);
        if (got <= 0) break;
        sum += buf[got - 1];
    }
    double s = (now_us() - t0) / 1e6;
    say("[card] sequential 1 MB reads (sceIo): %.1f MB/s over %lld MB\n", (limit >> 20) / s, (long long)(limit >> 20));

    /* Random 32 KB reads (a disc sector group), 1000 of them, across the file. */
    uint32_t seed = 12345;
    t0 = now_us();
    for (int i = 0; i < 1000; i++) {
        seed = seed * 1664525u + 1013904223u;
        SceOff at = ((SceOff)(seed >> 8) * 32768) % (length - 32768);
        sceIoLseek(fd, at & ~(SceOff)2047, SCE_SEEK_SET);
        sceIoRead(fd, buf, 32768);
        sum += buf[0];
    }
    s = (now_us() - t0) / 1e6;
    say("[card] random 32 KB reads: %.2f ms each, %.1f MB/s\n", s, 1000 * 32768.0 / (1 << 20) / s);
    sceIoClose(fd);

    /* The same sequential read through newlib's stdio, as the port's code would. */
    FILE *f = fopen(path, "rb");
    if (f) {
        SceOff part = limit < (128ll << 20) ? limit : (128ll << 20);
        t0 = now_us();
        for (SceOff done = 0; done < part; done += chunk) {
            size_t got = fread(buf, 1, chunk, f);
            if (got == 0) break;
            sum += buf[got - 1];
        }
        s = (now_us() - t0) / 1e6;
        say("[card] sequential 1 MB reads (stdio): %.1f MB/s over %lld MB\n", (part >> 20) / s, (long long)(part >> 20));
        fclose(f);
    }
    say("[card] (checksum %u)\n", sum);
    free(buf);
}

int main(void) {
    psvDebugScreenInit();
    sceIoMkdir(OUT_DIR, 0777);
    results = fopen(OUT_DIR "/results.txt", "w");
    say("Skies Eternal, Vita phase 0 probe\n\n");
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    say("CPU %d MHz, bus %d MHz\n", scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency());

    clang_checks();
    card_read_speed();
#ifdef WITH_AUDIO_BENCH
    audio_bench_run(say);
#endif
    say("\nDone. Results are in " OUT_DIR "/results.txt\nPress START to exit.\n");
    if (results) fclose(results);
    SceCtrlData pad;
    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons & SCE_CTRL_START) break;
        sceKernelDelayThread(16 * 1000);
    }
    sceKernelExitProcess(0);
    return 0;
}

/* vita-elf-create puts the module's import/export tables (about 1.4 KB) after the
 * text segment, and the data segment starts at the next 64 KB boundary. When the
 * text ends within that much of the boundary it fails ("segment 1 overlaps"); this
 * pad moves the end past it. Re-check the gap if the probe grows. */
__attribute__((used)) static const char vita_segment_pad[0x800] = {1};
