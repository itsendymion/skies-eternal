/*
 * Override for src/matching/fn_80283AB4.c (MusyX hwSetVirtualSampleLoopBuffer):
 * indexes the voice array as host DspVoice records and stores the loop buffer's
 * address and length in their members. Retail views dspVoice (lbl_80347D8C) as
 * 0xF4-byte records with the two words at +0x94/+0x98; the array has the host layout
 * of DSPvoice. The length is a u32, as its caller (fn_8027ADD8) and MusyX's
 * hardware.h declare it, not a pointer.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Records the ARAM loop buffer DSP voice `index` streams a virtual sample through.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

void fn_80283AB4(int index, void *first, u32 length) {
    lbl_80347D8C[index].virtual_sample_info.loop_buffer_address = first;
    lbl_80347D8C[index].virtual_sample_info.loop_buffer_length = length;
}
