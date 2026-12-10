/*
 * Override for src/matching/fn_802836F0.c (MusyX hwSetPriority): indexes the voice
 * array as host DspVoice records and stores the priority in its member. Retail views
 * dspVoice (lbl_80347D8C) as 0xF4-byte records with the priority at +0x1C; the array
 * has the host layout of DSPvoice (pointers are 8 bytes), so that wrote into another
 * voice's fields.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Sets DSP voice `index`'s allocation priority.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

void fn_802836F0(s32 index, u32 value) {
    lbl_80347D8C[index].priority = value;
}
