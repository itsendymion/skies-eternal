/*
 * FieldPuzzleMessageBlock: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_PUZZLE_MESSAGE_BLOCK_H
#define SKIES_FIELD_PUZZLE_MESSAGE_BLOCK_H

#include "guest.h"

typedef struct FieldPuzzleMessageBlock {
    union { unsigned int field_00; float field_00_f32; };
    union { float y_04; unsigned int y_04_u32; };
    union { GuestPtr field_08; float field_08_f32; int field_08_s32; };
    GuestPtr payload;
    unsigned int field_10;
    unsigned int enabled;
    union { unsigned short identifier; short identifier_s16; };
    unsigned short field_1A;
    union { GuestPtr sub; float sub_f32; int sub_s32; };
    unsigned char value_20;
    unsigned char value_21;
    unsigned char value_22;
    unsigned char value_23;
    union { float rate; unsigned int rate_u32; };
    union { unsigned int selector; int selector_s32; float selector_f32; };
    union { unsigned int continuation; float continuation_f32; };
    union { float field_30; unsigned int field_30_u32; };
    union { float amount; unsigned int amount_u32; };
    float value_38;
    float value_3C;
    float value_40;
    float value_44;
    float value_48;
    unsigned char pad_4C[0x4];
    float value_50;
    unsigned short value_54;
    unsigned short value_56;
    float value_58;
    float value_5C;
    float value_60;
    float value_64;
    float value_68;
    float value_6C;
    float value_70;
    float value_74;
    unsigned char pad_78[0x8];
    unsigned int value_80;
    unsigned char pad_84[0x4];
    GuestPtr value_88;
    float value_8C;
    float value_90;
    float value_94;
    unsigned int value_98;
    float value_9C;
    float value_A0;
    float value_A4;
    unsigned int value_A8;
    float value_AC;
    float value_B0;
    float value_B4;
    unsigned int value_B8;
    float value_BC;
    float value_C0;
    float value_C4;
    unsigned int value_C8;
    float value_CC;
    unsigned int value_D0;
    unsigned int value_D4;
} FieldPuzzleMessageBlock;

_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, field_00) == 0x0, "FieldPuzzleMessageBlock +0x0");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, y_04) == 0x4, "FieldPuzzleMessageBlock +0x4");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, field_08) == 0x8, "FieldPuzzleMessageBlock +0x8");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, payload) == 0xC, "FieldPuzzleMessageBlock +0xC");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, field_10) == 0x10, "FieldPuzzleMessageBlock +0x10");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, enabled) == 0x14, "FieldPuzzleMessageBlock +0x14");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, identifier) == 0x18, "FieldPuzzleMessageBlock +0x18");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, field_1A) == 0x1A, "FieldPuzzleMessageBlock +0x1A");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, sub) == 0x1C, "FieldPuzzleMessageBlock +0x1C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_20) == 0x20, "FieldPuzzleMessageBlock +0x20");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_21) == 0x21, "FieldPuzzleMessageBlock +0x21");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_22) == 0x22, "FieldPuzzleMessageBlock +0x22");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_23) == 0x23, "FieldPuzzleMessageBlock +0x23");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, rate) == 0x24, "FieldPuzzleMessageBlock +0x24");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, selector) == 0x28, "FieldPuzzleMessageBlock +0x28");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, continuation) == 0x2C, "FieldPuzzleMessageBlock +0x2C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, field_30) == 0x30, "FieldPuzzleMessageBlock +0x30");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, amount) == 0x34, "FieldPuzzleMessageBlock +0x34");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_38) == 0x38, "FieldPuzzleMessageBlock +0x38");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_3C) == 0x3C, "FieldPuzzleMessageBlock +0x3C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_40) == 0x40, "FieldPuzzleMessageBlock +0x40");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_44) == 0x44, "FieldPuzzleMessageBlock +0x44");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_48) == 0x48, "FieldPuzzleMessageBlock +0x48");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_50) == 0x50, "FieldPuzzleMessageBlock +0x50");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_54) == 0x54, "FieldPuzzleMessageBlock +0x54");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_56) == 0x56, "FieldPuzzleMessageBlock +0x56");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_58) == 0x58, "FieldPuzzleMessageBlock +0x58");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_5C) == 0x5C, "FieldPuzzleMessageBlock +0x5C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_60) == 0x60, "FieldPuzzleMessageBlock +0x60");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_64) == 0x64, "FieldPuzzleMessageBlock +0x64");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_68) == 0x68, "FieldPuzzleMessageBlock +0x68");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_6C) == 0x6C, "FieldPuzzleMessageBlock +0x6C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_70) == 0x70, "FieldPuzzleMessageBlock +0x70");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_74) == 0x74, "FieldPuzzleMessageBlock +0x74");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_80) == 0x80, "FieldPuzzleMessageBlock +0x80");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_88) == 0x88, "FieldPuzzleMessageBlock +0x88");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_8C) == 0x8C, "FieldPuzzleMessageBlock +0x8C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_90) == 0x90, "FieldPuzzleMessageBlock +0x90");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_94) == 0x94, "FieldPuzzleMessageBlock +0x94");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_98) == 0x98, "FieldPuzzleMessageBlock +0x98");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_9C) == 0x9C, "FieldPuzzleMessageBlock +0x9C");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_A0) == 0xA0, "FieldPuzzleMessageBlock +0xA0");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_A4) == 0xA4, "FieldPuzzleMessageBlock +0xA4");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_A8) == 0xA8, "FieldPuzzleMessageBlock +0xA8");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_AC) == 0xAC, "FieldPuzzleMessageBlock +0xAC");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_B0) == 0xB0, "FieldPuzzleMessageBlock +0xB0");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_B4) == 0xB4, "FieldPuzzleMessageBlock +0xB4");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_B8) == 0xB8, "FieldPuzzleMessageBlock +0xB8");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_BC) == 0xBC, "FieldPuzzleMessageBlock +0xBC");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_C0) == 0xC0, "FieldPuzzleMessageBlock +0xC0");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_C4) == 0xC4, "FieldPuzzleMessageBlock +0xC4");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_C8) == 0xC8, "FieldPuzzleMessageBlock +0xC8");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_CC) == 0xCC, "FieldPuzzleMessageBlock +0xCC");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_D0) == 0xD0, "FieldPuzzleMessageBlock +0xD0");
_Static_assert(__builtin_offsetof(FieldPuzzleMessageBlock, value_D4) == 0xD4, "FieldPuzzleMessageBlock +0xD4");

#endif
