/*
 * Override for src/matching/fn_80275C88.c (MusyX mcmdPreAuxASelect): selects the
 * voice's pre-aux A input (inpPreAuxA) by member on the host voice
 * (src/game/include/musyx_channel_apply.h). Retail reaches it at +0x338 and the voice's
 * cFlags and midiDirtyFlags at +0x114 and +0x214; the synth voice array lbl_80347CB0
 * has the host layout (inpPreAuxA at +0x3B4, cFlags at +0x190, midiDirtyFlags at
 * +0x290).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * On the voice's first select of this input (cFlags bit 0x20000000 clear) sets the bit
 * and combines with mode 0, otherwise takes the command's combine byte; scales the
 * source by the command's signed percentage (whole part and a fraction byte), adds it
 * to the input (inpAddCtrl fn_8028216C) and marks the input dirty (bit 0x100).
 */

#include "musyx_channel_apply.h"

void fn_80275C88(MusyxSynthVoice *state, ChannelApplyCommand *command) {
    apply_channel(state, command, 0x20000000ULL, &state->inputPreAuxA, 0x100);
}
