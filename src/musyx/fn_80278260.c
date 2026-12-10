#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoicePrefix *lbl_80347D2C;
extern MusyxSynthVoicePrefix *lbl_80347D28;
extern MusyxU64 lbl_80347D20;
extern void fn_8026C640(MusyxSynthVoice *voice);

void fn_80278260(MusyxSynthVoice *voice)
{
    if (voice->prefix.macroState == 0) {
        return;
    }

    if (voice->prefix.wait != 0) {
        if (voice->prefix.wait != (MusyxU64)-1) {
            if (voice->prefix.previousTimedMacro == 0) {
                lbl_80347D28 = voice->prefix.nextTimedMacro;
            } else {
                voice->prefix.previousTimedMacro->nextTimedMacro =
                    voice->prefix.nextTimedMacro;
            }

            if (voice->prefix.nextTimedMacro != 0) {
                voice->prefix.nextTimedMacro->previousTimedMacro =
                    voice->prefix.previousTimedMacro;
            }
        }

        fn_8026C640(voice);
        voice->prefix.wait = 0;
        voice->prefix.waitTime = lbl_80347D20;
        voice->prefix.controlFlags &= ~0x40004;
    }

    if ((voice->prefix.nextActiveMacro = lbl_80347D2C) != 0) {
        lbl_80347D2C->previousActiveMacro = &voice->prefix;
    }
    voice->prefix.previousActiveMacro = 0;
    lbl_80347D2C = &voice->prefix;
    voice->prefix.macroState = 0;
}
