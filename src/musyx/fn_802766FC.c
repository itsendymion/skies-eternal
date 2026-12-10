/*
 * Override for src/matching/fn_802766FC.c (MusyX varGet): reads the voice's local
 * variables by member on the host SYNTH_VOICE (MusyxSynthVoice). Retail views the
 * voice through a pad struct with local_vars at +0xAC; the voice comes from the synth
 * voice array lbl_80347CB0, which has the host layout (local_vars at +0x120).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Reads an extended controller (inpGetExCtrl fn_80282FEC) when `controller` is set;
 * otherwise masks `index` to five bits and reads one of the voice's sixteen local
 * variables or one of the sixteen global variables (lbl_8032BDEC), returning the low
 * signed 16 bits.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;

/* The host SYNTH_VOICE; its local_vars are at +0x120 (retail +0xAC). */
typedef MusyxSynthVoice SynthVoiceVariables;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.localVariables) == 0x120,
               "host SYNTH_VOICE.local_vars");

extern s32 lbl_8032BDEC[];
extern u16 fn_80282FEC(SynthVoiceVariables *voice, u8 index);

s16 fn_802766FC(SynthVoiceVariables *voice, u32 controller, int index_wide)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 value;

    if (controller != 0) {
        value = fn_80282FEC(voice, index);
    } else {
        index &= 0x1F;
        value = index < 16 ? voice->prefix.localVariables[index]
                           : lbl_8032BDEC[index - 16];
    }

    return value;
}
