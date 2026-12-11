/*
 * CollisionMatchContext: the record at collision_match_context.
 * The collision match context: the active kind, the matched volumes and the lists' words
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto collision_match_context itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_COLLISION_MATCH_CONTEXT_H
#define SKIES_COLLISION_MATCH_CONTEXT_H

#include "guest.h"

typedef struct CollisionMatchContext {
    unsigned char pad_00[0xC];
    int active_type;
    GuestPtr left_node_10;
    unsigned int left_resource;
    int helper_type;
    GuestPtr right_node_1C;
    unsigned int right_resource;
} CollisionMatchContext;

_Static_assert(__builtin_offsetof(CollisionMatchContext, active_type) == 0xC, "collision_match_context +0xC");
_Static_assert(__builtin_offsetof(CollisionMatchContext, left_node_10) == 0x10, "collision_match_context +0x10");
_Static_assert(__builtin_offsetof(CollisionMatchContext, left_resource) == 0x14, "collision_match_context +0x14");
_Static_assert(__builtin_offsetof(CollisionMatchContext, helper_type) == 0x18, "collision_match_context +0x18");
_Static_assert(__builtin_offsetof(CollisionMatchContext, right_node_1C) == 0x1C, "collision_match_context +0x1C");
_Static_assert(__builtin_offsetof(CollisionMatchContext, right_resource) == 0x20, "collision_match_context +0x20");

#endif
