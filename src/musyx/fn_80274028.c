#include "musyx_synth_voice_full_types.h"

extern MusyxU16 fn_802832CC(void);
extern MusyxU32 fn_802836C8(MusyxU8 voice);

void fn_80274028(MusyxSynthVoice *voice, MusyxStep *step)
{
    if (voice->prefix.loopCount == 0) {
        if ((MusyxU8)(step->parameter[0] >> 16) & 1) {
            voice->prefix.loopCount =
                fn_802832CC() %
                (MusyxU16)(step->parameter[1] >> 16);
        } else {
            voice->prefix.loopCount = step->parameter[1] >> 16;
        }

        if (voice->prefix.loopCount == 0xFFFF) {
            goto skip;
        }
        ++voice->prefix.loopCount;
    } else if (voice->prefix.loopCount == 0xFFFF) {
        goto skip;
    }

    if (--voice->prefix.loopCount == 0) {
        return;
    }

skip:
    if (((MusyxU8)(step->parameter[0] >> 8) & 1) != 0 &&
        (voice->prefix.controlFlags & 0x10000000008ULL) == 8) {
        voice->prefix.loopCount = 0;
    } else if (((MusyxU8)(step->parameter[0] >> 24) & 1) &&
               (voice->prefix.controlFlags & 0x20) == 0 &&
               !fn_802836C8((MusyxU8)voice->prefix.voiceId)) {
        voice->prefix.loopCount = 0;
    } else {
        voice->prefix.currentAddress =
            voice->prefix.address +
            (MusyxU16)step->parameter[1];
    }
}
