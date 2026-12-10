#include "musyx_synth_voice_full_types.h"

extern void fn_80278260(MusyxSynthVoice *voice);

static inline MusyxU32 execute_trap(MusyxSynthVoice *voice,
                                    int trapType_wide)
{ MusyxU8 trapType = (MusyxU8)trapType_wide; /* skies: narrowed on entry, as on PowerPC */
    if (voice->prefix.trapAnyEvent != 0 &&
        voice->prefix.trapEventAddress[trapType] != 0) {
        voice->prefix.currentAddress =
            voice->prefix.trapEventCurrentAddress[trapType];
        voice->prefix.address = voice->prefix.trapEventAddress[trapType];
        voice->prefix.trapEventAddress[trapType] = 0;
        fn_80278260(voice);
        return 1;
    }
    return 0;
}

void fn_80277F18(MusyxSynthVoice *voice)
{
    if (voice->prefix.macroState != 1) {
        return;
    }

    if (!execute_trap(voice, 1) &&
        (voice->prefix.controlFlags & 0x40000)) {
        fn_80278260(voice);
    }
}
