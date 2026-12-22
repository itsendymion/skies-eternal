/*
 * The audio benchmark: plays one song bank from the disc's /sound folder through the
 * port's MusyX (src/musyx) and host DSP (src/host/dsp.c), set up as
 * audio_system_start and the sound manager do (src/engine/sound), and times each
 * 5 ms sound frame. A game tick (1/30 s) holds 1001/150 sound frames, about 6.67.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef int s32;

void bench_hw_init(void);
void *bench_alloc(u32 size);
void bench_free(void *block);
void bench_ai_interrupt(void);
extern unsigned long long bench_dsp_us;
unsigned long long bench_now_us(void);
void skies_musyx_bank_to_host(void *file, unsigned int length);

/* MusyX (src/musyx) and the game's sound start (src/engine/sound/audio_system.c). */
typedef struct { void *(*first)(u32 size); void (*second)(void *block); } HookPair;
extern void fn_802843E8(HookPair *pair);                                   /* sndSetHooks */
extern s32 fn_8028134C(u32, u32, u32, u32, u32, u32);                      /* sndInit */
extern void fn_80285610(void);                                             /* reverb HI callback */
extern void fn_802856C4(void *reverb);                                     /* reverb HI prepare */
extern void fn_80286A04(void);                                             /* chorus callback */
extern s32 fn_80286CC0(void *chorus);                                      /* chorus prepare */
extern void fn_8026DFA4(u8 studio, void *aux_a, void *user_a, u8 midi_a, unsigned int sequence_a, void *aux_b,
                        void *user_b, u8 midi_b, unsigned int sequence_b);  /* sndSetAuxProcessingCallback */
extern void fn_8026DE58(u32, u32, u32);                                    /* sndVolume */
extern void fn_8027B758(void *project, u32 group, void *samples, void *sdir, void *pool); /* sndPushGroup */
extern int fn_8028566C(void *reverb);                                      /* reverb HI update */
extern u32 fn_8027BF0C(u16 group, u16 song, u8 *arrangement, s32 first, s32 second); /* sndSeqPlayEx */
extern void fn_8026DCE4(int volume, int time, u32 sequence_id, int mode);  /* sndSeqVolume */
extern u32 fn_8026DC44(u32 sequence_id); /* sndSeqGetValid, checked below by name only */

typedef struct {
    u8 pad_000[0x1C4];
    u8 enabled_1C4;
    u8 pad_1C5[3];
    float value_1C8, value_1CC, value_1D0, value_1D4, value_1D8, value_1DC;
} Reverb;
typedef struct { u8 pad_00[0x90]; s32 value_90, value_94, value_98; } Chorus;
static _Alignas(16) Reverb reverb_hi_aux;
static _Alignas(16) Chorus chorus_aux;

/* Output: every frame the host DSP makes (skies_audio_output). */
static short *out_samples;
static unsigned int out_frames, out_capacity;
void (*bench_output_hook)(const short *samples, unsigned int frames);
/* Called after each frame when set: the Mac driver's --pace sleeps here so frames come
 * every 5 ms of real time, as in the game. */
void (*bench_pace_hook)(unsigned int frame);

void skies_audio_output(const short *samples, unsigned int frames) {
    if (out_frames + frames <= out_capacity) {
        memcpy(out_samples + out_frames * 2, samples, frames * 4);
        out_frames += frames;
    }
    if (bench_output_hook) bench_output_hook(samples, frames);
}

static void *load_file(const char *path, u32 *length, int in_mem1) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *length = (u32)ftell(f);
    fseek(f, 0, SEEK_SET);
    void *data = in_mem1 ? bench_alloc(*length) : malloc(*length);
    fread(data, 1, *length, f);
    fclose(f);
    return data;
}

typedef struct {
    double total_us, dsp_us, worst_frame_us;
    unsigned int frames;
    unsigned int output_frames;
} BenchResult;

static int started;

/* Plays `dir/name.info` with its .samp for `frames` sound frames; fills `result`.
 * Writes the output to `wav_path` (16-bit stereo 32 kHz) if it is not NULL. */
