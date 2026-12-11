/*
 * DiscoveryArchive: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_DISCOVERY_ARCHIVE_H
#define SKIES_DISCOVERY_ARCHIVE_H

typedef struct DiscoveryArchive {
    int pad_00;
    short count;
    short pad_06;
    unsigned char tail_08[0x20];
} DiscoveryArchive;

_Static_assert(__builtin_offsetof(DiscoveryArchive, pad_00) == 0x0, "DiscoveryArchive +0x0");
_Static_assert(__builtin_offsetof(DiscoveryArchive, count) == 0x4, "DiscoveryArchive +0x4");
_Static_assert(__builtin_offsetof(DiscoveryArchive, pad_06) == 0x6, "DiscoveryArchive +0x6");

#endif
