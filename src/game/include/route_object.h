/*
 * RouteObject: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_OBJECT_H
#define SKIES_ROUTE_OBJECT_H

#include "guest.h"

typedef struct RouteObject {
    unsigned char pad_00[0x4];
    unsigned int field_04;
    unsigned char pad_08[0x24];
    unsigned int field_2C;
    unsigned char pad_30[0x8];
    unsigned char position[12];
    unsigned char rotation[12];
    unsigned char scale[148];
    GuestPtr model;
    GuestPtr field_E8;
    unsigned char pad_EC[0x14];
    GuestPtr field_100;
    unsigned char pad_104[0x6A];
    unsigned short field_16E;
    unsigned char pad_170[0x6];
    unsigned short field_176;
    unsigned short selector;
    unsigned short field_17A;
    unsigned int field_17C;
    unsigned char pad_180[0x3C];
    GuestPtr resource;
    unsigned char pad_1C0[0x8];
    GuestPtr backref;
} RouteObject;

_Static_assert(__builtin_offsetof(RouteObject, field_04) == 0x4, "RouteObject +0x4");
_Static_assert(__builtin_offsetof(RouteObject, field_2C) == 0x2C, "RouteObject +0x2C");
_Static_assert(__builtin_offsetof(RouteObject, position) == 0x38, "RouteObject +0x38");
_Static_assert(__builtin_offsetof(RouteObject, rotation) == 0x44, "RouteObject +0x44");
_Static_assert(__builtin_offsetof(RouteObject, scale) == 0x50, "RouteObject +0x50");
_Static_assert(__builtin_offsetof(RouteObject, model) == 0xE4, "RouteObject +0xE4");
_Static_assert(__builtin_offsetof(RouteObject, field_E8) == 0xE8, "RouteObject +0xE8");
_Static_assert(__builtin_offsetof(RouteObject, field_100) == 0x100, "RouteObject +0x100");
_Static_assert(__builtin_offsetof(RouteObject, field_16E) == 0x16E, "RouteObject +0x16E");
_Static_assert(__builtin_offsetof(RouteObject, field_176) == 0x176, "RouteObject +0x176");
_Static_assert(__builtin_offsetof(RouteObject, selector) == 0x178, "RouteObject +0x178");
_Static_assert(__builtin_offsetof(RouteObject, field_17A) == 0x17A, "RouteObject +0x17A");
_Static_assert(__builtin_offsetof(RouteObject, field_17C) == 0x17C, "RouteObject +0x17C");
_Static_assert(__builtin_offsetof(RouteObject, resource) == 0x1BC, "RouteObject +0x1BC");
_Static_assert(__builtin_offsetof(RouteObject, backref) == 0x1C8, "RouteObject +0x1C8");

#endif
