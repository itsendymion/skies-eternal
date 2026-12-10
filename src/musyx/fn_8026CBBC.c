#include "musyx_synth_voice_types.h"

typedef struct MusyxFxEntry {
    MusyxU16 id;
    MusyxU16 macro;
    MusyxU8 maxVoices;
    MusyxU8 priority;
    MusyxU8 volume;
    MusyxU8 panning;
    MusyxU8 key;
    MusyxU8 voiceGroup;
} MusyxFxEntry;

extern MusyxFxEntry *fn_80273AC8(int effectId);
extern MusyxU32 fn_8026B1F0(
    int macroId, int priority, int maxVoices,
    int key, int volume, int panning,
    int midiChannel, int midiSet, int section,
    int step, int trackId, int volumeGroup,
    MusyxU32 voiceFlags, int studio,
    MusyxU32 initialTimeDelay);

MusyxU32 fn_8026CBBC(int effectId_wide, int volume_wide,
                     int panning_wide, int studio_wide,
                     MusyxU32 initialTimeDelay)
{ MusyxU16 effectId = (MusyxU16)effectId_wide; MusyxU8 volume = (MusyxU8)volume_wide; MusyxU8 panning = (MusyxU8)panning_wide; MusyxU8 studio = (MusyxU8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxFxEntry *effect;
    MusyxU32 voiceId;

    voiceId = 0xFFFFFFFF;
    effect = fn_80273AC8(effectId);
    if (effect != 0) {
        if (volume == 0xFF) {
            volume = effect->volume;
        }
        if (panning == 0xFF) {
            panning = effect->panning;
        }

        voiceId = fn_8026B1F0(
            effect->macro, effect->priority, effect->maxVoices,
            effect->key | 0x80, volume, panning, 0xFF, 0xFF,
            0, 0, 0xFF, effect->voiceGroup, 0, studio,
            initialTimeDelay);
    }

    return voiceId;
}
