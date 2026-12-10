#include "musyx_synth_voice_full_types.h"

extern void fn_80283418(MusyxU32 *time);
extern void fn_80283428(MusyxU32 *time, MusyxSynthVoice *voice);
extern void fn_8028161C(int controller, int midi,
                        int midiSet, int value);
extern MusyxU16 fn_80281E38(int controller, int midi,
                            int midiSet);
extern void fn_8026A8BC(MusyxSynthVoice *voice);

void fn_80276598(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU32 time;

    voice->portamentoType = step->parameter[0] >> 16;
    time = (MusyxU16)(step->parameter[1] >> 16);
    if (((MusyxU8)(step->parameter[1] >> 8) & 1) != 0) {
        fn_80283418(&time);
    } else {
        fn_80283428(&time, voice);
    }

    voice->portamentoDuration = time;

    switch ((MusyxU8)(step->parameter[0] >> 8)) {
    case 0:
        if (voice->prefix.midiChannel != 0xFF) {
            fn_8028161C(0x41, voice->prefix.midiChannel,
                        voice->prefix.midiSet, 0);
        }

        voice->prefix.controlFlags &= ~0x400;
        return;
    case 1:
        if (voice->prefix.midiChannel != 0xFF) {
            fn_8028161C(0x41, voice->prefix.midiChannel,
                        voice->prefix.midiSet, 0x7F);
        }
    initialize_portamento:
        if ((voice->prefix.controlFlags & 0x400) == 0) {
            fn_8026A8BC(voice);
        }
        voice->prefix.controlFlags |= 0x400;
        break;
    case 2:
        if (voice->prefix.midiChannel != 0xFF &&
            fn_80281E38(0x41, voice->prefix.midiChannel,
                        voice->prefix.midiSet) > 8064) {
            goto initialize_portamento;
        }
        break;
    }
}
