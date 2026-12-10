/*
 * Override for src/matching/fn_80283F74.c (MusyX hwOff): indexes the voice array as
 * host DspVoice records. Retail passes dspVoice (lbl_80347D8C) + index * 0xF4 to
 * salDeactivateVoice; the array has the host layout of DSPvoice, so that unlinked a
 * pointer into the middle of a voice.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Removes DSP voice `index` from its studio's voice list (fn_8027F090).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

void fn_80283F74(int index) {
    fn_8027F090(&lbl_80347D8C[index]);
}
