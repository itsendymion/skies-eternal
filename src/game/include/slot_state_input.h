/*
 * SlotStateInput: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SLOT_STATE_INPUT_H
#define SKIES_SLOT_STATE_INPUT_H

#include "guest.h"

typedef struct SlotStateInput {
    unsigned int header_00[3];
    GuestPtr records;
    GuestPtr field_10;
    unsigned int payload[14];
} SlotStateInput;

_Static_assert(__builtin_offsetof(SlotStateInput, header_00) == 0x0, "SlotStateInput +0x0");
_Static_assert(__builtin_offsetof(SlotStateInput, records) == 0xC, "SlotStateInput +0xC");
_Static_assert(__builtin_offsetof(SlotStateInput, field_10) == 0x10, "SlotStateInput +0x10");
_Static_assert(__builtin_offsetof(SlotStateInput, payload) == 0x14, "SlotStateInput +0x14");

#endif
