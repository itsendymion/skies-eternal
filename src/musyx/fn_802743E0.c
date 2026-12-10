#include "musyx_synth_voice_full_types.h"

typedef struct MusyxSampleInfo {
    MusyxU32 info;
    void *address;
    void *extraData;
    MusyxU32 offset;
    MusyxU32 length;
    MusyxU32 loop;
    MusyxU32 loopLength;
    MusyxU8 compressionType;
} MusyxSampleInfo;

extern MusyxSampleInfo lbl_80338668;

extern MusyxS32 fn_8027383C(int sampleId,
                            MusyxSampleInfo *sample);
extern void fn_80283704(MusyxU32 voice, int sampleId,
                        void *sample, MusyxU32 pitchUpdate,
                        MusyxU32 priority, MusyxU32 voiceId,
                        MusyxU32 virtualSample, int itdMode);
extern void fn_80274758(MusyxSynthVoice *voice);
extern void fn_8026C684(MusyxSynthVoice *voice);

void fn_802743E0(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU16 sampleId;

    sampleId = step->parameter[0] >> 8;
    if (fn_8027383C(sampleId, &lbl_80338668) != 0) {
        return;
    }

    switch ((MusyxU8)(step->parameter[0] >> 24)) {
    case 0:
        lbl_80338668.offset = step->parameter[1];
        break;
    case 1:
        lbl_80338668.offset =
            ((MusyxU8)(0x7F - (voice->volume >> 16)) *
             (MusyxU32)step->parameter[1]) /
            0x7F;
        break;
    case 2:
        lbl_80338668.offset =
            ((MusyxU8)(voice->volume >> 16) *
             (MusyxU32)step->parameter[1]) /
            0x7F;
        break;
    default:
        lbl_80338668.offset = 0;
        break;
    }

    if (lbl_80338668.offset >= lbl_80338668.length) {
        lbl_80338668.offset = lbl_80338668.length - 1;
    }

    fn_80283704(
        voice->prefix.voiceId & 0xFF, sampleId, &lbl_80338668,
        (voice->prefix.controlFlags & 0x100) == 0,
        ((MusyxU32)voice->prefix.priority << 24) |
            ((MusyxU32)voice->prefix.age >> 15),
        voice->prefix.voiceId,
        (voice->prefix.controlFlags & 0x80000000000ULL) == 0,
        voice->initialTimeDelayMode);

    voice->sampleInfo = lbl_80338668.info;

    if (voice->playbackFrequency != (MusyxU32)-1) {
        fn_80274758(voice);
    }
    voice->prefix.controlFlags |= 0x20;
    fn_8026C684(voice);
}
