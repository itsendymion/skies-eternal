/*
 * BoardCandidate: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_BOARD_CANDIDATE_H
#define SKIES_BOARD_CANDIDATE_H

typedef struct BoardCandidate {
    signed char index_00;
    unsigned char pad_01[0x3];
    int distance;
    int cost;
} BoardCandidate;

_Static_assert(__builtin_offsetof(BoardCandidate, index_00) == 0x0, "BoardCandidate +0x0");
_Static_assert(__builtin_offsetof(BoardCandidate, distance) == 0x4, "BoardCandidate +0x4");
_Static_assert(__builtin_offsetof(BoardCandidate, cost) == 0x8, "BoardCandidate +0x8");

#endif
