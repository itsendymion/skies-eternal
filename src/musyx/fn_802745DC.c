#include "musyx_synth_voice_full_types.h"

extern void fn_80283418(MusyxU32 *time);
extern void fn_80283428(MusyxU32 *time, MusyxSynthVoice *voice);

void fn_802745DC(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU32 time;
    MusyxS8 keyRange;
    MusyxS8 centRange;

    if ((MusyxU8)(step->parameter[0] >> 24) & 3) {
        voice->prefix.controlFlags |= 0x4000;
    } else {
        voice->prefix.controlFlags &= ~0x4000ULL;
    }

    time = (MusyxU16)(step->parameter[1] >> 16);
    if ((MusyxU8)(step->parameter[1] >> 8) & 1) {
        fn_80283418(&time);
    } else {
        fn_80283428(&time, voice);
    }

    if (time) {
        voice->prefix.controlFlags |= 0x2000;
        voice->vibratoPeriod = time;

        keyRange = (MusyxS8)(step->parameter[0] >> 8);
        centRange = (MusyxS8)(step->parameter[0] >> 16);

        if (keyRange < 0) {
            if (centRange < 0) {
                voice->vibratoCentRange = -centRange;
            } else {
                voice->vibratoCentRange = centRange;
            }

            voice->vibratoKeyRange = -keyRange;
            voice->vibratoCurrentTime =
                voice->vibratoPeriod / 2;
        } else {
            if (centRange < 0) {
                if (keyRange == 0) {
                    voice->vibratoCentRange = -centRange;
                    voice->vibratoCurrentTime =
                        voice->vibratoPeriod / 2;
                } else {
                    --keyRange;
                    voice->vibratoCentRange = 100 - centRange;
                    voice->vibratoCurrentTime = 0;
                }
            } else {
                voice->vibratoCentRange = centRange;
                voice->vibratoCurrentTime = 0;
            }
            voice->vibratoKeyRange = keyRange;
        }
    } else {
        voice->prefix.controlFlags &= ~0x2000ULL;
    }
}
