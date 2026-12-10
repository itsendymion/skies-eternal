/*
 * Override for src/matching/fn_80286CC0.c (MusyX sndAuxCallbackPrepareChorus): the
 * chorus's work area moves to host storage keyed by the retail struct
 * (musyx_aux.h), since on a 64-bit host ChorusWork outgrows its 0x90 bytes and would
 * overlap the parameters the sound manager writes after it. The host Chorus takes a
 * copy of base_delay, variation and period (+0x90..+0x98).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Allocates the 0x1680-byte history (three 0x1E0-sample rings, left, right and
 * surround, each seen as three 0xA0-sample blocks), clears its first 0x140 samples
 * per channel and the resampler state, then derives the read position and pitch
 * modulation from the settings. Returns 0 when the allocation fails, else 1.
 */

#include "musyx_aux.h"

typedef struct ChorusAux {
    u8 work[0x90];
    u32 base_delay;
    u32 variation;
    u32 period;
} ChorusAux;

_Static_assert(sizeof(ChorusAux) == 0x9C, "chorus keeps its retail size");

extern void *fn_802855BC(u32 size);

static inline int update_settings(Chorus *chorus)
{
    chorus->work.current_position_high =
        0x140 - ((chorus->base_delay - 5) << 5);
    chorus->work.current_position_low = 0;
    chorus->work.current_position_high =
        (chorus->work.current_position_high +
         (chorus->work.current_last - 1) * 0xA0) %
        0x1E0;
    chorus->work.pitch_offset_period = ((chorus->period / 5) + 1) & ~1;
    chorus->work.pitch_offset_period_count =
        chorus->work.pitch_offset_period >> 1;
    chorus->work.pitch_offset =
        (chorus->variation << 16) /
        (chorus->work.pitch_offset_period * 5);
    return 1;
}

int fn_80286CC0(ChorusAux *aux)
{
    Chorus *chorus = skies_musyx_aux_work(aux, sizeof(Chorus));
    u32 index;
    s32 *last_left;
    s32 *last_right;
    s32 *last_surround;

    chorus->base_delay = aux->base_delay;
    chorus->variation = aux->variation;
    chorus->period = aux->period;
    chorus->work.last_left[0] = fn_802855BC(0x1680);

    if (chorus->work.last_left[0] != 0) {
        chorus->work.last_right[0] =
            chorus->work.last_left[0] + 0x1E0;
        chorus->work.last_surround[0] =
            chorus->work.last_right[0] + 0x1E0;

        for (index = 1; index < 3; ++index) {
            chorus->work.last_left[index] =
                chorus->work.last_left[0] + index * 0xA0;
            chorus->work.last_right[index] =
                chorus->work.last_right[0] + index * 0xA0;
            chorus->work.last_surround[index] =
                chorus->work.last_surround[0] + index * 0xA0;
        }

        last_left = chorus->work.last_left[0];
        last_right = chorus->work.last_right[0];
        last_surround = chorus->work.last_surround[0];
        for (index = 0; index < 0x140; ++index) {
            *last_left++ = 0;
            *last_right++ = 0;
            *last_surround++ = 0;
        }

        chorus->work.current_last = 1;
        chorus->work.old_left[0] =
            chorus->work.old_left[1] =
            chorus->work.old_left[2] =
            chorus->work.old_left[3] = 0;
        chorus->work.old_right[0] =
            chorus->work.old_right[1] =
            chorus->work.old_right[2] =
            chorus->work.old_right[3] = 0;
        chorus->work.old_surround[0] =
            chorus->work.old_surround[1] =
            chorus->work.old_surround[2] =
            chorus->work.old_surround[3] = 0;
        chorus->work.source.trigger = 0x1E0;
        chorus->work.source.target = 0;
        return update_settings(chorus);
    }

    return 0;
}
