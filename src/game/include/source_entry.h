/*
 * SourceEntry: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SOURCE_ENTRY_H
#define SKIES_SOURCE_ENTRY_H

typedef struct SourceEntry {
    unsigned int unk_00;
    unsigned int unk1_04;
    union { unsigned int duration_08; int duration_08_s32; };
} SourceEntry;

_Static_assert(__builtin_offsetof(SourceEntry, unk_00) == 0x0, "SourceEntry +0x0");
_Static_assert(__builtin_offsetof(SourceEntry, unk1_04) == 0x4, "SourceEntry +0x4");
_Static_assert(__builtin_offsetof(SourceEntry, duration_08) == 0x8, "SourceEntry +0x8");

#endif
