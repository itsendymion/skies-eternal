/*
 * Override for src/matching/fn_8027597C.c (MusyX mcmdPedalSelect): selects the voice's
 * pedal input (inpPedal) by member on the host voice
 * (src/game/include/musyx_channel_apply.h). Retail reaches it at +0x2F0 and the voice's
 * cFlags and midiDirtyFlags at +0x114 and +0x214; the synth voice array lbl_80347CB0
 * has the host layout (inpPedal at +0x36C, cFlags at +0x190, midiDirtyFlags at
 * +0x290).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * On the voice's first select of this input (cFlags bit 0x2000000 clear) sets the bit
 * and combines with mode 0, otherwise takes the command's combine byte; scales the
 * source by the command's signed percentage (whole part and a fraction byte), adds it
 * to the input (inpAddCtrl fn_8028216C) and marks the input dirty (bit 0x040).
 */

#include "musyx_channel_apply.h"

void fn_8027597C(MusyxSynthVoice *state, ChannelApplyCommand *command) {
    apply_channel(state, command, 0x02000000ULL, &state->inputPedal, 0x040);
}
