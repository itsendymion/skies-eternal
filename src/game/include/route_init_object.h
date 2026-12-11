/*
 * RouteInitObject: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_INIT_OBJECT_H
#define SKIES_ROUTE_INIT_OBJECT_H

#include "guest.h"

typedef struct RouteInitObject {
    unsigned char pad_00[0x4];
    int state_04;
    int active;
    float value_0C;
    float value_10;
    int index;
    int count;
    unsigned char pad_1C[0x10];
    int mode;
    int unk_30;
    int unk_34;
    unsigned char pad_38[0x18];
    float x_50;
    float y_54;
    float z_58;
    unsigned char pad_5C[0xA8];
    float value_104;
    unsigned char pad_108[0x4];
    float value_10C;
    unsigned char pad_110[0x5A];
    unsigned char value_16A;
    unsigned char value_16B;
    unsigned char pad_16C[0x24];
    float frame;
    unsigned char pad_194[0x14];
    float speed;
    unsigned char pad_1AC[0xB0];
    GuestPtr value_25C;
    GuestPtr value_260;
} RouteInitObject;

_Static_assert(__builtin_offsetof(RouteInitObject, state_04) == 0x4, "RouteInitObject +0x4");
_Static_assert(__builtin_offsetof(RouteInitObject, active) == 0x8, "RouteInitObject +0x8");
_Static_assert(__builtin_offsetof(RouteInitObject, value_0C) == 0xC, "RouteInitObject +0xC");
_Static_assert(__builtin_offsetof(RouteInitObject, value_10) == 0x10, "RouteInitObject +0x10");
_Static_assert(__builtin_offsetof(RouteInitObject, index) == 0x14, "RouteInitObject +0x14");
_Static_assert(__builtin_offsetof(RouteInitObject, count) == 0x18, "RouteInitObject +0x18");
_Static_assert(__builtin_offsetof(RouteInitObject, mode) == 0x2C, "RouteInitObject +0x2C");
_Static_assert(__builtin_offsetof(RouteInitObject, unk_30) == 0x30, "RouteInitObject +0x30");
_Static_assert(__builtin_offsetof(RouteInitObject, unk_34) == 0x34, "RouteInitObject +0x34");
_Static_assert(__builtin_offsetof(RouteInitObject, x_50) == 0x50, "RouteInitObject +0x50");
_Static_assert(__builtin_offsetof(RouteInitObject, y_54) == 0x54, "RouteInitObject +0x54");
_Static_assert(__builtin_offsetof(RouteInitObject, z_58) == 0x58, "RouteInitObject +0x58");
_Static_assert(__builtin_offsetof(RouteInitObject, value_104) == 0x104, "RouteInitObject +0x104");
_Static_assert(__builtin_offsetof(RouteInitObject, value_10C) == 0x10C, "RouteInitObject +0x10C");
_Static_assert(__builtin_offsetof(RouteInitObject, value_16A) == 0x16A, "RouteInitObject +0x16A");
_Static_assert(__builtin_offsetof(RouteInitObject, value_16B) == 0x16B, "RouteInitObject +0x16B");
_Static_assert(__builtin_offsetof(RouteInitObject, frame) == 0x190, "RouteInitObject +0x190");
_Static_assert(__builtin_offsetof(RouteInitObject, speed) == 0x1A8, "RouteInitObject +0x1A8");
_Static_assert(__builtin_offsetof(RouteInitObject, value_25C) == 0x25C, "RouteInitObject +0x25C");
_Static_assert(__builtin_offsetof(RouteInitObject, value_260) == 0x260, "RouteInitObject +0x260");

#endif
