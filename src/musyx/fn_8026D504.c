#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoice *lbl_80347CB0;

extern MusyxU32 fn_80284408(int voice);
extern void fn_8027B020(MusyxU32 sampleId);
extern void fn_80277F18(MusyxSynthVoice *voice);
extern void fn_80279CC0(int voice);
extern MusyxU32 fn_8027ADD8(MusyxU32 voiceId);

MusyxU32 fn_8026D504(MusyxU32 message, MusyxU32 voiceId)
{
    MusyxU32 result;
    MusyxU32 index;

    result = 0;

    switch (message) {
    case 0:
        index = voiceId & 0xFF;
        if (lbl_80347CB0[index].prefix.blocked != 0) {
            break;
        }
        fn_8027B020(fn_80284408((MusyxU8)index));
        if (voiceId != lbl_80347CB0[index].prefix.voiceId) {
            break;
        }
        fn_80277F18(&lbl_80347CB0[index]);
        break;
    case 1:
        fn_80279CC0((MusyxU8)(voiceId & 0xFF));
        break;
    case 2:
        result = fn_8027ADD8(voiceId & 0xFF);
        break;
    case 3:
        fn_8027B020(fn_80284408((MusyxU8)(voiceId & 0xFF)));
        break;
    default:
        break;
    }

    return result;
}
