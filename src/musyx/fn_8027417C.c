#include "musyx_synth_voice_full_types.h"

struct MusyxVidList {
    struct MusyxVidList *previous;
    struct MusyxVidList *next;
    MusyxU32 voiceId;
    MusyxU32 rootVoiceId;
};

extern MusyxSynthVoice *lbl_80347CB0;

extern MusyxU32 fn_80278464(int macroId, int priority,
                            int maxVoices, int allocationId,
                            int key, int volume, int panning,
                            int midi, int midiSet, int section,
                            int step, int trackId,
                            int newVoiceId, int volumeGroup,
                            int studio, MusyxU32 initialTimeDelay);
extern void fn_8026CE4C(MusyxSynthVoice *destination,
                        MusyxSynthVoice *source);

void fn_8027417C(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxS32 key;
    MusyxU32 newChild;

    key = (MusyxU32)voice->originalNote +
          (MusyxS8)(MusyxU8)(step->parameter[0] >> 8);
    key = key < 0 ? 0 : key > 0x7F ? 0x7F : key;

    if (voice->prefix.effectsVoice != 0) {
        key |= 0x80;
    }

    voice->prefix.blocked = 1;
    newChild = fn_80278464(
        (MusyxU16)(step->parameter[0] >> 16),
        (MusyxU8)(step->parameter[1] >> 16),
        (MusyxU8)(step->parameter[1] >> 24),
        voice->prefix.allocationId, key,
        (MusyxU8)(voice->volume >> 16),
        (MusyxU8)(voice->panning[0] >> 16),
        voice->prefix.midiChannel, voice->prefix.midiSet,
        voice->prefix.section, (MusyxU16)step->parameter[1],
        (MusyxU16)voice->prefix.track, 0,
        voice->prefix.volumeGroup, voice->prefix.studio,
        voice->initialTimeDelayMode == 0);
    voice->prefix.blocked = 0;

    if (newChild != 0xFFFFFFFF) {
        voice->prefix.lastVoiceId =
            lbl_80347CB0[(MusyxU8)newChild]
                .prefix.voiceIdList->voiceId;
        lbl_80347CB0[(MusyxU8)newChild].prefix.parentVoiceId =
            voice->prefix.voiceId;
        if (voice->prefix.childVoiceId != (MusyxU32)-1) {
            lbl_80347CB0[(MusyxU8)newChild].prefix.childVoiceId =
                voice->prefix.childVoiceId;
            lbl_80347CB0[(MusyxU8)voice->prefix.childVoiceId]
                .prefix.parentVoiceId = newChild;
        }
        voice->prefix.childVoiceId = newChild;
        if (voice->prefix.effectsVoice != 0) {
            fn_8026CE4C(&lbl_80347CB0[(MusyxU8)newChild], voice);
        }
    } else {
        voice->prefix.lastVoiceId = 0xFFFFFFFF;
    }
}
