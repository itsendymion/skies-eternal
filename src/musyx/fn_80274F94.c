#include "musyx_synth_voice_full_types.h"

extern void fn_80283418(MusyxU32 *time);

static inline void setup_panning(MusyxSynthVoice *voice,
                                 MusyxStep *step, int index_wide)
{ MusyxU8 index = (MusyxU8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 width;
    MusyxU32 milliseconds;

    voice->panTime[index] =
        width = (MusyxU16)(step->parameter[0] >> 16);
    fn_80283418(&voice->panTime[index]);
    milliseconds = (MusyxS8)step->parameter[1];
    voice->panning[index] =
        (MusyxU8)(step->parameter[0] >> 8) << 16;
    voice->panTarget[index] =
        voice->panning[index] + milliseconds * 0x10000;
    if (voice->panTime[index] != 0) {
        voice->panDelta[index] =
            (MusyxS32)(milliseconds << 16) / width;
    } else {
        voice->panDelta[index] =
            (MusyxS32)(milliseconds << 16);
    }

    voice->prefix.controlFlags |= 0x200000000000ULL;
}

void fn_80274F94(MusyxSynthVoice *voice, MusyxStep *step)
{
    setup_panning(voice, step, 1);
}
