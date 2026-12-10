#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoice *lbl_80347CB0;

extern MusyxU32 fn_802790E8(
    int priority,
    int maxVoices,
    MusyxU32 allocationId,
    int effectsVoice
);
extern void fn_802789E4(MusyxSynthVoicePrefix *voice);
extern MusyxU32 fn_802836C8(MusyxU32 voice);
extern void fn_802838B8(MusyxU32 voice);
extern void fn_80278368(MusyxSynthVoicePrefix *voice, MusyxS32 state);
extern void fn_80278E9C(MusyxSynthVoicePrefix *voice, int priority);

MusyxU32 fn_802799AC(int priority_wide)
{ MusyxU8 priority = (MusyxU8)priority_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 voice;

    voice = fn_802790E8(priority, 0xFF, 0xFFFF, 1);
    if (voice != 0xFFFFFFFF) {
        lbl_80347CB0[voice].prefix.blocked = 1;
        lbl_80347CB0[voice].prefix.effectsVoice = 1;
        lbl_80347CB0[voice].prefix.allocationId = 0xFFFF;
        fn_802789E4(&lbl_80347CB0[voice].prefix);
        lbl_80347CB0[voice].prefix.voiceId = voice | 0xFFFFFF00;

        if (fn_802836C8(voice)) {
            fn_802838B8(voice);
        }

        fn_80278368(&lbl_80347CB0[voice].prefix, 2);
        lbl_80347CB0[voice].prefix.address = 0;
        fn_80278E9C(&lbl_80347CB0[voice].prefix, priority);
    }

    return voice;
}
