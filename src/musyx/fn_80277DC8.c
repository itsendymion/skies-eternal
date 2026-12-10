#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoice *lbl_80347D28;
extern MusyxSynthVoice *lbl_80347D2C;
extern MusyxU64 lbl_80347D20;

extern void fn_80276E70(MusyxSynthVoice *voice);
extern void fn_80278260(MusyxSynthVoice *voice);
extern MusyxU32 fn_802836C8(MusyxU8 voice);

static inline MusyxU32 has_hardware_event_trap(MusyxSynthVoice *voice)
{
    if (voice->prefix.trapAnyEvent != 0) {
        return voice->prefix.trapEventAddress[1] != 0;
    }
    return 0;
}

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

static inline void check_hardware_event_trap(MusyxSynthVoice *voice)
{
    if ((voice->prefix.controlFlags & 0x20) == 0 &&
        !fn_802836C8((MusyxU8)voice->prefix.voiceId)) {
        execute_trap(voice, 1);
    }
}

void fn_80277DC8(MusyxU32 deltaTime)
{
    MusyxSynthVoice *voice;
    MusyxSynthVoice *nextVoice;
    MusyxU64 wait;

    for (voice = lbl_80347D28;
         voice != 0 && voice->prefix.wait <= lbl_80347D20;) {
        nextVoice =
            (MusyxSynthVoice *)voice->prefix.nextTimedMacro;
        wait = voice->prefix.wait;
        fn_80278260(voice);
        voice->prefix.waitTime = wait;
        voice = nextVoice;
    }

    for (voice = lbl_80347D2C; voice != 0;
         voice = (MusyxSynthVoice *)voice->prefix.nextActiveMacro) {
        if (has_hardware_event_trap(voice) != 0) {
            check_hardware_event_trap(voice);
        }
        fn_80276E70(voice);
    }

    lbl_80347D20 += deltaTime;
}
