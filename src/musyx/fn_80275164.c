#include "musyx_synth_voice_full_types.h"

extern MusyxU8 *fn_80273974(int curve);
extern void fn_80283418(MusyxU32 *time);
extern void fn_80283428(MusyxU32 *time, MusyxSynthVoice *voice);
extern MusyxS32 fn_80283470(MusyxU32 time);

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

static inline void calculate_envelope(MusyxSynthVoice *voice,
                                      MusyxStep *step,
                                      MusyxS32 startVolume)
{
    MusyxU32 targetVolume;
    MusyxU32 time;
    MusyxS32 milliseconds;
    MusyxU16 curve;

    time = (MusyxU16)(step->parameter[1] >> 16);

    if ((MusyxU8)(step->parameter[1] >> 8) & 1) {
        fn_80283418(&time);
    } else {
        fn_80283428(&time, voice);
    }

    milliseconds = fn_80283470(time);
    if (milliseconds == 0) {
        milliseconds = 1;
    }

    targetVolume =
        (voice->volume * (MusyxU8)(step->parameter[0] >> 8) >> 7);
    targetVolume +=
        (MusyxU8)(step->parameter[0] >> 16) << 16;

    if (targetVolume > 0x7F0000) {
        targetVolume = 0x7F0000;
    }

    curve = (MusyxU8)(step->parameter[0] >> 24);
    curve |= (MusyxU16)(MusyxU8)step->parameter[1] << 8;
    targetVolume = translate_volume(targetVolume, curve);

    voice->envelopeTarget = targetVolume;
    voice->envelopeCurrent = startVolume;
    voice->envelopeDelta =
        (MusyxS32)(targetVolume - startVolume) / milliseconds;
    voice->volume = startVolume;
    voice->prefix.controlFlags |= 0x8000;
}

void fn_80275164(MusyxSynthVoice *voice, MusyxStep *step)
{
    calculate_envelope(voice, step, voice->volume);
}
