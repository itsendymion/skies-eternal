/*
 * Override for src/matching/fn_8027EFAC.c (MusyX salSynthSendMessage): reads the
 * voice's message user value from its host DspVoice member. Retail reads the word at
 * +0x18 of the voice; DSP voices have the host layout of DSPvoice (pointers are 8
 * bytes), where that is the middle of the `next` link.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns zero when no message callback is installed (lbl_80347D90, set by
 * hwSetMesgCallback fn_802836E8); otherwise calls it with the message and the
 * voice's callback user value and returns its result.
 */

#include "musyx_dspctrl_types.h"

typedef int (*Fn8027EFACCallback)(u32 value, u32 field);

extern Fn8027EFACCallback lbl_80347D90;

int fn_8027EFAC(u8 *object, u32 value) {
    if (lbl_80347D90 == 0) {
        return 0;
    }

    return lbl_80347D90(value, ((DspVoice *)object)->message_callback_user_value);
}
