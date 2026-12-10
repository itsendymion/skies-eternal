#include "musyx_synth_voice_full_types.h"

extern MusyxU32 fn_8027A1BC(MusyxSynthVoice *voice);
extern void fn_80282318(int midi, int midiSet,
                        int note);
extern MusyxU32 fn_80273C68(MusyxSynthVoice *voice,
                            MusyxStep *step);

MusyxU32 fn_80274308(MusyxSynthVoice *voice, MusyxStep *step)
{
    if ((MusyxU8)(step->parameter[0] >> 24) == 0) {
        voice->currentNote +=
            (MusyxS8)(MusyxU8)(step->parameter[0] >> 8);
    } else {
        voice->currentNote =
            (MusyxU16)voice->originalNote +
            (MusyxS16)(MusyxS8)(MusyxU8)(step->parameter[0] >> 8);
    }

    voice->currentNote =
        (MusyxS16)voice->currentNote < 0
            ? 0
            : voice->currentNote > 0x7F
                  ? 0x7F
                  : voice->currentNote;
    voice->currentDetune =
        (MusyxS8)(step->parameter[0] >> 16);

    if (fn_8027A1BC(voice) != 0) {
        fn_80282318(voice->prefix.midiChannel,
                    voice->prefix.midiSet,
                    voice->currentNote);
    }
    step->parameter[0] = 4;
    return fn_80273C68(voice, step);
}
