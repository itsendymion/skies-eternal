/*
 * RouteResourceNode: what collision_volume_list points at.
 * The collision volume list's head
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto collision_volume_list itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_COLLISION_VOLUME_LIST_H
#define SKIES_COLLISION_VOLUME_LIST_H

typedef struct RouteResourceNode {
    unsigned char pad_00[0x10];
    unsigned short mask;
    unsigned short id_12;
    short status;
    unsigned char pad_16[0x1A];
    unsigned int next;
} RouteResourceNode;

_Static_assert(__builtin_offsetof(RouteResourceNode, mask) == 0x10, "collision_volume_list +0x10");
_Static_assert(__builtin_offsetof(RouteResourceNode, id_12) == 0x12, "collision_volume_list +0x12");
_Static_assert(__builtin_offsetof(RouteResourceNode, status) == 0x14, "collision_volume_list +0x14");
_Static_assert(__builtin_offsetof(RouteResourceNode, next) == 0x30, "collision_volume_list +0x30");

#endif
