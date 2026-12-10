#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoice *lbl_80347D28;

void fn_802781BC(MusyxSynthVoice *voice)
{
    MusyxSynthVoice *current;
    MusyxSynthVoice *previous;

    previous = 0;
    for (current = lbl_80347D28;
         current != 0 && current->prefix.wait < voice->prefix.wait;) {
        previous = current;
        current = (MusyxSynthVoice *)current->prefix.nextTimedMacro;
    }

    if (current == 0) {
        if (previous == 0) {
            lbl_80347D28 = voice;
            voice->prefix.nextTimedMacro = 0;
            voice->prefix.previousTimedMacro = 0;
        } else {
            previous->prefix.nextTimedMacro = &voice->prefix;
            voice->prefix.previousTimedMacro = &previous->prefix;
            voice->prefix.nextTimedMacro = 0;
        }
    } else {
        voice->prefix.nextTimedMacro = &current->prefix;
        if ((voice->prefix.previousTimedMacro =
                 current->prefix.previousTimedMacro) != 0) {
            current->prefix.previousTimedMacro->nextTimedMacro =
                &voice->prefix;
        } else {
            lbl_80347D28 = voice;
        }
        current->prefix.previousTimedMacro = &voice->prefix;
    }
}
