/*
 * MusyX's reverb-HI and chorus aux effects on the host (overrides fn_802856C4,
 * fn_8028566C, fn_80285610, fn_80285704, fn_80286CC0, fn_80286A04 and
 * fn_80286EC0).
 *
 * The sound manager keeps one struct per effect in its retail block: reverb HI at
 * reverb_hi_aux (0x1E0 bytes: the 0x1C4-byte ReverbHiWork, tempDisableFX at +0x1C4,
 * six f32 parameters at +0x1C8..+0x1DC) and chorus at chorus_aux (0x9C bytes: the
 * 0x90-byte ChorusWork, then base_delay, variation and period at +0x90..+0x98).
 * audio_system_start writes the parameters at those offsets, and sound_effect_play and
 * sound_manager_update reapply the reverb's through fn_8028566C. Both work areas hold
 * pointers, so on a 64-bit host they outgrow their slots and overlap
 * the parameters (ReverbHiWork is 0x2B8 bytes).
 *
 * The retail structs keep their layout, and each effect's work area lives in host
 * storage of its own, keyed by the retail struct's address. The effect units take
 * the retail struct, as MusyX and the sound manager pass it, and hand the host work
 * area to the kernels (fn_80285728, fn_80285C34, fn_802864E4, fn_802865C4), which
 * compile unchanged. The types below are the decomp's, at host width.
 */

#ifndef SKIES_MUSYX_AUX_H
#define SKIES_MUSYX_AUX_H

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;

/* Reverb HI (src/matching/fn_80285728.c) */

typedef struct DelayLine {
    s32 inPoint;
    s32 outPoint;
    s32 length;
    float *inputs;
    float lastOutput;
} DelayLine;

typedef struct ReverbHiWork {
    DelayLine AP[9];
    DelayLine C[9];
    float allPassCoeff;
    float combCoef[9];
    float lpLastout[3];
    float level;
    float damping;
    s32 preDelayTime;
    float crosstalk;
    float *preDelayLine[3];
    float *preDelayPtr[3];
} ReverbHiWork;

/* Chorus (src/matching/fn_80286CC0.c) */

typedef struct ChorusSource {
    s32 *destination;
    s32 *sample_base;
    s32 *history;
    u32 position_low;
    u32 position_high;
    u32 pitch_low;
    u32 pitch_high;
    u32 trigger;
    u32 target;
} ChorusSource;

typedef struct ChorusWork {
    s32 *last_left[3];
    s32 *last_right[3];
    s32 *last_surround[3];
    u8 current_last;
    s32 old_left[4];
    s32 old_right[4];
    s32 old_surround[4];
    u32 current_position_low;
    u32 current_position_high;
    s32 pitch_offset;
    u32 pitch_offset_period_count;
    u32 pitch_offset_period;
    ChorusSource source;
} ChorusWork;

/* The host chorus object: its work area and a copy of the retail parameters. */
typedef struct Chorus {
    ChorusWork work;
    u32 base_delay;
    u32 variation;
    u32 period;
} Chorus;

/* The host work area of the effect whose retail struct is at `aux`: `size` zeroed
 * bytes on the first call, the same storage on later calls until it is released
 * (src/host/audio.c). */
extern void *skies_musyx_aux_work(const void *aux, unsigned int size);
extern void skies_musyx_aux_release(const void *aux);

#endif
