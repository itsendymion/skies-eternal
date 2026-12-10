#include "musyx_dspctrl_types.h"

void fn_8027EFF0(DspVoice *voice, int studio_wide)
{ u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    if (voice->state != 0) {
        fn_8027F090(voice);
        voice->changed[0] |= 0x20;
    }

    voice->post_break = 0;
    if ((voice->next = lbl_8033A598[studio].voice_root) != 0) {
        voice->next->previous = voice;
    }

    voice->previous = 0;
    lbl_8033A598[studio].voice_root = voice;
    voice->startup_break = 0;
    voice->state = 1;
    voice->studio = studio;
}
