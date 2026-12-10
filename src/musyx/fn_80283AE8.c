/*
 * Override for src/matching/fn_80283AE8.c (MusyX hwGetSampleType): indexes the voice
 * array as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte
 * records with the sample's compression type at +0x90; the array has the host layout
 * of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the compression type of the sample DSP voice `index` plays.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

u8 fn_80283AE8(s32 index) {
    return lbl_80347D8C[index].sample_info.compression_type;
}
