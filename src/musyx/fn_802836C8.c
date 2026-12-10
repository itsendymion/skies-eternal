/*
 * Override for src/matching/fn_802836C8.c (MusyX hwIsActive): indexes the voice array
 * as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte records
 * with the state byte at +0xEC; the array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns 1 when DSP voice `index` is active (state not zero), else 0.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

s32 fn_802836C8(s32 index) {
    u32 value = lbl_80347D8C[index].state;

    return ((u32)(-((s32)value)) | value) >> 31;
}
