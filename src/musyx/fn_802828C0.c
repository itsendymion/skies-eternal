/*
 * Override for src/matching/fn_802828C0.c (MusyX inpGetSurPanning): reads the voice's
 * surround panning input (inpSurroundPanning), MIDI channel and set and dirty flags by
 * member. Retail views the voice at retail offsets (midi +0x121, midiSet +0x122,
 * midiDirtyFlags +0x214, inpSurroundPanning +0x260); the synth voice array
 * lbl_80347CB0 has the host layout (midi +0x19D, midiSet +0x19E, midiDirtyFlags
 * +0x290, inpSurroundPanning +0x2DC). fn_80282390 is declared with the u16 result it
 * defines.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the input's cached value (oldValue) while dirty bit 0x4 is clear; otherwise
 * clears the bit and recomputes and caches the value from the input's controller
 * sources on the voice's MIDI channel and set (_GetInputValue fn_80282390).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, midiDirtyFlags) == 0x290,
               "host SYNTH_VOICE.midiDirtyFlags");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, inputSurroundPanning) == 0x2DC,
               "host SYNTH_VOICE.inpSurroundPanning");

extern u16 fn_80282390(MusyxSynthVoice* state, MusyxControlDestinationFull* payload,
                       u8 first, u8 second);

u32 fn_802828C0(MusyxSynthVoice* state) {
    u32 flags = state->midiDirtyFlags;
    if ((flags & 4) == 0) {
        return state->inputSurroundPanning.oldValue;
    }
    state->midiDirtyFlags = flags & ~4U;
    return fn_80282390(state, &state->inputSurroundPanning,
                       state->prefix.midiChannel, state->prefix.midiSet);
}
