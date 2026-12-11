/*
 * ClimbEndVolume: what climb_end_volume points at.
 * The end volume (route resource, heap) the player last reached while climbing a ladder, rope or bars; kept after he leaves it
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto climb_end_volume itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_CLIMB_END_VOLUME_H
#define SKIES_CLIMB_END_VOLUME_H

#include "guest.h"

typedef struct ClimbEndVolume {
    unsigned char pad_00[0x4];
    GuestPtr owner;
    unsigned char pad_08[0xA];
    unsigned short index;
    unsigned char pad_14[0xC];
    GuestPtr heading_20;
} ClimbEndVolume;

_Static_assert(__builtin_offsetof(ClimbEndVolume, owner) == 0x4, "climb_end_volume +0x4");
_Static_assert(__builtin_offsetof(ClimbEndVolume, index) == 0x12, "climb_end_volume +0x12");
_Static_assert(__builtin_offsetof(ClimbEndVolume, heading_20) == 0x20, "climb_end_volume +0x20");

#endif
