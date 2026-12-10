/*
 * Override for src/matching/fn_80283AFC.c (MusyX hwGetSampleID): indexes the voice
 * array as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte
 * records with the sample id at +0x70; the array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the id of the sample DSP voice `index` plays.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

u16 fn_80283AFC(s32 index) {
    return lbl_80347D8C[index].sample_id;
}
