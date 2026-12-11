/*
 * EightByteEntry: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EIGHT_BYTE_ENTRY_H
#define SKIES_EIGHT_BYTE_ENTRY_H

#include "guest.h"

typedef struct EightByteEntry {
    GuestPtr first_00;
    GuestPtr second_04;
} EightByteEntry;

_Static_assert(__builtin_offsetof(EightByteEntry, first_00) == 0x0, "EightByteEntry +0x0");
_Static_assert(__builtin_offsetof(EightByteEntry, second_04) == 0x4, "EightByteEntry +0x4");

#endif
