/*
 * Override for fn_80286818 (MusyX chorus resampler for a pitch from 1.0 to 2.0),
 * which the decomp has no source or C reference for; written from the retail
 * instructions (see musyx_chorus_src.h). porting rules: "Assembly-owned replacement
 * boundaries" (see docs/override-changes.md).
 *
 * The integer position advances by one every sample, and by one more on a carry out
 * of the fraction, checking the wrap after each step; the window shifts by one or two
 * samples to match.
 */

#include "musyx_chorus_src.h"

/*
 * fn_80286818: MusyX chorus resampler for a pitch from 1.0 to 2.0.
 *
 * Game: part of the chorus the game sets on aux B when sound starts (audio_system_start).
 * In: the chorus source (destination, samples, history, fixed-point position and pitch, wrap
 *   trigger and target).
 * Out: nothing.
 * Side effects: writes the resampled block to the destination; advances the position by one
 *   every sample and one more on a carry, wrapping, and shifts the window by one or two.
 * Confirmed: written from the retail instructions (no decomp source); with the effect
 *   kernels in place the port's output matched Dolphin's DSP dumps
 *   (docs/decisions/0006-musyx-over-host-dsp.md; docs/audio.md, "Reverb").
 */
void fn_80286818(ChorusSource *source)
{
    s32 *out = source->destination;
    u32 low = source->position_low;
    u32 high = source->position_high;
    float window[4];
    s32 i;

    window[0] = (float)source->history[0];
    window[1] = (float)source->history[1];
    window[2] = (float)source->history[2];
    window[3] = (float)source->sample_base[high];
    for (i = 0; i < 160; i++) {
        const float *taps = lbl_802FFDA0[low >> 25];
        u32 next = low + source->pitch_low;
        int carry = next < low;
        float result = chorus_tap(window, taps);

        low = next;
        if (carry) {
            u32 between = chorus_wrap(source, high + 1);

            high = chorus_wrap(source, between + 1);
            window[0] = window[2];
            window[1] = window[3];
            window[2] = (float)source->sample_base[between];
        } else {
            high = chorus_wrap(source, high + 1);
            window[0] = window[1];
            window[1] = window[2];
            window[2] = window[3];
        }
        *out++ = chorus_to_s32(result);
        if (i != 159) {
            window[3] = (float)source->sample_base[high];
        }
    }
    chorus_save(source, window, low, high);
}
