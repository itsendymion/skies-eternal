/*
 * Override for src/matching/fn_80279EF4.c (MusyX voiceKillSound): steps through the
 * synth voice array lbl_80347CB0 by the host voice size. Retail indexes it with the
 * retail SYNTH_VOICE stride 0x404; the array has the host layout (MusyxSynthVoice,
 * 0x480 bytes, allocated by synthInit as voice count * sizeof(SYNTH_VOICE)), so every
 * voice after the first was accessed at the wrong address. The members it uses
 * all lie in MusyxSynthVoicePrefix, which already has the host layout.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Resolves public voice id `publicId` to its root voice through the voice id list
 * (lbl_80347D3C), walks the child-voice chain, kills each voice whose generation-
 * qualified id still matches (voiceKill fn_80279CC0) and returns 0 if any voice was
 * stopped, -1 otherwise (always when the sound system is inactive, lbl_80347C80).
 */

#include "musyx_synth_voice_full_types.h"

_Static_assert(sizeof(MusyxSynthVoice) == 0x480, "host SYNTH_VOICE");

struct MusyxVidList {
    struct MusyxVidList *next;
    struct MusyxVidList *previous;
    MusyxU32 publicId;
    MusyxU32 rootVoiceId;
};

extern MusyxU8 lbl_80347C80;
extern MusyxSynthVoicePrefix *lbl_80347CB0;
extern MusyxVidList *lbl_80347D3C;

void fn_80279CC0(MusyxU32 voice);

static inline MusyxSynthVoicePrefix *voice_at(MusyxU32 index)
{
    return (MusyxSynthVoicePrefix *)((MusyxU8 *)lbl_80347CB0 +
                                     index * sizeof(MusyxSynthVoice));
}

static inline MusyxVidList *find_public_id(MusyxU32 publicId)
{
    MusyxVidList *entry = lbl_80347D3C;

    while (entry != 0) {
        if (entry->publicId == publicId) {
            return entry;
        }
        if (entry->publicId > publicId) {
            break;
        }
        entry = entry->next;
    }
    return 0;
}

static inline MusyxU32 internal_voice_id(MusyxU32 publicId)
{
    MusyxVidList *entry;

    if (publicId != 0xFFFFFFFF) {
        if ((entry = find_public_id(publicId)) != 0) {
            return entry->rootVoiceId;
        }
    }
    return 0xFFFFFFFF;
}

MusyxS32 fn_80279EF4(MusyxU32 publicId)
{
    MusyxS32 result = -1;
    MusyxU32 nextVoiceId;
    MusyxU32 index;

    if (lbl_80347C80 != 0) {
        for (publicId = internal_voice_id(publicId);
             publicId != 0xFFFFFFFF;
             publicId = nextVoiceId) {
            index = publicId & 0xFF;
            nextVoiceId = voice_at(index)->childVoiceId;
            if (publicId == voice_at(index)->voiceId) {
                fn_80279CC0(index);
                result = 0;
            }
        }
    }
    return result;
}
