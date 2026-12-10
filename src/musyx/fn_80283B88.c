/*
 * Override for src/matching/fn_80283B88.c (MusyX hwSetPitch): indexes the voice array
 * as host DspVoice records. Retail views dspVoice (lbl_80347D8C) as 0xF4-byte records
 * with the changed words at +0x24, the pitch words at +0x38 and the last pitch slot
 * at +0xE4; the array has the host layout of DSPvoice, so those accesses landed in
 * other voices' fields.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Clamps the pitch to 0x3FFF and, unless it equals the value last set, stores it
 * (shifted left 4) in the current time slot (lbl_80347DB8, salTimeOffset), marks the
 * slot changed (8) and remembers the slot.
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DB8;

void fn_80283B88(s32 index, u32 value) {
    DspVoice *record;
    u32 shifted;

    record = &lbl_80347D8C[index];
    if ((u16)value >= 0x4000U) {
        value = 0x3FFF;
    }
    if (record->last_update.pitch != 0xFF) {
        shifted = ((u16)value) << 4;
        if (record->pitch[record->last_update.pitch] == shifted) {
            return;
        }
    }
    shifted = ((u16)value) << 4;
    record->pitch[lbl_80347DB8] = shifted;
    record->changed[lbl_80347DB8] |= 8;
    record->last_update.pitch = lbl_80347DB8;
}