int bench_song(const char *dir, const char *name, int variant, unsigned int frames, const char *wav_path,
               BenchResult *result, void (*log)(const char *fmt, ...)) {
    char path[512];
    u32 info_length, samp_length;
    if (started) {
        log("bench: one song per run (MusyX is initialised once)\n");
        return -1;
    }
    started = 1;
    bench_hw_init();
    HookPair hooks = {bench_alloc, bench_free};
    fn_802843E8(&hooks);
    fn_8028134C(0x40, 0x3C, 4, 1, 0, 0x800000);
    reverb_hi_aux.enabled_1C4 = 0;
    reverb_hi_aux.value_1D0 = 3.5f;
    reverb_hi_aux.value_1D8 = 0.0f;
    reverb_hi_aux.value_1D4 = 0.5f;
    reverb_hi_aux.value_1C8 = 0.5f;
    reverb_hi_aux.value_1DC = 0.0f;
    reverb_hi_aux.value_1CC = 0.8f;
    fn_802856C4(&reverb_hi_aux);
    chorus_aux.value_90 = 0xF;
    chorus_aux.value_94 = 0;
    chorus_aux.value_98 = 0x1F4;
    fn_80286CC0(&chorus_aux);
    fn_8026DFA4(0, fn_80285610, &reverb_hi_aux, 0xFF, 0, fn_80286A04, &chorus_aux, 0xFF, 0);
    fn_8026DE58(0x7F, 0, 0xFF);

    snprintf(path, sizeof path, "%s/%s.info", dir, name);
    u8 *info = load_file(path, &info_length, 1);
    snprintf(path, sizeof path, "%s/%s.samp", dir, name);
    u8 *samp = load_file(path, &samp_length, 1);
    if (!info || !samp) {
        log("bench: cannot read %s/%s.info or .samp\n", dir, name);
        return -1;
    }
    /* sound_bank_complete_load (src/engine/sound/track.c) */
    skies_musyx_bank_to_host(info, info_length);
    u8 *pool = info + *(u16 *)(info + 0) * 4;
    u8 *project = info + *(u16 *)(info + 2) * 4;
    u8 *sdir = info + *(u16 *)(info + 4) * 4;
    u16 group = *(u16 *)(project + 4);
    s32 setup = *(s32 *)(project + 0x24);
    u16 song = *(u16 *)(project + setup);
    fn_8027B758(project, group, samp, sdir, pool);
    /* sound_effect_play / sound_manager_update (src/engine/sound/playback.c) */
    fn_8028566C(&reverb_hi_aux);
    u32 offset = (u32) * (u16 *)(info + 6 + variant * 2) << 2;
    if (offset < 0x100) {
        log("bench: %s has no song %d\n", name, variant);
        return -1;
    }
    u32 handle = fn_8027BF0C(group, song + variant, info + offset, 0, 0);
    if (handle == 0xFFFFFFFFu) {
        log("bench: sndSeqPlayEx failed\n");
        return -1;
    }
    fn_8026DCE4(0x7F, 0, handle, 0);
    log("bench: %s (group %u, song %u), %u KB of samples\n", name, group, song + variant, samp_length / 1024);

    out_capacity = frames * 160;
    out_samples = wav_path ? malloc(out_capacity * 4) : NULL;
    if (!out_samples) out_capacity = 0;
    out_frames = 0;
    memset(result, 0, sizeof *result);
    bench_dsp_us = 0;
    for (unsigned int i = 0; i < frames; i++) {
        unsigned long long t0 = bench_now_us();
        bench_ai_interrupt();
        double us = (double)(bench_now_us() - t0);
        result->total_us += us;
        if (us > result->worst_frame_us) result->worst_frame_us = us;
        if (bench_pace_hook) bench_pace_hook(i);
    }
    result->dsp_us = (double)bench_dsp_us;
    result->frames = frames;
    result->output_frames = out_frames;
    if (wav_path && out_samples) {
        FILE *w = fopen(wav_path, "wb");
        if (w) {
            u32 data = out_frames * 4;
            u32 hdr[11] = {0x46464952, 36 + data, 0x45564157, 0x20746D66, 16, 0x00020001, 32000, 128000, 0x00100004,
                           0x61746164, data};
            fwrite(hdr, 4, 11, w);
            fwrite(out_samples, 4, out_frames, w);
            fclose(w);
        }
    }
    return 0;
}

void bench_report(const char *name, const BenchResult *r, void (*log)(const char *fmt, ...)) {
    double per_frame = r->total_us / r->frames;
    double per_tick = per_frame * 1001.0 / 150.0 / 1000.0;
    double dsp_tick = r->dsp_us / r->frames * 1001.0 / 150.0 / 1000.0;
    log("%s: %u frames (%.1f s of sound), %u samples out\n", name, r->frames, r->frames * 0.005, r->output_frames);
    log("  per 5 ms frame: %.1f us (worst %.0f us)\n", per_frame, r->worst_frame_us);
    log("  per 1/30 s tick: %.3f ms total, of which host DSP %.3f ms, MusyX %.3f ms\n", per_tick, dsp_tick,
        per_tick - dsp_tick);
    log("  share of one core in real time: %.1f%%\n", per_frame / 50.0);
}
