/*
 * Override for src/matching/fn_80286A04.c (MusyX sndAuxCallbackChorus): the chorus's
 * work area is host storage keyed by the retail struct MusyX passes as the user
 * pointer (musyx_aux.h), since on a 64-bit host ChorusWork outgrows its 0x90 bytes.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * For reason 0 (a buffer update), copies the 160 new samples per channel into the
 * next history block, steps the pitch modulation (reversing it each half period),
 * and resamples each channel from the history back into MusyX's buffer with
 * fn_80286680 or fn_80286818. Other reasons do nothing.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_aux.h"

typedef struct AuxBufferUpdate {
    s32 *left;
    s32 *right;
    s32 *surround;
} AuxBufferUpdate;

extern void fn_80286680(ChorusSource *source);
extern void fn_80286818(ChorusSource *source);

void fn_80286A04(int reason_wide, AuxBufferUpdate *buffers, void *aux)
{
    u8 reason = (u8)reason_wide; /* skies: narrowed on entry, as on PowerPC */
    Chorus *chorus = skies_musyx_aux_work(aux, sizeof(Chorus));
    s32 *left_destination;
    s32 *right_destination;
    s32 *surround_destination;
    s32 *left_source;
    s32 *right_source;
    s32 *surround_source;
    u32 index;
    u8 next_current_last;

    switch (reason) {
    case 0:
        next_current_last = (chorus->work.current_last + 1) % 3;
        left_destination = chorus->work.last_left[next_current_last];
        right_destination = chorus->work.last_right[next_current_last];
        surround_destination =
            chorus->work.last_surround[next_current_last];
        left_source = buffers->left;
        right_source = buffers->right;
        surround_source = buffers->surround;

        for (index = 0; index < 160; ++index) {
            *left_destination = *left_source++;
            ++left_destination;
            *right_destination = *right_source++;
            ++right_destination;
            *surround_destination = *surround_source++;
            ++surround_destination;
        }

        chorus->work.source.pitch_high =
            (chorus->work.pitch_offset >> 16) + 1;
        chorus->work.source.pitch_low =
            (chorus->work.pitch_offset & 0xFFFF) << 16;
        if (--chorus->work.pitch_offset_period_count == 0) {
            chorus->work.pitch_offset_period_count =
                chorus->work.pitch_offset_period;
            chorus->work.pitch_offset = -chorus->work.pitch_offset;
        }

        for (index = 0; index < 3; ++index) {
            chorus->work.source.position_high =
                chorus->work.current_position_high;
            chorus->work.source.position_low =
                chorus->work.current_position_low;

            switch (index) {
            case 0:
                chorus->work.source.sample_base =
                    chorus->work.last_left[0];
                chorus->work.source.destination = buffers->left;
                chorus->work.source.history = chorus->work.old_left;
                break;
            case 1:
                chorus->work.source.sample_base =
                    chorus->work.last_right[0];
                chorus->work.source.destination = buffers->right;
                chorus->work.source.history = chorus->work.old_right;
                break;
            case 2:
                chorus->work.source.sample_base =
                    chorus->work.last_surround[0];
                chorus->work.source.destination = buffers->surround;
                chorus->work.source.history = chorus->work.old_surround;
                break;
            }

            switch (chorus->work.source.pitch_high) {
            case 0:
                fn_80286680(&chorus->work.source);
                break;
            case 1:
                fn_80286818(&chorus->work.source);
                break;
            }
        }

        chorus->work.current_position_high =
            chorus->work.source.position_high % 480;
        chorus->work.current_position_low =
            chorus->work.source.position_low;
        chorus->work.current_last = next_current_last;
        break;
    case 1:
        break;
    default:
        break;
    }
}
