/*
 * Override for src/matching/fn_80283B60.c (MusyX hwKeyOff): indexes the voice array as
 * host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte records with
 * the changed words at +0x24; the array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Flags DSP voice `index` for key-off (0x40) in the current time slot (lbl_80347DB8).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DB8;

void fn_80283B60(int index) {
    lbl_80347D8C[index].changed[lbl_80347DB8] |= 0x40;
}
