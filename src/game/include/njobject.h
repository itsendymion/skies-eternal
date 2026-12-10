/*
 * A Ninja object tree's node and the chunk model it points at, at their retail
 * layout (model file data: the addresses in them are guest addresses, decision 0008).
 */

#ifndef SKIES_NJOBJECT_H
#define SKIES_NJOBJECT_H

#include "guest.h"

/* A node of an object tree (0x38 bytes). */
typedef struct NjObject {
    unsigned int flags; /* 1, 2, 4: no position, rotation, scale; 8 hidden; 0x10 no children;
                           0x20 angle order; 0x40 no motion; 0x400 quaternion */
    GuestPtr model;
    float pos[3];
    union {
        signed int angles[3];
        float quat[3];
    } rot;
    float scale[3];
    GuestPtr child;
    GuestPtr next;
    float quat_w;
} NjObject;

_Static_assert(sizeof(NjObject) == 0x38, "an object node keeps its retail 0x38 bytes");

/* A chunk model (0x18 bytes): its vertex chunks, its strip chunks and a bounding sphere. */
typedef struct NjChunkModel {
    GuestPtr vlist;
    GuestPtr plist;
    float center[3];
    float radius;
} NjChunkModel;

_Static_assert(sizeof(NjChunkModel) == 0x18, "a chunk model keeps its retail 0x18 bytes");

#endif
