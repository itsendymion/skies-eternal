#include "musyx_synth_voice_full_types.h"

typedef struct MusyxAdsrInfo {
    union {
        struct {
            MusyxS32 attackTime;
            MusyxS32 decayTime;
            MusyxU16 sustainLevel;
            MusyxU16 releaseTime;
            MusyxS32 attackScale;
            MusyxS32 decayScale;
        } dls;
        struct {
            MusyxU16 attackTime;
            MusyxU16 decayTime;
            MusyxU16 sustainLevel;
            MusyxU16 releaseTime;
        } linear;
    } data;
} MusyxAdsrInfo;

extern MusyxU8 lbl_802FD2BC[];

extern MusyxAdsrInfo *fn_80273974(int curve);
extern MusyxU32 fn_8027A55C(MusyxS32 timeCents);
extern void fn_8027A820(MusyxAdsrStateFull *adsr);

void fn_80274C7C(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxAdsrInfo adsr;
    MusyxAdsrInfo *source;
    MusyxU32 sustainLevel;
    MusyxS32 attackScale;
    MusyxS32 decayScale;
    MusyxU8 *bytes;

    if ((source =
             fn_80273974(step->parameter[0] >> 8)) == 0) {
        return;
    }

    voice->pitchAdsrRange =
        (MusyxS8)step->parameter[1] << 8;

    if (voice->pitchAdsrRange >= 0) {
        voice->pitchAdsrRange +=
            ((MusyxS16)(MusyxS8)
                 (step->parameter[1] >> 8)
             << 8) /
            100;
    } else {
        voice->pitchAdsrRange -=
            ((MusyxS16)(MusyxS8)
                 (step->parameter[1] >> 8)
             << 8) /
            100;
    }

    bytes = (MusyxU8 *)&source->data.dls.attackTime;
    adsr.data.dls.attackTime =
        (bytes[0] << 0) | (bytes[1] << 8) |
        (bytes[2] << 16) | (bytes[3] << 24);
    bytes = (MusyxU8 *)&source->data.dls.decayTime;
    adsr.data.dls.decayTime =
        (bytes[0] << 0) | (bytes[1] << 8) |
        (bytes[2] << 16) | (bytes[3] << 24);

    adsr.data.dls.sustainLevel =
        (source->data.dls.sustainLevel >> 8) |
        (source->data.dls.sustainLevel << 8);
    adsr.data.dls.releaseTime =
        (source->data.dls.releaseTime >> 8) |
        (source->data.dls.releaseTime << 8);

    bytes = (MusyxU8 *)&source->data.dls.attackScale;
    attackScale =
        (bytes[0] << 0) | (bytes[1] << 8) |
        (bytes[2] << 16) | (bytes[3] << 24);
    bytes = (MusyxU8 *)&source->data.dls.decayScale;
    decayScale =
        (bytes[0] << 0) | (bytes[1] << 8) |
        (bytes[2] << 16) | (bytes[3] << 24);

    if (attackScale != (MusyxS32)0x80000000) {
        adsr.data.dls.attackTime +=
            (MusyxS32)((1.1920928955078125e-7f *
                        voice->originalVolume) *
                       (float)attackScale);
    }
    if (decayScale != (MusyxS32)0x80000000) {
        adsr.data.dls.decayTime +=
            (MusyxS32)((0.0078125f *
                        voice->originalNote) *
                       (float)decayScale);
    }

    voice->pitchAdsr.mode = 1;
    voice->pitchAdsr.data.dls.attackMode = 0;
    voice->pitchAdsr.data.dls.attackTime =
        fn_8027A55C(adsr.data.dls.attackTime);
    voice->pitchAdsr.data.dls.decayTime =
        fn_8027A55C(adsr.data.dls.decayTime);
    sustainLevel = adsr.data.dls.sustainLevel >> 2;
    if (sustainLevel > 0x3FF) {
        sustainLevel = 0x3FF;
    }

    voice->pitchAdsr.data.dls.sustainLevel =
        193 - lbl_802FD2BC[sustainLevel];
    voice->pitchAdsr.data.dls.releaseTime =
        adsr.data.dls.releaseTime;
    fn_8027A820(&voice->pitchAdsr);
    voice->prefix.controlFlags |= 0x20000000000ULL;
}
