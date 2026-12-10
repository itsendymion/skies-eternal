#include "musyx_synth_voice_full_types.h"

extern MusyxStep *fn_802737A0(int macroId);
extern void fn_802789E4(MusyxSynthVoice *voice);
extern void fn_80279548(MusyxSynthVoice *voice);

MusyxU32 fn_80273F58(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxStep *address;

    if ((address =
             fn_802737A0((MusyxU16)(step->parameter[0] >> 16))) != 0) {
        voice->prefix.callStackIndex =
            (voice->prefix.callStackIndex + 1) & 3;
        voice->prefix.callStack[voice->prefix.callStackIndex].address =
            voice->prefix.address;
        voice->prefix.callStack[voice->prefix.callStackIndex].currentAddress =
            voice->prefix.currentAddress;
        if (++voice->prefix.callStackEntryCount > 4) {
            voice->prefix.callStackEntryCount = 4;
        }

        voice->prefix.address = address;
        voice->prefix.currentAddress =
            address + (MusyxU16)step->parameter[1];
        return 0;
    }

    fn_802789E4(voice);
    fn_80279548(voice);
    return 1;
}
