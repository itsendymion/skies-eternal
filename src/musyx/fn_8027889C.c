/*
 * Override for src/matching/fn_8027889C.c (MusyX macInit): steps through the synth
 * voice array lbl_80347CB0 by the host voice size. Retail indexes it with the retail
 * SYNTH_VOICE stride 0x404; the array has the host layout (MusyxSynthVoice, 0x480
 * bytes, allocated by synthInit as voice count * sizeof(SYNTH_VOICE)), so every voice
 * after the first was accessed at the wrong address. The members it uses all
 * lie in MusyxSynthVoicePrefix, which already has the host layout.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Clears the active and timed macro roots (lbl_80347D2C, lbl_80347D28) and the macro
 * clock (lbl_80347D20), then marks every configured voice (synthInfo voice count)
 * inactive (no macro address), stopped (macro state 2) and outside any macro loop.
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
extern MusyxSynthVoicePrefix *lbl_80347D2C;
extern MusyxSynthVoicePrefix *lbl_80347D28;
extern MusyxU64 lbl_80347D20;

static inline MusyxSynthVoicePrefix *voice_at(MusyxU32 index)
{
    return (MusyxSynthVoicePrefix *)((MusyxU8 *)lbl_80347CB0 +
                                     index * sizeof(MusyxSynthVoice));
}

void fn_8027889C(void)
{
    MusyxU32 voice;

    lbl_80347D2C = 0;
    lbl_80347D28 = 0;
    lbl_80347D20 = 0;

    for (voice = 0; voice < lbl_8032B388.voiceCount; ++voice) {
        voice_at(voice)->address = 0;
        voice_at(voice)->macroState = 2;
        voice_at(voice)->loopCount = 0;
    }
}
