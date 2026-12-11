/*
 * NodeCommandList: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_NODE_COMMAND_LIST_H
#define SKIES_NODE_COMMAND_LIST_H

#include "guest.h"

typedef struct NodeCommandList {
    signed char mode;
    signed char sub_mode;
    signed char byte_02;
    unsigned char ready;
    unsigned char pad_04[0x1];
    signed char count;
    unsigned char highlight;
    signed char element;
    int id_08;
    GuestPtr label;
    unsigned char tail_10[0x54];
} NodeCommandList;

_Static_assert(__builtin_offsetof(NodeCommandList, mode) == 0x0, "NodeCommandList +0x0");
_Static_assert(__builtin_offsetof(NodeCommandList, sub_mode) == 0x1, "NodeCommandList +0x1");
_Static_assert(__builtin_offsetof(NodeCommandList, byte_02) == 0x2, "NodeCommandList +0x2");
_Static_assert(__builtin_offsetof(NodeCommandList, ready) == 0x3, "NodeCommandList +0x3");
_Static_assert(__builtin_offsetof(NodeCommandList, count) == 0x5, "NodeCommandList +0x5");
_Static_assert(__builtin_offsetof(NodeCommandList, highlight) == 0x6, "NodeCommandList +0x6");
_Static_assert(__builtin_offsetof(NodeCommandList, element) == 0x7, "NodeCommandList +0x7");
_Static_assert(__builtin_offsetof(NodeCommandList, id_08) == 0x8, "NodeCommandList +0x8");
_Static_assert(__builtin_offsetof(NodeCommandList, label) == 0xC, "NodeCommandList +0xC");

#endif
