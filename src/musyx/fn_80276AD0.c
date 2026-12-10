#include "musyx_synth_voice_full_types.h"

struct MusyxVidList {
    struct MusyxVidList *previous;
    struct MusyxVidList *next;
    MusyxU32 voiceId;
    MusyxU32 rootVoiceId;
};

typedef struct MusyxSynthConfiguration {
    char prefix[0x210];
    MusyxU8 voiceCount;
} MusyxSynthConfiguration;

extern MusyxSynthConfiguration lbl_8032B388;
extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxS32 lbl_8032BDEC[];
extern void (*lbl_80347CB4)(MusyxU32 voiceId, MusyxS32 message);
extern MusyxU32 fn_80278E4C(MusyxU32 voiceId);
extern void fn_80278260(MusyxSynthVoice *voice);

static inline MusyxS32 get_variable_32(MusyxSynthVoice *voice,
                                       int index_wide)
{ MusyxU8 index = (MusyxU8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    index &= 0x1F;
    return index < 16 ? voice->prefix.localVariables[index]
                      : lbl_8032BDEC[index - 16];
}

static inline MusyxU32 execute_trap(MusyxSynthVoice *voice,
                                    int trapType_wide)
{ MusyxU8 trapType = (MusyxU8)trapType_wide; /* skies: narrowed on entry, as on PowerPC */
    if (voice->prefix.trapAnyEvent != 0 &&
        voice->prefix.trapEventAddress[trapType] != 0) {
        voice->prefix.currentAddress =
            voice->prefix.trapEventCurrentAddress[trapType];
        voice->prefix.address = voice->prefix.trapEventAddress[trapType];
        voice->prefix.trapEventAddress[trapType] = 0;
        fn_80278260(voice);
        return 1;
    }
    return 0;
}

static inline MusyxU32 post_message(MusyxU32 voiceId, MusyxS32 message)
{
    MusyxSynthVoice *voice;

    voiceId = fn_80278E4C(voiceId);
    if (voiceId != 0xFFFFFFFF &&
        (voice = &lbl_80347CB0[voiceId & 0xFF])->messageCount < 4) {
        voice->messageCount++;
        voice->messageQueue[voice->messageWrite] = message;
        voice->messageWrite = (voice->messageWrite + 1) & 3;
        execute_trap(voice, 2);
        return 1;
    }
    return 0;
}

void fn_80276AD0(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU8 index;
    MusyxS32 message;
    MusyxU16 macro;

    message = get_variable_32(voice, (MusyxU8)(step->parameter[1] >> 8));

    if (!(MusyxU8)(step->parameter[0] >> 8)) {
        macro = (MusyxU16)(step->parameter[0] >> 16);
        if (macro != 0xFFFF) {
            for (index = 0; index < lbl_8032B388.voiceCount; index++) {
                if (lbl_80347CB0[index].prefix.address != 0 &&
                    macro == lbl_80347CB0[index].prefix.macroId) {
                    post_message(
                        lbl_80347CB0[index].prefix.voiceIdList->voiceId,
                        message);
                }
            }
        } else if (lbl_80347CB4 != 0) {
            lbl_80347CB4(voice->prefix.voiceIdList->voiceId, message);
        }
    } else {
        post_message(
            get_variable_32(voice, (MusyxU8)step->parameter[1]), message);
    }
}
