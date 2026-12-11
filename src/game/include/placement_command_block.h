/*
 * PlacementCommandBlock: the record at placement_command_block.
 * The placement command block: kind, ground, six values
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto placement_command_block itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_PLACEMENT_COMMAND_BLOCK_H
#define SKIES_PLACEMENT_COMMAND_BLOCK_H

typedef struct PlacementCommandBlock {
    int kind;
    int value_04;
    float value_08;
    float value_0C;
    float value_10;
    float value_14;
    float value_18;
    float value_1C;
} PlacementCommandBlock;

_Static_assert(__builtin_offsetof(PlacementCommandBlock, kind) == 0x0, "placement_command_block +0x0");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_04) == 0x4, "placement_command_block +0x4");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_08) == 0x8, "placement_command_block +0x8");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_0C) == 0xC, "placement_command_block +0xC");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_10) == 0x10, "placement_command_block +0x10");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_14) == 0x14, "placement_command_block +0x14");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_18) == 0x18, "placement_command_block +0x18");
_Static_assert(__builtin_offsetof(PlacementCommandBlock, value_1C) == 0x1C, "placement_command_block +0x1C");

#endif
