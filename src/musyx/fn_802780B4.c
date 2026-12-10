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

void fn_802780B4(MusyxSynthVoice *voice, MusyxU32 state)
{
    if (state != 0) {
        voice->prefix.controlFlags |= 0x10000000000ULL;
    } else {
        if (voice->prefix.address != 0 &&
            (voice->prefix.controlFlags & 0x40000000000ULL)) {
            if (!execute_trap(voice, 0) &&
                (voice->prefix.controlFlags & 4)) {
                fn_80278260(voice);
            }
        }

        voice->prefix.controlFlags &=
            ~(0x10000000000ULL | 0x40000000000ULL);
    }
}
