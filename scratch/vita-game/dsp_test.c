/* Runs random voices through two builds of src/host/dsp.c and compares everything they write.
 *   for v in old new; clang -O2 -Dskies_dsp_run=run_$v ... -c; clang dsp_test.c old.o new.o */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int16_t s16;
void run_old(const void *); void run_new(const void *);
enum { MEM = 64 << 20, ARAM = 16 << 20, USED = 1 << 20 };
static u8 *mem, *aram, *before, *after;
static s16 heard[2][320];
static int which;
void *OSPhysicalToCached(u32 a) { return mem + a; }
void *ARGetStorageAddress(void) { return aram; }
u32 ARGetSize(void) { return ARAM; }
u32 skies_vi_frames(void) { return 0; }
void skies_log(int level, const char *module, const char *format, ...) { printf("%s: %s\n", module, format); }
void skies_audio_output(const s16 *frames, int count) { memcpy(heard[which], frames, (size_t)count * 4); }
static u32 rnd(void) { static uint64_t s = 88172645463325252ull; s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u32)(s >> 16); }
static void put32(u16 *w, int at, u32 v) { w[at] = (u16)(v >> 16); w[at + 1] = (u16)v; }
int main(int argc, char **argv) {
    const int rounds = argc > 1 ? atoi(argv[1]) : 20000;
    mem = aligned_alloc(1 << 16, MEM); aram = malloc(ARAM); before = malloc(USED); after = malloc(USED);
    memset(mem, 0, MEM);
    for (int i = 0; i < ARAM; i++) aram[i] = (u8)rnd();
    const u32 base = (u32)(uintptr_t)mem;
    clock_t spent[2] = {0, 0};
    for (int round = 0; round < rounds; round++) {
        const int voices = 1 + rnd() % 24;
        for (int v = 0; v < voices; v++) {
            u16 *w = (u16 *)(mem + 0x10000 + v * 0x100), *patch = (u16 *)(mem + 0x20000 + v * 0x80);
            for (int i = 0; i < 0xBC / 2; i++) w[i] = (u16)rnd();
            put32(w, 0, v + 1 < voices ? base + 0x10000 + (v + 1) * 0x100 : 0);
            w[4] = rnd() % 3; w[5] = rnd() % 4; w[6] = rnd() % 32; w[7] = rnd() % 8 != 0; w[8] = rnd() % 2;
            for (int i = 0; i < 18; i++) if (rnd() % 3 == 0) w[9 + i] = 0;
            for (int i = 0; i < 5; i++) w[0x44 / 2 + i] = rnd() % 4 == 0 ? rnd() % 4 : 0;
            put32(w, 0x4E / 2, base + 0x20000 + v * 0x80);
            for (int i = 0; i < 32; i++) { patch[i * 2] = 7 + rnd() % 80; patch[i * 2 + 1] = (u16)rnd(); if (patch[i*2] >= 0x22 && patch[i*2] < 0x29) patch[i*2] = 10; if (patch[i*2] >= 0x37 && patch[i*2] < 0x3F) patch[i*2] = 0x32; if (patch[i*2]>=0x53 && patch[i*2]<0x55) patch[i*2] = 12; }
            w[0x6E / 2] = rnd() % 2;
            static const u16 kinds[] = {0x00, 0x00, 0x00, 0x0A, 0x0A, 0x19, 0x05, 0x2A, 0x02, 0x08};
            w[0x70 / 2] = kinds[rnd() % 10];
            const u32 length = rnd() % 5 == 0 ? rnd() % 200 : rnd() % 100000, start = (rnd() % (rnd() % 20 == 0 ? ARAM * 2 : 7000000)) & ~15u;
            put32(w, 0x72 / 2, start + 2); put32(w, 0x76 / 2, start + 2 + length); put32(w, 0x7A / 2, start + 2 + (length ? rnd() % (length + (rnd() % 9 == 0) * 8) : 0));
            if (w[0x70 / 2] == 0) { if ((w[0x7A/2+1] & 15) < 2) w[0x7A/2+1] += 2; }
            put32(w, 0xA6 / 2, rnd() % 6 == 0 ? rnd() % 0x80000 : rnd() % 0x20000);
        }
        for (u32 i = 0x30000; i < 0x38000; i += 4) *(u32 *)(mem + i) = rnd() % 200001 - 100000;
        u16 *l = (u16 *)(mem + 0x1000), *start = l;
        *l++ = 0; put32(l, 0, base + 0x30000); l += 2;
        *l++ = 2; put32(l, 0, base + 0x10000); l += 2;
        *l++ = 3;
        *l++ = 1; put32(l, 0, base + 0x31000); l[2] = (u16)rnd(); l[3] = (u16)rnd(); l[4] = (u16)rnd(); l += 5;
        *l++ = 4; put32(l, 0, base + 0x40000); put32(l, 2, base + 0x33000); l += 4;
        *l++ = 5; put32(l, 0, base + 0x41000); put32(l, 2, base + 0x34000); l += 4;
        *l++ = 6; put32(l, 0, base + 0x42000); l += 2;
        *l++ = 14; put32(l, 0, base + 0x43000); put32(l, 2, 0); l += 4;
        *l++ = 15;
        memcpy(before, mem, USED);
        clock_t t = clock(); which = 0; run_old(start); spent[0] += clock() - t;
        memcpy(after, mem, USED); memcpy(mem, before, USED);
        t = clock(); which = 1; run_new(start); spent[1] += clock() - t;
        if (memcmp(after, mem, USED) != 0 || memcmp(heard[0], heard[1], sizeof(heard[0])) != 0) {
            u32 at = 0;
            while (at < USED && after[at] == mem[at]) at++;
            printf("round %d differs, first at 0x%X (a voice's words start at 0x10000, 0x100 each)\n", round, at);
            return 1;
        }
    }
    printf("%d rounds the same; %.0f and %.0f ms\n", rounds, spent[0] * 1e3 / CLOCKS_PER_SEC, spent[1] * 1e3 / CLOCKS_PER_SEC);
    return 0;
}
