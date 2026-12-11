/*
 * ScriptFadeWave: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SCRIPT_FADE_WAVE_H
#define SKIES_SCRIPT_FADE_WAVE_H

typedef struct ScriptFadeWave {
    int active;
    float start;
    int count;
} ScriptFadeWave;

_Static_assert(__builtin_offsetof(ScriptFadeWave, active) == 0x0, "ScriptFadeWave +0x0");
_Static_assert(__builtin_offsetof(ScriptFadeWave, start) == 0x4, "ScriptFadeWave +0x4");
_Static_assert(__builtin_offsetof(ScriptFadeWave, count) == 0x8, "ScriptFadeWave +0x8");

#endif
