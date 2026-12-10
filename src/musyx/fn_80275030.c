#include "musyx_synth_voice_full_types.h"

extern MusyxU8 *fn_80273974(int curve);

static inline MusyxU32 translate_volume(MusyxU32 volume,
                                        int curve_wide)
{ MusyxU16 curve = (MusyxU16)curve_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU8 *data;
    MusyxU32 low;
    MusyxU32 high;
    MusyxS32 delta;

    if (curve != 0xFFFF) {
        if ((data = fn_80273974(curve)) != 0) {
            high = (volume >> 16) & 0xFFFF;
            low = volume & 0xFFFF;

            if (high < 0x7F) {
                delta = low * (data[high + 1] - data[high]);
                volume = delta + ((MusyxU16)data[high] << 16);
            } else {
                volume = data[high] << 16;
            }
        }
    }

    return volume;
}

void fn_80275030(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU16 curve;
    MusyxU16 scale;

    scale = (MusyxU16)(MusyxU8)(step->parameter[0] >> 8);

    if ((MusyxU8)(step->parameter[1] >> 8) == 0) {
        voice->volume = (voice->volume * scale) / 0x7F;
    } else {
        voice->volume = (voice->originalVolume * scale) / 0x7F;
    }
    voice->volume +=
        (MusyxU8)(step->parameter[0] >> 16) << 16;
    if (voice->volume > 0x7F0000) {
        voice->volume = 0x7F0000;
    }

    curve = (MusyxU8)(step->parameter[0] >> 24);
    curve |= (MusyxU16)((MusyxU8)step->parameter[1]) << 8;

    voice->volume = translate_volume(voice->volume, curve);
    voice->prefix.controlFlags |= 0x100000000000ULL;
}
