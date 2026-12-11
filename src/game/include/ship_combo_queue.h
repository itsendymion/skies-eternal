/*
 * ShipComboQueue: what ship_combo_queue points at.
 * The command combinations' timed input queue (a 0x1D8-byte block): ten slots, the 31-entry track list, +0x00 a flag, +0x06 repeats
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto ship_combo_queue itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SHIP_COMBO_QUEUE_H
#define SKIES_SHIP_COMBO_QUEUE_H

typedef struct ShipComboQueue {
    union { int count_00; unsigned int count_00_u32; };
    unsigned short field_04;
    union { short counter; unsigned short counter_u16; };
    unsigned int elapsed;
    unsigned short index;
    unsigned short field_0E;
    unsigned int count;
    unsigned char tail_14[0x1C4];
} ShipComboQueue;

_Static_assert(__builtin_offsetof(ShipComboQueue, count_00) == 0x0, "ship_combo_queue +0x0");
_Static_assert(__builtin_offsetof(ShipComboQueue, field_04) == 0x4, "ship_combo_queue +0x4");
_Static_assert(__builtin_offsetof(ShipComboQueue, counter) == 0x6, "ship_combo_queue +0x6");
_Static_assert(__builtin_offsetof(ShipComboQueue, elapsed) == 0x8, "ship_combo_queue +0x8");
_Static_assert(__builtin_offsetof(ShipComboQueue, index) == 0xC, "ship_combo_queue +0xC");
_Static_assert(__builtin_offsetof(ShipComboQueue, field_0E) == 0xE, "ship_combo_queue +0xE");
_Static_assert(__builtin_offsetof(ShipComboQueue, count) == 0x10, "ship_combo_queue +0x10");

#endif
