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

extern float lbl_802FD6BC[];

extern MusyxAdsrInfo *fn_80273974(int curve);
extern void fn_80283908(MusyxU32 voice,
                        MusyxAdsrInfo *adsr,
                        int mode);

void fn_802748F8(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxAdsrInfo adsr;
    MusyxAdsrInfo *source;
    MusyxS32 attackScale;
    MusyxS32 decayScale;
    float sustainScale;
    MusyxU8 *bytes;

    if ((source =
             fn_80273974(step->parameter[0] >> 8)) != 0) {
        if (!(MusyxU8)(step->parameter[0] >> 24)) {
            adsr.data.linear.attackTime =
                (source->data.linear.attackTime >> 8) |
                (source->data.linear.attackTime << 8);
            adsr.data.linear.decayTime =
                (source->data.linear.decayTime >> 8) |
                (source->data.linear.decayTime << 8);
            adsr.data.linear.sustainLevel =
                (source->data.linear.sustainLevel >> 8) |
                (source->data.linear.sustainLevel << 8);
            adsr.data.linear.releaseTime =
                (source->data.linear.releaseTime >> 8) |
                (source->data.linear.releaseTime << 8);
            fn_80283908(voice->prefix.voiceId & 0xFF,
                        &adsr, 0);
        } else {
            sustainScale =
                lbl_802FD6BC[
                    (MusyxU16)(
                        (source->data.dls.sustainLevel >> 8) |
                        (source->data.dls.sustainLevel << 8)) >>
                    5];
            bytes = (MusyxU8 *)&source->data.dls.attackTime;
            adsr.data.dls.attackTime =
                (bytes[0] << 0) | (bytes[1] << 8) |
                (bytes[2] << 16) | (bytes[3] << 24);
            bytes = (MusyxU8 *)&source->data.dls.decayTime;
            adsr.data.dls.decayTime =
                (bytes[0] << 0) | (bytes[1] << 8) |
                (bytes[2] << 16) | (bytes[3] << 24);
            adsr.data.dls.sustainLevel =
                4096.0f * sustainScale;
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
                    (MusyxS32)(1.1920928955078125e-7f *
                               voice->originalVolume *
                               attackScale);
            }
            if (decayScale != (MusyxS32)0x80000000) {
                adsr.data.dls.decayTime +=
                    (MusyxS32)(0.0078125f *
                               voice->originalNote *
                               decayScale);
            }
            fn_80283908(voice->prefix.voiceId & 0xFF,
                        &adsr, 1);
        }

        voice->prefix.controlFlags |= 0x100;
    }
}
