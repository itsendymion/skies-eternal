#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoicePrefix *lbl_80347D2C;
extern MusyxSynthVoicePrefix *lbl_80347D28;
extern MusyxU64 lbl_80347D20;

void fn_80278368(MusyxSynthVoice *voice, MusyxS32 newState)
{
    if (voice->prefix.macroState == newState) {
        return;
    }

    if (voice->prefix.macroState == 0) {
        if (voice->prefix.previousActiveMacro == 0) {
            lbl_80347D2C = voice->prefix.nextActiveMacro;
        } else {
            voice->prefix.previousActiveMacro->nextActiveMacro =
                voice->prefix.nextActiveMacro;
        }

        if (voice->prefix.nextActiveMacro != 0) {
            voice->prefix.nextActiveMacro->previousActiveMacro =
                voice->prefix.previousActiveMacro;
        }
    }

    if (newState == 2) {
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

            voice->prefix.wait = 0;
            voice->prefix.waitTime = lbl_80347D20;
            voice->prefix.controlFlags &= ~0x40004;
        }
    }

    voice->prefix.macroState = newState;
}
