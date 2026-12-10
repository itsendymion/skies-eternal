#include "musyx_synth_voice_full_types.h"

extern MusyxU64 lbl_80347D20;

extern MusyxU16 fn_802832CC(void);
extern void fn_80283418(MusyxU32 *time);
extern void fn_80283428(MusyxU32 *time, MusyxSynthVoice *voice);
extern MusyxU32 fn_802836C8(MusyxU8 voice);
extern void fn_802781BC(MusyxSynthVoice *voice);
extern void fn_80278368(MusyxSynthVoice *voice, MusyxS32 state);

MusyxU32 fn_80273C68(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU32 converted;
    MusyxU32 duration;

    if ((duration = (MusyxU16)(step->parameter[1] >> 16))) {
        if ((MusyxU8)(step->parameter[0] >> 8) & 1) {
            if (voice->prefix.controlFlags & 8) {
                if (!(voice->prefix.controlFlags & 0x10000000000ULL)) {
                    return 0;
                }
                voice->prefix.controlFlags |= 0x40000000000ULL;
            }
            voice->prefix.controlFlags |= 4;
        } else {
            voice->prefix.controlFlags &= ~4ULL;
        }

        if ((MusyxU8)(step->parameter[0] >> 24) & 1) {
            if (!(voice->prefix.controlFlags & 0x20) &&
                !fn_802836C8((MusyxU8)voice->prefix.voiceId)) {
                return 0;
            }
            voice->prefix.controlFlags |= 0x40000;
        } else {
            voice->prefix.controlFlags &= ~0x40000ULL;
        }

        if ((MusyxU8)(step->parameter[0] >> 16) & 1) {
            duration = fn_802832CC() % duration;
        }

        if (duration != 0xFFFF) {
            if ((converted =
                     (((MusyxU8)(step->parameter[1] >> 8) & 1) != 0))) {
                fn_80283418(&duration);
            } else {
                fn_80283428(&duration, voice);
            }

            if (converted != 0) {
                if ((MusyxU8)step->parameter[1] & 1) {
                    voice->prefix.wait =
                        voice->prefix.macroStartTime + duration;
                } else {
                    voice->prefix.wait = lbl_80347D20 + duration;
                }
            } else {
                if ((MusyxU8)step->parameter[1] & 1) {
                    voice->prefix.wait = duration;
                } else {
                    voice->prefix.wait =
                        voice->prefix.waitTime + duration;
                }
            }

            if (!(voice->prefix.wait > lbl_80347D20)) {
                voice->prefix.waitTime = voice->prefix.wait;
                voice->prefix.wait = 0;
            }
        } else {
            voice->prefix.wait = (MusyxU64)-1;
        }

        if (voice->prefix.wait != 0) {
            if (voice->prefix.wait != (MusyxU64)-1) {
                fn_802781BC(voice);
            }
            fn_80278368(voice, 1);
            return 1;
        }
    }

    return 0;
}
