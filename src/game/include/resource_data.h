/*
 * ResourceData: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_RESOURCE_DATA_H
#define SKIES_RESOURCE_DATA_H

#include "guest.h"

typedef struct ResourceData {
    unsigned char pad_00[0x17A];
    unsigned short field_17A;
    unsigned char pad_17C[0x4C];
    unsigned int name_block;
    unsigned char pad_1CC[0x18];
    GuestPtr payload;
    unsigned char pad_1E8[0x7];
    signed char finished;
    unsigned char pad_1F0[0x4C];
    GuestPtr object;
} ResourceData;

_Static_assert(__builtin_offsetof(ResourceData, field_17A) == 0x17A, "ResourceData +0x17A");
_Static_assert(__builtin_offsetof(ResourceData, name_block) == 0x1C8, "ResourceData +0x1C8");
_Static_assert(__builtin_offsetof(ResourceData, payload) == 0x1E4, "ResourceData +0x1E4");
_Static_assert(__builtin_offsetof(ResourceData, finished) == 0x1EF, "ResourceData +0x1EF");
_Static_assert(__builtin_offsetof(ResourceData, object) == 0x23C, "ResourceData +0x23C");

#endif
