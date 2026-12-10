/*
 * Override for src/matching/fn_80276984.c (MusyX mcmdIfVarCompare): reads the voice's
 * local variables and macro addresses by member on the host SYNTH_VOICE
 * (MusyxSynthVoice). Retail views the voice through a pad struct with addr at +0x34,
 * curAddr at +0x38 and local_vars at +0xAC; the voice comes from the synth voice array
 * lbl_80347CB0, which has the host layout (addr +0x58, curAddr +0x60, local_vars
 * +0x120).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Reads both selected 32-bit variables (local, global lbl_8032BDEC or extended
 * controller fn_80282FEC), tests equality (0) or signed less-than (1), inverts the
 * result when the command asks, and on success continues the macro at the command's
 * step index from the macro start.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct MacroStep {
    u32 parameter_0;
    u32 parameter_1;
} MacroStep;

/* The host SYNTH_VOICE: addr and curAddr at +0x58/+0x60 and local_vars at +0x120
 * (retail +0x34/+0x38 and +0xAC). */
typedef MusyxSynthVoice SynthVoiceCompareState;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.address) == 0x58,
               "host SYNTH_VOICE.addr");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.currentAddress) == 0x60,
               "host SYNTH_VOICE.curAddr");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.localVariables) == 0x120,
               "host SYNTH_VOICE.local_vars");
_Static_assert(sizeof(MacroStep) == sizeof(MusyxStep), "MSTEP");

extern s32 lbl_8032BDEC[];
extern u16 fn_80282FEC(SynthVoiceCompareState *voice, u8 index);

static inline s32 get_variable_32(SynthVoiceCompareState *voice,
                                  u32 controller, int index_wide)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (controller != 0) {
        return fn_80282FEC(voice, index);
    }

    index &= 0x1F;
    return index < 16 ? voice->prefix.localVariables[index]
                      : lbl_8032BDEC[index - 16];
}

void fn_80276984(SynthVoiceCompareState *voice, MacroStep *step, int comparison_wide)
{
    u8 comparison = (u8)comparison_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 first;
    s32 second;
    u8 result;

    first = get_variable_32(voice, (u8)(step->parameter_0 >> 8),
                            (u8)(step->parameter_0 >> 16));
    second = get_variable_32(voice, (u8)(step->parameter_0 >> 24),
                             (u8)step->parameter_1);

    switch (comparison) {
    case 0:
        result = !(second - first);
        break;
    case 1:
        result = first < second;
        break;
    }

    if ((u8)(step->parameter_1 >> 8) != 0) {
        result = !result;
    }
    if (result != 0) {
        voice->prefix.currentAddress =
            voice->prefix.address + (u16)(step->parameter_1 >> 16);
    }
}
