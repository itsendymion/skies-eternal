/*
 * Override for src/matching/fn_80283B24.c (MusyX hwStart): indexes the voice array as
 * host DspVoice records and passes salActivateVoice (fn_8027EFF0) its declared
 * DspVoice * and u8 studio. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte records
 * with the start offset at +0xD4; the array has the host layout of DSPvoice, so the
 * byte landed in another voice and the voice linked into the studio's list was not a
 * voice (salBuildCommandList then read a NULL parameter block).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Records the current time slot (lbl_80347DB8, salTimeOffset) as DSP voice `index`'s
 * start offset and activates it in studio `value`.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DB8;

void fn_8027EFF0(DspVoice *voice, u8 studio);

void fn_80283B24(s32 index, s32 value)
{
    lbl_80347D8C[index].single_offset = lbl_80347DB8;
    fn_8027EFF0(&lbl_80347D8C[index], value);
}
