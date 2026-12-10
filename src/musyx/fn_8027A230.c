#include "musyx_synth_voice_types.h"

extern MusyxU8 lbl_80339588[];
extern MusyxU8 lbl_803395C8[][16];

void fn_8027A230(MusyxSynthVoicePrefix *voice)
{
    MusyxU32 index;

    if (voice->voiceId != 0xFFFFFFFF && voice->midiChannel != 0xFF) {
        index = voice->voiceId & 0xFF;
        if (voice->midiSet == 0xFF) {
            lbl_80339588[index] = index;
        } else {
            lbl_803395C8[voice->midiSet][voice->midiChannel] = index;
        }
    }
}
