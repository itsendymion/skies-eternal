/* The audio benchmark on the Vita, run from the probe (probe/main.c). Reads the song
 * name, length and CPU clock from ux0:data/skies-phase0/song.txt ("m0430 60 444" by
 * default), plays it from ux0:data/skies-phase0/sound/, and writes the output to
 * ux0:data/skies-phase0/<song>-vita.wav for comparison with the Mac's. */
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <stdio.h>
#include <string.h>

typedef struct { double total_us, dsp_us, worst_frame_us; unsigned int frames, output_frames; } BenchResult;
int bench_song(const char *, const char *, int, unsigned int, const char *, BenchResult *, void (*)(const char *, ...));
void bench_report(const char *, const BenchResult *, void (*)(const char *, ...));

unsigned long long bench_now_us(void) { return sceKernelGetProcessTimeWide(); }

int audio_bench_run(void (*log)(const char *fmt, ...)) {
    char song[32] = "m0430";
    int seconds = 60, mhz = 444, variant = 0;
    FILE *f = fopen("ux0:data/skies-phase0/song.txt", "r");
    if (f) {
        fscanf(f, "%31s %d %d %d", song, &seconds, &mhz, &variant);
        fclose(f);
    }
    scePowerSetArmClockFrequency(mhz);
    log("\n[audio] %s, %d s, CPU %d MHz (asked %d)\n", song, seconds, scePowerGetArmClockFrequency(), mhz);
    char wav[128];
    snprintf(wav, sizeof wav, "ux0:data/skies-phase0/%s-vita.wav", song);
    BenchResult r;
    unsigned long long t0 = bench_now_us();
    if (bench_song("ux0:data/skies-phase0/sound", song, variant, (unsigned)seconds * 200, wav, &r, log) != 0) {
        log("[audio] FAILED to start; copy %s.info and %s.samp into ux0:data/skies-phase0/sound/\n", song, song);
        return -1;
    }
    log("[audio] wall time %.1f s\n", (bench_now_us() - t0) / 1e6);
    bench_report(song, &r, log);
    return 0;
}
