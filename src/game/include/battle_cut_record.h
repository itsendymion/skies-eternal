/*
 * BattleCutRecord: what battle_cut_record points at.
 * The camera cut's record (a pointer): the cut mode and its two values at +0x88, the cut actor's index at +0x94; null without a cut
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto battle_cut_record itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_BATTLE_CUT_RECORD_H
#define SKIES_BATTLE_CUT_RECORD_H

#include "vec3f.h"

#include "guest.h"

typedef struct BattleCutRecord {
    GuestPtr root_00;
    union { int active; unsigned int active_u32; };
    union { Vec3f rotation; float rotation_xyz[3]; };
    float value_14;
    float value_18;
    float value_1C;
    float height;
    union { Vec3f target; float target_xyz[3]; };
    unsigned char pad_30[0x4];
    float speed;
    unsigned char pad_38[0x4];
    union { float rate[3]; Vec3f rate_vec; };
    unsigned char pad_48[0x8];
    float roll;
    unsigned char pad_54[0xC];
    union { unsigned int phase; int phase_s32; };
    unsigned char pad_64[0x8];
    float fade_6C;
    int angle;
    unsigned char pad_74[0x4];
    float spin;
    union { unsigned int flags_7C; int flags_7C_s32; };
    short field_80;
    short lock;
    short field_84;
    short value_86;
    short phase_88;
    short lower;
    union { short upper; unsigned short upper_u16; };
    short command_8E;
    short index;
    short index_92;
    short view_94;
    unsigned char tail_96[0x2];
} BattleCutRecord;

_Static_assert(__builtin_offsetof(BattleCutRecord, root_00) == 0x0, "battle_cut_record +0x0");
_Static_assert(__builtin_offsetof(BattleCutRecord, active) == 0x4, "battle_cut_record +0x4");
_Static_assert(__builtin_offsetof(BattleCutRecord, rotation) == 0x8, "battle_cut_record +0x8");
_Static_assert(__builtin_offsetof(BattleCutRecord, value_14) == 0x14, "battle_cut_record +0x14");
_Static_assert(__builtin_offsetof(BattleCutRecord, value_18) == 0x18, "battle_cut_record +0x18");
_Static_assert(__builtin_offsetof(BattleCutRecord, value_1C) == 0x1C, "battle_cut_record +0x1C");
_Static_assert(__builtin_offsetof(BattleCutRecord, height) == 0x20, "battle_cut_record +0x20");
_Static_assert(__builtin_offsetof(BattleCutRecord, target) == 0x24, "battle_cut_record +0x24");
_Static_assert(__builtin_offsetof(BattleCutRecord, speed) == 0x34, "battle_cut_record +0x34");
_Static_assert(__builtin_offsetof(BattleCutRecord, rate) == 0x3C, "battle_cut_record +0x3C");
_Static_assert(__builtin_offsetof(BattleCutRecord, roll) == 0x50, "battle_cut_record +0x50");
_Static_assert(__builtin_offsetof(BattleCutRecord, phase) == 0x60, "battle_cut_record +0x60");
_Static_assert(__builtin_offsetof(BattleCutRecord, fade_6C) == 0x6C, "battle_cut_record +0x6C");
_Static_assert(__builtin_offsetof(BattleCutRecord, angle) == 0x70, "battle_cut_record +0x70");
_Static_assert(__builtin_offsetof(BattleCutRecord, spin) == 0x78, "battle_cut_record +0x78");
_Static_assert(__builtin_offsetof(BattleCutRecord, flags_7C) == 0x7C, "battle_cut_record +0x7C");
_Static_assert(__builtin_offsetof(BattleCutRecord, field_80) == 0x80, "battle_cut_record +0x80");
_Static_assert(__builtin_offsetof(BattleCutRecord, lock) == 0x82, "battle_cut_record +0x82");
_Static_assert(__builtin_offsetof(BattleCutRecord, field_84) == 0x84, "battle_cut_record +0x84");
_Static_assert(__builtin_offsetof(BattleCutRecord, value_86) == 0x86, "battle_cut_record +0x86");
_Static_assert(__builtin_offsetof(BattleCutRecord, phase_88) == 0x88, "battle_cut_record +0x88");
_Static_assert(__builtin_offsetof(BattleCutRecord, lower) == 0x8A, "battle_cut_record +0x8A");
_Static_assert(__builtin_offsetof(BattleCutRecord, upper) == 0x8C, "battle_cut_record +0x8C");
_Static_assert(__builtin_offsetof(BattleCutRecord, command_8E) == 0x8E, "battle_cut_record +0x8E");
_Static_assert(__builtin_offsetof(BattleCutRecord, index) == 0x90, "battle_cut_record +0x90");
_Static_assert(__builtin_offsetof(BattleCutRecord, index_92) == 0x92, "battle_cut_record +0x92");
_Static_assert(__builtin_offsetof(BattleCutRecord, view_94) == 0x94, "battle_cut_record +0x94");

#endif
