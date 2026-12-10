/*
 * Override for src/matching/fn_80276D94.c (MusyX mcmdSetKeyGroup): reads the voices as
 * host SYNTH_VOICEs (MusyxSynthVoice). Retail views them through a 0x404-byte pad
 * struct with the macro address at +0x34, the key group at +0x104 and cFlags at
 * +0x114; the voice and the synth voice array lbl_80347CB0 have the host layout
 * (0x480 bytes; address at +0x58, keyGroup at +0x180, cFlags at +0x190).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Clears the voice's key group; when the command names a group, scans the active
 * voices (macro address set) that are not releasing (cFlags bit 0x2 clear) in that
 * group and sends each an external key-off (fn_80277FC4) or, when the command's kill
 * byte is set, kills it (voiceKill fn_80279CC0), then assigns the group to the voice.
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

_Static_assert(sizeof(MusyxSynthVoice) == 0x480, "host SYNTH_VOICE");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.address) == 0x58,
               "host SYNTH_VOICE.addr");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.keyGroup) == 0x180,
               "host SYNTH_VOICE.keyGroup");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.controlFlags) == 0x190,
               "host SYNTH_VOICE.cFlags");

typedef struct SynthConfiguration {
    char prefix_00[0x210];
    u8 voice_count;
} SynthConfiguration;

typedef struct MacroStep {
    u32 parameter_0;
    u32 parameter_1;
} MacroStep;

extern SynthConfiguration lbl_8032B388;
extern MusyxSynthVoice *lbl_80347CB0;
extern void fn_80277FC4(MusyxSynthVoice *voice);
extern void fn_80279CC0(u32 voice_index);

void fn_80276D94(MusyxSynthVoice *voice, MacroStep *step)
{
    u32 index;
    u8 key_group;
    u32 kill;

    voice->prefix.keyGroup = 0;
    key_group = (u8)(step->parameter_0 >> 8);
    kill = (u8)(step->parameter_0 >> 16) != 0;

    if (key_group != 0) {
        for (index = 0; index < lbl_8032B388.voice_count; index++) {
            if (lbl_80347CB0[index].prefix.address != 0 &&
                (lbl_80347CB0[index].prefix.controlFlags & 2) == 0 &&
                key_group == lbl_80347CB0[index].prefix.keyGroup) {
                if (kill == 0) {
                    fn_80277FC4(&lbl_80347CB0[index]);
                } else {
                    fn_80279CC0(index);
                }
            }
        }
        voice->prefix.keyGroup = key_group;
    }
}
