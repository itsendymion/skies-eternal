/*
 * BattleResult: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_BATTLE_RESULT_H
#define SKIES_BATTLE_RESULT_H

typedef struct BattleResult {
    int exp_00;
    int gold;
    int total_08;
    short field_0C;
    unsigned char field_0E;
    unsigned char pad_0F;
    short field_10;
    unsigned char field_12;
    unsigned char pad_13;
    short field_14;
    unsigned char field_16;
    unsigned char pad_17;
    short mode;
    unsigned char pad_1A[0x6];
    void *field_1C_20;
    unsigned char tail_28[0x110];
} BattleResult;

_Static_assert(__builtin_offsetof(BattleResult, exp_00) == 0x0, "BattleResult +0x0");
_Static_assert(__builtin_offsetof(BattleResult, gold) == 0x4, "BattleResult +0x4");
_Static_assert(__builtin_offsetof(BattleResult, total_08) == 0x8, "BattleResult +0x8");
_Static_assert(__builtin_offsetof(BattleResult, field_0C) == 0xC, "BattleResult +0xC");
_Static_assert(__builtin_offsetof(BattleResult, field_0E) == 0xE, "BattleResult +0xE");
_Static_assert(__builtin_offsetof(BattleResult, pad_0F) == 0xF, "BattleResult +0xF");
_Static_assert(__builtin_offsetof(BattleResult, field_10) == 0x10, "BattleResult +0x10");
_Static_assert(__builtin_offsetof(BattleResult, field_12) == 0x12, "BattleResult +0x12");
_Static_assert(__builtin_offsetof(BattleResult, pad_13) == 0x13, "BattleResult +0x13");
_Static_assert(__builtin_offsetof(BattleResult, field_14) == 0x14, "BattleResult +0x14");
_Static_assert(__builtin_offsetof(BattleResult, field_16) == 0x16, "BattleResult +0x16");
_Static_assert(__builtin_offsetof(BattleResult, pad_17) == 0x17, "BattleResult +0x17");
_Static_assert(__builtin_offsetof(BattleResult, mode) == 0x18, "BattleResult +0x18");
_Static_assert(__builtin_offsetof(BattleResult, field_1C_20) == 0x20, "BattleResult +0x20");

#endif
