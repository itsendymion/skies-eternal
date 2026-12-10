/*
 * Override for src/matching/fn_80282FEC.c (MusyX inpGetExCtrl): reads the voice's LFO
 * values and MIDI channel and set by member on the host SYNTH_VOICE (MusyxSynthVoice).
 * Retail reads them at retail offsets (lfo[i].value at +0x1C4 + i * 0xC, midi +0x121,
 * midiSet +0x122); the voice comes from the synth voice array lbl_80347CB0, which has
 * the host layout (lfo[i].value at +0x240 + i * 0xC, midi +0x19D, midiSet +0x19E).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Translates the extended controller code; for the two LFO controllers returns the
 * LFO's signed value doubled and centred on 0x2000, otherwise reads the MIDI
 * controller on the voice's channel and set (inpGetMidiCtrl fn_80281E38), or returns 0
 * when the voice has no channel (0xFF).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_synth_voice_full_types.h"

_Static_assert(__builtin_offsetof(MusyxSynthVoice, lfo[0].value) == 0x240,
               "host SYNTH_VOICE.lfo[0].value");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.midiChannel) == 0x19D,
               "host SYNTH_VOICE.midi");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.midiSet) == 0x19E,
               "host SYNTH_VOICE.midiSet");

extern MusyxU16 fn_80281E38(MusyxU8 controller,
                            MusyxU8 channel,
                            MusyxU8 set);

static inline MusyxU8 translate_controller(
    int controller_wide)
{
    MusyxU8 controller = (MusyxU8)controller_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (controller) {
    case 0x80:
        controller = 0x80;
        break;
    case 0x81:
        controller = 0x82;
        break;
    case 0x82:
        controller = 0xA0;
        break;
    case 0x83:
        controller = 0xA1;
        break;
    case 0x84:
        controller = 0x83;
        break;
    case 0x85:
        controller = 0x84;
        break;
    case 0x86:
        controller = 0xA2;
        break;
    case 0x87:
        controller = 0xA3;
        break;
    case 0x88:
        controller = 0xA4;
        break;
    }
    return controller;
}

static inline MusyxS16 voice_lfo_value(
    MusyxSynthVoice *voice, MusyxU32 index)
{
    return voice->lfo[index].value; /* retail +0x1C4 + index * 0xC */
}

static inline MusyxU8 voice_midi(MusyxSynthVoice *voice)
{
    return voice->prefix.midiChannel; /* retail +0x121 */
}

static inline MusyxU8 voice_midi_set(
    MusyxSynthVoice *voice)
{
    return voice->prefix.midiSet; /* retail +0x122 */
}

MusyxU16 fn_80282FEC(MusyxSynthVoice *voice,
                     int controller_wide)
{
    MusyxU8 controller = (MusyxU8)controller_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU16 value;

    switch (translate_controller(controller)) {
    case 0xA0:
        value = (voice_lfo_value(voice, 0) << 1) +
                0x2000;
        break;
    case 0xA1:
        value = (voice_lfo_value(voice, 1) << 1) +
                0x2000;
        break;
    default:
        value = voice_midi(voice) != 0xFF
                    ? fn_80281E38(controller,
                                  voice_midi(voice),
                                  voice_midi_set(voice))
                    : 0;
        break;
    }

    return value;
}
