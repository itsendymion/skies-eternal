/*
 * Override for src/matching/fn_80283C58.c (MusyX hwSetITDMode): indexes the voice
 * array as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte
 * records with the ITD shifts at +0xD0/+0xD2 and the flags at +0xF0; the array has the
 * host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * `enable` zero turns interaural time delay on for DSP voice `index` (flag bit 31,
 * both shifts 16); otherwise clears the flag.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

void fn_80283C58(s32 index, int enable_wide) {
    u8 enable = (u8)enable_wide; /* skies: narrowed on entry, as on PowerPC */
    if (enable == 0) {
        lbl_80347D8C[index].flags |= 0x80000000;
        lbl_80347D8C[index].itd_shift_left = 0x10;
        lbl_80347D8C[index].itd_shift_right = 0x10;
    } else {
        DspVoice *record = &lbl_80347D8C[index];
        record->flags = (record->flags << 1) >> 1;
    }
}
