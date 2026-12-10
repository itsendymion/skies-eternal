#include "musyx_synth_voice_full_types.h"

extern MusyxU16 fn_802832CC(void);
extern MusyxU32 fn_8027A1BC(MusyxSynthVoice *voice);
extern void fn_80282318(int midi, int midiSet,
                        int note);
extern MusyxU32 fn_80273C68(MusyxSynthVoice *voice,
                            MusyxStep *step);

static inline MusyxU32 set_key(MusyxSynthVoice *voice,
                               MusyxStep *step)
{
    voice->currentNote =
        (MusyxU8)(step->parameter[0] >> 8) & 0x7F;
    voice->currentDetune =
        (MusyxS8)(step->parameter[0] >> 16);
    if (fn_8027A1BC(voice) != 0) {
        fn_80282318(voice->prefix.midiChannel,
                    voice->prefix.midiSet,
                    voice->currentNote & 0xFF);
    }
    step->parameter[0] = 4;
    return fn_80273C68(voice, step);
}

void fn_802753D0(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU8 firstKey;
    MusyxU8 lastKey;
    MusyxU8 temporary;
    MusyxS32 firstIndex;
    MusyxS32 lastIndex;
    MusyxU8 detune;

    if (!(MusyxU8)(step->parameter[1] >> 8)) {
        firstKey = step->parameter[0] >> 8;
        lastKey = step->parameter[0] >> 24;
        if (firstKey > lastKey) {
            temporary = firstKey;
            firstKey = lastKey;
            lastKey = temporary;
        }
    } else {
        firstIndex =
            voice->currentNote -
            (MusyxU8)(step->parameter[0] >> 8);
        lastIndex =
            voice->currentNote +
            (MusyxU8)(step->parameter[0] >> 24);

        firstKey =
            firstIndex < 0
                ? 0
                : firstIndex > 127 ? 127 : firstIndex;
        lastKey =
            lastIndex < 0
                ? 0
                : lastIndex > 127 ? 127 : lastIndex;
    }

    if ((MusyxU8)step->parameter[1]) {
        detune = (fn_802832CC() % 201) - 100;
    } else {
        detune = (MusyxU8)(step->parameter[0] >> 16);
    }

    step->parameter[0] =
        ((MusyxU8)detune << 16) | 0x19 |
        ((firstKey +
          (fn_802832CC() % ((lastKey - firstKey) + 1))) *
         0x100);
    step->parameter[1] = 0;
    set_key(voice, step);
}
