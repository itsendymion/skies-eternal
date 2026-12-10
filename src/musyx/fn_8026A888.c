/*
 * Override for src/matching/fn_8026A888.c (MusyX synthGetTicksPerSecond): reads the
 * voice's MIDI set and section by member on the host SYNTH_VOICE (MusyxSynthVoice).
 * Retail takes a byte pointer and reads them at +0x122 and +0x123; the voice comes from
 * the synth voice array lbl_80347CB0, which has the host layout (midiSet +0x19E,
 * section +0x19F).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the tick rate for the voice's section from the per-MIDI-set tick table
 * lbl_8032B148 (9 sets of 16 sections), using row 8 when the voice has no MIDI set
 * (0xFF).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned int u32;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.midiSet) == 0x19E,
               "host SYNTH_VOICE.midiSet");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.section) == 0x19F,
               "host SYNTH_VOICE.section");

extern u32 lbl_8032B148[][16];

u32 fn_8026A888(MusyxSynthVoice *arg0) {
    u32 slot = arg0->prefix.midiSet;
    u32 row_index = 8;
    u32 *row;

    if (slot != 0xff) {
        row_index = slot;
    }
    row = lbl_8032B148[row_index];
    return row[arg0->prefix.section];
}
