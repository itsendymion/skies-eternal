/*
 * StreamFile: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_STREAM_FILE_H
#define SKIES_STREAM_FILE_H

typedef struct StreamFile {
    unsigned char pad_00[0x34];
    unsigned int length;
    unsigned char tail_38[0x4];
} StreamFile;

_Static_assert(__builtin_offsetof(StreamFile, length) == 0x34, "StreamFile +0x34");

#endif
