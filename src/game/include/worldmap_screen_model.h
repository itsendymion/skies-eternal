/*
 * WorldmapScreenModel: what worldmap_screen_model points at.
 * The world map screen's model, loaded with its textures
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto worldmap_screen_model itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_WORLDMAP_SCREEN_MODEL_H
#define SKIES_WORLDMAP_SCREEN_MODEL_H

#include "guest.h"

typedef struct WorldmapScreenModel {
    unsigned char pad_00[0x4];
    GuestPtr level1_04;
} WorldmapScreenModel;

_Static_assert(__builtin_offsetof(WorldmapScreenModel, level1_04) == 0x4, "worldmap_screen_model +0x4");

#endif
