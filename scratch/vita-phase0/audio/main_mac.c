#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct { double total_us, dsp_us, worst_frame_us; unsigned int frames, output_frames; } BenchResult;
int bench_song(const char *, const char *, int, unsigned int, const char *, BenchResult *, void (*)(const char *, ...));
void bench_report(const char *, const BenchResult *, void (*)(const char *, ...));

unsigned long long bench_now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000ull + ts.tv_nsec / 1000;
}

static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

extern void (*bench_pace_hook)(unsigned int frame);
static unsigned long long pace_start;
static void pace(unsigned int frame) {
    unsigned long long due = pace_start + (frame + 1ull) * 5000ull, now = bench_now_us();
    if (due > now) {
        struct timespec ts = {0, (long)(due - now) * 1000};
        nanosleep(&ts, NULL);
    }
}

int main(int argc, char **argv) {
    if (getenv("BENCH_PACE")) {
        bench_pace_hook = pace;
        pace_start = bench_now_us();
    }
    if (argc < 3) {
        fprintf(stderr, "usage: %s SOUND_DIR NAME [variant] [seconds] [out.wav]\n", argv[0]);
        return 2;
    }
    int variant = argc > 3 ? atoi(argv[3]) : 0;
    unsigned int frames = (argc > 4 ? atoi(argv[4]) : 60) * 200;
    BenchResult r;
    if (bench_song(argv[1], argv[2], variant, frames, argc > 5 ? argv[5] : NULL, &r, say) != 0) return 1;
    bench_report(argv[2], &r, say);
    return 0;
}
