/*
 * Override for src/matching/fn_80284408.c (MusyX hwGetVirtualSampleID): indexes the
 * voice array as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as
 * 0xF4-byte records with the virtual sample id at +0xE8 and the state at +0xEC; the
 * array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns DSP voice `arg0`'s virtual sample id, or -1 when the voice is inactive.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

s32 fn_80284408(s32 arg0) {
    DspVoice *record = &lbl_80347D8C[arg0];

    if (record->state == 0) {
        return -1;
    }
    return record->virtual_sample_id;
}
