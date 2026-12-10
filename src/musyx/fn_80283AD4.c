/*
 * Override for src/matching/fn_80283AD4.c (MusyX hwGetVirtualSampleState): indexes the
 * voice array as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as
 * 0xF4-byte records with the in-loop-buffer byte at +0x9C; the array has the host
 * layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns whether DSP voice `index` is playing from its virtual sample loop buffer.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

u8 fn_80283AD4(s32 index) {
    return lbl_80347D8C[index].virtual_sample_info.in_loop_buffer;
}
