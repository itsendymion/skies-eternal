/*
 * Override for src/matching/fn_80284430.c (MusyX hwVoiceInStartup): indexes the
 * voice array as host DspVoice records. Retail reads the byte at dspVoice
 * (lbl_80347D8C) + index * 0xF4 + 0xEC; the array has the host layout of DSPvoice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns whether DSP voice `arg0` is in its startup state (1).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

s32 fn_80284430(s32 arg0) {
    return lbl_80347D8C[arg0].state == 1;
}
