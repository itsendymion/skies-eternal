/*
 * InventoryQueryEntry: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_INVENTORY_QUERY_ENTRY_H
#define SKIES_INVENTORY_QUERY_ENTRY_H

#include "guest.h"

typedef struct InventoryQueryEntry {
    int field_00;
    int result;
    unsigned char field_08;
    unsigned char field_09;
    signed char result_0A;
    union { unsigned char field_0B; signed char field_0B_s8; };
    union { GuestPtr field_0C; int field_0C_s32; };
    signed char field_10;
    unsigned char tail_11[0x7B];
} InventoryQueryEntry;

_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_00) == 0x0, "InventoryQueryEntry +0x0");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, result) == 0x4, "InventoryQueryEntry +0x4");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_08) == 0x8, "InventoryQueryEntry +0x8");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_09) == 0x9, "InventoryQueryEntry +0x9");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, result_0A) == 0xA, "InventoryQueryEntry +0xA");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_0B) == 0xB, "InventoryQueryEntry +0xB");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_0C) == 0xC, "InventoryQueryEntry +0xC");
_Static_assert(__builtin_offsetof(InventoryQueryEntry, field_10) == 0x10, "InventoryQueryEntry +0x10");

#endif
