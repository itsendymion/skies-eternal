/*
 * Override for fn_80286680 (MusyX chorus resampler for a pitch below 1.0), which the
 * decomp has no source or C reference for; written from the retail instructions (see
 * musyx_chorus_src.h). porting rules: "Assembly-owned replacement boundaries" (see
 * docs/override-changes.md).
 *
 * The integer position advances only on a carry out of the fraction; the window then
 * shifts by one sample and takes the next from the ring.
 */

#include "musyx_chorus_src.h"

/*
 * fn_80286680: MusyX chorus resampler for a pitch below 1.0.
 *
 * Game: part of the chorus the game sets on aux B when sound starts (audio_system_start).
 * In: the chorus source (destination, samples, history, fixed-point position and pitch, wrap
 *   trigger and target).
 * Out: nothing.
 * Side effects: writes the resampled block to the destination; advances the position (the
 *   integer part only on a carry out of the fraction) and the sample window.
 * Confirmed: written from the retail instructions (no decomp source); with the effect
 *   kernels in place the port's output matched Dolphin's DSP dumps
 *   (docs/decisions/0006-musyx-over-host-dsp.md; docs/audio.md, "Reverb").
 */
void fn_80286680(ChorusSource *source)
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

        low = next;
        *out++ = chorus_to_s32(chorus_tap(window, taps));
        if (carry) {
            high = chorus_wrap(source, high + 1);
            window[0] = window[1];
            window[1] = window[2];
            window[2] = window[3];
            if (i != 159) {
                window[3] = (float)source->sample_base[high];
            }
        }
    }
    chorus_save(source, window, low, high);
}
