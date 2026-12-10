#include "musyx_dspctrl_types.h"

void fn_8027F090(DspVoice *voice)
{
    if (voice->state == 0) {
        return;
    }

    if (voice->previous != 0) {
        voice->previous->next = voice->next;
    } else {
        lbl_8033A598[voice->studio].voice_root = voice->next;
    }

    if (voice->next != 0) {
        voice->next->previous = voice->previous;
    }

    voice->state = 0;
}
