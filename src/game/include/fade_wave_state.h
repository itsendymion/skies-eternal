/*
 * FadeWaveState: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FADE_WAVE_STATE_H
#define SKIES_FADE_WAVE_STATE_H

typedef struct FadeWaveState {
    unsigned short mode;
    unsigned short mode_02;
    float start;
    float end;
    float end_0C;
    int value_10;
    int step;
    int value_18;
    float start_1C;
    float end_20;
    unsigned char pad_24[0x8];
    int step_2C;
    int value_30;
} FadeWaveState;

_Static_assert(__builtin_offsetof(FadeWaveState, mode) == 0x0, "FadeWaveState +0x0");
_Static_assert(__builtin_offsetof(FadeWaveState, mode_02) == 0x2, "FadeWaveState +0x2");
_Static_assert(__builtin_offsetof(FadeWaveState, start) == 0x4, "FadeWaveState +0x4");
_Static_assert(__builtin_offsetof(FadeWaveState, end) == 0x8, "FadeWaveState +0x8");
_Static_assert(__builtin_offsetof(FadeWaveState, end_0C) == 0xC, "FadeWaveState +0xC");
_Static_assert(__builtin_offsetof(FadeWaveState, value_10) == 0x10, "FadeWaveState +0x10");
_Static_assert(__builtin_offsetof(FadeWaveState, step) == 0x14, "FadeWaveState +0x14");
_Static_assert(__builtin_offsetof(FadeWaveState, value_18) == 0x18, "FadeWaveState +0x18");
_Static_assert(__builtin_offsetof(FadeWaveState, start_1C) == 0x1C, "FadeWaveState +0x1C");
_Static_assert(__builtin_offsetof(FadeWaveState, end_20) == 0x20, "FadeWaveState +0x20");
_Static_assert(__builtin_offsetof(FadeWaveState, step_2C) == 0x2C, "FadeWaveState +0x2C");
_Static_assert(__builtin_offsetof(FadeWaveState, value_30) == 0x30, "FadeWaveState +0x30");

#endif
