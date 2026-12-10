/*
 * Override for src/matching/fn_80276764.c (MusyX mcmdVarCalculation): reads and writes
 * the voice's local variables by member on the host SYNTH_VOICE (MusyxSynthVoice).
 * Retail views the voice through a pad struct with local_vars at +0xAC; the voice
 * comes from the synth voice array lbl_80347CB0, which has the host layout (local_vars
 * at +0x120).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Reads the first operand variable, takes the second from a variable or, for operation
 * 4, from the command's immediate; adds (0 and 4), subtracts (1), multiplies (2) or
 * divides (3, 0 on division by zero), clamps the result to the signed 16-bit range and
 * writes it to the destination variable (a local or global variable, or an extended
 * controller through fn_802830E8).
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

typedef struct MacroStep {
    u32 parameter_0;
    u32 parameter_1;
} MacroStep;

extern s32 lbl_8032BDEC[];
extern u16 fn_80282FEC(SynthVoiceVariables *voice, u8 index);
extern void fn_802830E8(SynthVoiceVariables *voice, u8 index, s32 value);

static inline s32 get_variable_32(SynthVoiceVariables *voice, u32 controller,
                                  int index_wide)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (controller != 0) {
        return fn_80282FEC(voice, index);
    }

    index &= 0x1F;
    return index < 16 ? voice->prefix.localVariables[index]
                      : lbl_8032BDEC[index - 16];
}

static inline s16 get_variable(SynthVoiceVariables *voice, u32 controller,
                               int index_wide)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return get_variable_32(voice, controller, index);
}

static inline void set_variable_32(SynthVoiceVariables *voice, u32 controller,
                                   int index_wide, s32 value)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (controller != 0) {
        fn_802830E8(voice, index, value);
        return;
    }

    index &= 0x1F;
    if (index < 16) {
        voice->prefix.localVariables[index] = value;
    } else {
        lbl_8032BDEC[index - 16] = value;
    }
}

static inline void set_variable(SynthVoiceVariables *voice, u32 controller,
                                int index_wide, int value_wide)
{
    u8 index = (u8)index_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    set_variable_32(voice, controller, index, value);
}

void fn_80276764(SynthVoiceVariables *voice, MacroStep *step, int operation_wide)
{
    u8 operation = (u8)operation_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 first;
    s16 second;
    s32 result;

    first = get_variable(voice, (u8)(step->parameter_0 >> 24),
                         step->parameter_1);
    if (operation == 4) {
        second = step->parameter_1 >> 8;
    } else {
        second = get_variable(voice, (u8)(step->parameter_1 >> 8),
                              step->parameter_1 >> 16);
    }

    switch (operation) {
    case 4:
    case 0:
        result = first + second;
        break;
    case 1:
        result = first - second;
        break;
    case 2:
        result = first * second;
        break;
    case 3:
        result = second != 0 ? first / second : 0;
        break;
    }

    set_variable(voice, (u8)(step->parameter_0 >> 8),
                 (u8)(step->parameter_0 >> 16),
                 result < -0x8000 ? -0x8000
                 : result > 0x7FFF ? 0x7FFF
                                   : result);
}
