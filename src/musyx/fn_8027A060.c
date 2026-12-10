/*
 * Override for src/matching/fn_8027A060.c (MusyX synthKillVoicesByMacroReferences):
 * steps through the synth voice array lbl_80347CB0 by the host voice size. Retail
 * indexes it with the retail SYNTH_VOICE stride 0x404; the array has the host layout
 * (MusyxSynthVoice, 0x480 bytes, allocated by synthInit as voice count *
 * sizeof(SYNTH_VOICE)), so every voice after the first was accessed at the wrong
 * address. The members it uses all lie in MusyxSynthVoicePrefix, which already
 * has the host layout.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * First kills the inactive, unblocked voices, then walks the 0xFFFF-terminated
 * reference list (an entry with bit 0x8000 starts an inclusive macro id range ended by
 * the next entry) and kills every active voice running a listed macro.
 */

#include "musyx_synth_voice_full_types.h"

_Static_assert(sizeof(MusyxSynthVoice) == 0x480, "host SYNTH_VOICE");

typedef struct MusyxPlaybackInfo {
    MusyxU32 frequency;
    MusyxU8 stereo;
    MusyxU8 bits;
    MusyxS8 deviceName[256];
    MusyxS8 versionText[256];
} MusyxPlaybackInfo;

typedef struct MusyxSynthInfo {
    MusyxU32 mixFrequency;
    MusyxU32 sampleCount;
    MusyxPlaybackInfo playback;
    MusyxU8 voiceCount;
    MusyxU8 maxMusicVoices;
    MusyxU8 maxEffectsVoices;
    MusyxU8 studioCount;
} MusyxSynthInfo;

extern MusyxSynthInfo lbl_8032B388;
extern MusyxSynthVoicePrefix *lbl_80347CB0;

void fn_80279CC0(MusyxU32 voice);

static inline MusyxSynthVoicePrefix *voice_at(MusyxU32 index)
{
    return (MusyxSynthVoicePrefix *)((MusyxU8 *)lbl_80347CB0 +
                                     index * sizeof(MusyxSynthVoice));
}

void fn_8027A060(MusyxU16 *references)
{
    MusyxU32 voice;
    MusyxU16 macroId;

    for (voice = 0; voice < lbl_8032B388.voiceCount; ++voice) {
        if (voice_at(voice)->address == 0 &&
            voice_at(voice)->blocked == 0) {
            fn_80279CC0(voice);
        }
    }

    while (*references != 0xFFFF) {
        if ((*references & 0x8000) != 0) {
            macroId = *references & 0x3FFF;
            while (macroId <= references[1]) {
                for (voice = 0; voice < lbl_8032B388.voiceCount; ++voice) {
                    if (voice_at(voice)->address != 0 &&
                        macroId == voice_at(voice)->macroId) {
                        fn_80279CC0(voice);
                    }
                }
                ++macroId;
            }
            references += 2;
        } else {
            for (voice = 0; voice < lbl_8032B388.voiceCount; ++voice) {
                if (voice_at(voice)->address != 0 &&
                    *references == voice_at(voice)->macroId) {
                    fn_80279CC0(voice);
                }
            }
            ++references;
        }
    }
}
