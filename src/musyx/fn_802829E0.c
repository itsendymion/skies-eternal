/*
 * Override for src/matching/fn_802829E0.c (MusyX inpGetPedal): reads the voice's pedal
 * input (inpPedal), MIDI channel and set and dirty flags by member. Retail views the
 * voice at retail offsets (midi +0x121, midiSet +0x122, midiDirtyFlags +0x214,
 * inpPedal +0x2F0); the synth voice array lbl_80347CB0 has the host layout (midi
 * +0x19D, midiSet +0x19E, midiDirtyFlags +0x290, inpPedal +0x36C). fn_80282390 is
 * declared with the u16 result it defines.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the input's cached value (oldValue) while dirty bit 0x40 is clear; otherwise
 * clears the bit and recomputes and caches the value from the input's controller
 * sources on the voice's MIDI channel and set (_GetInputValue fn_80282390).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, midiDirtyFlags) == 0x290,
               "host SYNTH_VOICE.midiDirtyFlags");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, inputPedal) == 0x36C,
               "host SYNTH_VOICE.inpPedal");

extern u16 fn_80282390(MusyxSynthVoice* state, MusyxControlDestinationFull* payload,
                       u8 first, u8 second);

u32 fn_802829E0(MusyxSynthVoice* state) {
    u32 flags = state->midiDirtyFlags;
    if ((flags & 0x40) == 0) {
        return state->inputPedal.oldValue;
    }
    state->midiDirtyFlags = flags & ~0x40U;
    return fn_80282390(state, &state->inputPedal,
                       state->prefix.midiChannel, state->prefix.midiSet);
}
