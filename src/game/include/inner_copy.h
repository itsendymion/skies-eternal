/*
 * InnerCopy: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_INNER_COPY_H
#define SKIES_INNER_COPY_H

typedef struct InnerCopy {
    unsigned char pad_00[0x8];
    int unk_08;
    unsigned char tail_0C[0x158];
} InnerCopy;

_Static_assert(__builtin_offsetof(InnerCopy, unk_08) == 0x8, "InnerCopy +0x8");

#endif
