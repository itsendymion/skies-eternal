#include "musyx_synth_voice_full_types.h"

extern MusyxU8 lbl_80347C80;
extern MusyxSynthVoice *lbl_80347CB0;

extern MusyxU32 fn_80278E4C(MusyxU32 voiceId);
extern void fn_80277FC4(MusyxSynthVoice *voice);

MusyxU32 fn_8026CED0(MusyxU32 voiceId)
{
    MusyxU32 index;
    MusyxU32 result;

    result = 0;

    if (lbl_80347C80 != 0) {
        voiceId = fn_80278E4C(voiceId);

        while (voiceId != 0xFFFFFFFF) {
            index = voiceId & 0xFF;

            if (voiceId == lbl_80347CB0[index].prefix.voiceId) {
                fn_80277FC4(&lbl_80347CB0[index]);
                result = 1;
            }

            voiceId = lbl_80347CB0[index].prefix.childVoiceId;
        }
    }

    return result;
}
