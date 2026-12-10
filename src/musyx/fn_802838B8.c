/*
 * Override for src/matching/fn_802838B8.c (MusyX hwBreak): indexes the voice array as
 * host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte records
 * with the changed words at +0x24, the state at +0xEC and the startup break at +0xEE;
 * the array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Stops DSP voice `index`: a voice still starting up in time slot 0 gets its startup
 * break set, and the current time slot (lbl_80347DB8) is marked for a break (0x20).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DB8;

void fn_802838B8(s32 index) {
    DspVoice *record = &lbl_80347D8C[index];

    if (record->state == 1 && lbl_80347DB8 == 0) {
        record->startup_break = 1;
    }

    lbl_80347D8C[index].changed[lbl_80347DB8] |= 0x20;
}
