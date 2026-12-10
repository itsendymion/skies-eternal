/*
 * Override for src/matching/fn_80279FB8.c (MusyX synthKillAllVoices): steps through
 * the synth voice array lbl_80347CB0 by the host voice size. Retail indexes it with
 * the retail SYNTH_VOICE stride 0x404; the array has the host layout (MusyxSynthVoice,
 * 0x480 bytes, allocated by synthInit as voice count * sizeof(SYNTH_VOICE)), so every
 * voice after the first was accessed at the wrong address. The members it uses
 * all lie in MusyxSynthVoicePrefix, which already has the host layout.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Kills every configured voice (voiceKill fn_80279CC0), or with `musicOnly` only the
 * active voices that are not effects voices; inactive slots are always cleaned.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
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

void fn_80279FB8(int musicOnly_wide)
{
    MusyxU8 musicOnly = (MusyxU8)musicOnly_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 voice;

    for (voice = 0; voice < lbl_8032B388.voiceCount; ++voice) {
        if (voice_at(voice)->address != 0) {
            if (musicOnly == 0 ||
                (musicOnly != 0 && voice_at(voice)->effectsVoice == 0)) {
                fn_80279CC0(voice);
            }
        } else {
            fn_80279CC0(voice);
        }
    }
}
