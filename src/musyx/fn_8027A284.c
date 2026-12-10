#include "musyx_synth_voice_types.h"

extern MusyxU8 lbl_80339588[];
extern MusyxU8 lbl_803395C8[][16];

void fn_8027A284(MusyxSynthVoicePrefix *voice)
{
    MusyxU32 index;

    if (voice->voiceId != 0xFFFFFFFF && voice->midiChannel != 0xFF) {
        index = voice->voiceId & 0xFF;
        if (voice->midiSet == 0xFF) {
            if (lbl_80339588[index] == index) {
                lbl_80339588[index] = 0xFF;
            }
        } else if (lbl_803395C8[voice->midiSet][voice->midiChannel] == index) {
            lbl_803395C8[voice->midiSet][voice->midiChannel] = 0xFF;
        }
    }
}
