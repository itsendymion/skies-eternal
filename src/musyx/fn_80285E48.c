/*
 * Override for src/matching/fn_80285E48.c (MusyX reverb stereo crosstalk), whole-
 * function asm, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (see docs/override-changes.md).
 *
 * Mixes the 160 left and right samples in place: left = L * direct + R * cross, and
 * right = L * (cross * 0.6) + R * (direct * 0.6), the right-only 0.6 being retail's.
 * Every product and sum rounds to single on its own (no fusing). The results convert
 * as fctiw: to nearest under the default rounding mode, saturating.
 */

#include <math.h>

typedef signed int s32;

static s32 to_s32_nearest(float value)
{
    if (value != value) {
        return (s32)0x80000000u;
    }
    if (value >= 2147483648.0f) {
        return 0x7FFFFFFF;
    }
    if (value < -2147483648.0f) {
        return (s32)0x80000000u;
    }
    return (s32)lrintf(value);
}

/*
 * fn_80285E48: MusyX reverb stereo crosstalk over one sound frame.
 *
 * Game: part of the one ReverbHI the game sets on aux A when sound starts (audio_system_start), the
 *   reverb under every sound.
 * In: the 160 left and 160 right s32 samples; cross and direct gains.
 * Out: nothing.
 * Side effects: rewrites both buffers in place: left = L * direct + R * cross, right =
 *   L * (cross * 0.6) + R * (direct * 0.6), converted as fctiw (nearest, saturating).
 * Confirmed: written from the decomp's C reference; with the effect
 *   kernels in place the title screen matched Dolphin's DSP dump to within 3 LSB and the New
 *   Game opening's field song to within 0.05 dB (docs/decisions/0006-musyx-over-host-dsp.md;
 *   docs/audio.md, "Reverb").
 */
void fn_80285E48(s32 *left, s32 *right, float cross, float direct)
{
    float right_cross = cross * 0.6f;
    float right_direct = direct * 0.6f;
    s32 i;

    for (i = 0; i < 160; i++) {
        float l = (float)left[i];
        float r = (float)right[i];
        float mixed_left = l * direct + r * cross;
        float mixed_right = l * right_cross + r * right_direct;

        left[i] = to_s32_nearest(mixed_left);
        right[i] = to_s32_nearest(mixed_right);
    }
}
