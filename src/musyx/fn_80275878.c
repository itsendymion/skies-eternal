/*
 * Override for src/matching/fn_80275878.c (MusyX mcmdModWheelSelect): selects the
 * voice's modulation input (inpModulation) by member on the host voice
 * (src/game/include/musyx_channel_apply.h). Retail reaches it at +0x2CC and the voice's
 * cFlags and midiDirtyFlags at +0x114 and +0x214; the synth voice array lbl_80347CB0
 * has the host layout (inpModulation at +0x348, cFlags at +0x190, midiDirtyFlags at
 * +0x290).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * On the voice's first select of this input (cFlags bit 0x400000 clear) sets the bit
 * and combines with mode 0, otherwise takes the command's combine byte; scales the
 * source by the command's signed percentage (whole part and a fraction byte), adds it
 * to the input (inpAddCtrl fn_8028216C) and marks the input dirty (bit 0x020).
 */

#include "musyx_channel_apply.h"

void fn_80275878(MusyxSynthVoice *state, ChannelApplyCommand *command) {
    apply_channel(state, command, 0x00400000ULL, &state->inputModulation, 0x020);
}
