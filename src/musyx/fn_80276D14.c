/*
 * Override for src/matching/fn_80276D14.c (MusyX mcmdGetVID): reads the voice's voice
 * id list, last voice id and local variables by member on the host SYNTH_VOICE
 * (MusyxSynthVoice). Retail views the voice through a pad struct with local_vars at
 * +0xAC, vidList at +0xF8 and lastVID at +0x108, and the VID_LIST with its vid at
 * +0x8; the voice comes from the synth voice array lbl_80347CB0 and the list entry
 * from lbl_80338688, both host layout (local_vars +0x120, vidList +0x16C, lastVID
 * +0x184; vid +0x10).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Stores the voice's public voice id (from its voice id list entry) or, when the
 * command's mode byte is set, the voice's last voice id, in the local or global
 * variable (lbl_8032BDEC) the command selects.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;

/* VID_LIST: its pointers make vid +0x10 on the host. */
struct MusyxVidList {
    struct MusyxVidList *next;
    struct MusyxVidList *previous;
    u32 voice_id;
    u32 root;
};

/* The host SYNTH_VOICE: local_vars at +0x120, vidList at +0x16C and lastVID at +0x184
 * (retail +0xAC, +0xF8 and +0x108). */
typedef MusyxSynthVoice SynthVoiceIdState;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.localVariables) == 0x120,
               "host SYNTH_VOICE.local_vars");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.voiceIdList) == 0x16C,
               "host SYNTH_VOICE.vidList");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.lastVoiceId) == 0x184,
               "host SYNTH_VOICE.lastVID");
_Static_assert(__builtin_offsetof(struct MusyxVidList, voice_id) == 0x10, "host VID_LIST.vid");

typedef struct MacroStep {
    u32 parameter_0;
    u32 parameter_1;
} MacroStep;

extern s32 lbl_8032BDEC[];

static inline void set_variable_32(SynthVoiceIdState *voice, int index_wide,
                                   s32 value)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    index &= 0x1F;
    if (index < 16) {
        voice->prefix.localVariables[index] = value;
    } else {
        lbl_8032BDEC[index - 16] = value;
    }
}

void fn_80276D14(SynthVoiceIdState *voice, MacroStep *step)
{
    if ((u8)(step->parameter_0 >> 16) == 0) {
        set_variable_32(voice, (u8)(step->parameter_0 >> 8),
                        voice->prefix.voiceIdList->voice_id);
    } else {
        set_variable_32(voice, (u8)(step->parameter_0 >> 8),
                        voice->prefix.lastVoiceId);
    }
}
