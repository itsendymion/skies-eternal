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

extern MusyxS32 lbl_802FC90C[];
extern MusyxU8 lbl_802FD2BC[];
extern float lbl_802FD6BC[];

extern MusyxU16 fn_80281E38(int controller,
                            int midi,
                            int midiSet);
extern void fn_80283908(MusyxU32 voice,
                        MusyxAdsrInfo *adsr,
                        int mode);

void fn_80274B50(MusyxSynthVoice *voice, MusyxStep *step)
{
    float sustainScale;
    MusyxAdsrInfo adsr;

    sustainScale =
        lbl_802FD6BC[
            fn_80281E38(step->parameter[0] >> 24,
                        voice->prefix.midiChannel,
                        voice->prefix.midiSet) >>
            7];
    adsr.data.dls.attackTime =
        lbl_802FC90C[
            fn_80281E38(step->parameter[0] >> 8,
                        voice->prefix.midiChannel,
                        voice->prefix.midiSet) >>
            7];
    adsr.data.dls.decayTime =
        lbl_802FC90C[
            fn_80281E38(step->parameter[0] >> 16,
                        voice->prefix.midiChannel,
                        voice->prefix.midiSet) >>
            7];
    adsr.data.dls.sustainLevel =
        193 -
        lbl_802FD2BC[
            (MusyxU32)(1023.0f * sustainScale)];
    adsr.data.dls.releaseTime =
        lbl_802FC90C[
            fn_80281E38(step->parameter[1],
                        voice->prefix.midiChannel,
                        voice->prefix.midiSet) >>
            7];
    adsr.data.dls.attackScale = (MusyxS32)0x80000000;
    adsr.data.dls.decayScale = (MusyxS32)0x80000000;

    fn_80283908((MusyxU8)voice->prefix.voiceId, &adsr, 2);
    voice->prefix.controlFlags |= 0x100;
}
