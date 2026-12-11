/*
 * FieldPersistentState: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_PERSISTENT_STATE_H
#define SKIES_FIELD_PERSISTENT_STATE_H

typedef struct FieldPersistentState {
    unsigned char pad_00[0x38];
    float field_38;
    float field_3C;
    float field_40;
    unsigned int field_44;
    unsigned int field_48;
    unsigned int field_4C;
    unsigned char pad_50[0x4];
    float field_54;
    float field_58;
    float field_5C;
    unsigned int field_60;
    unsigned int field_64;
    unsigned int field_68;
} FieldPersistentState;

_Static_assert(__builtin_offsetof(FieldPersistentState, field_38) == 0x38, "FieldPersistentState +0x38");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_3C) == 0x3C, "FieldPersistentState +0x3C");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_40) == 0x40, "FieldPersistentState +0x40");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_44) == 0x44, "FieldPersistentState +0x44");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_48) == 0x48, "FieldPersistentState +0x48");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_4C) == 0x4C, "FieldPersistentState +0x4C");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_54) == 0x54, "FieldPersistentState +0x54");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_58) == 0x58, "FieldPersistentState +0x58");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_5C) == 0x5C, "FieldPersistentState +0x5C");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_60) == 0x60, "FieldPersistentState +0x60");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_64) == 0x64, "FieldPersistentState +0x64");
_Static_assert(__builtin_offsetof(FieldPersistentState, field_68) == 0x68, "FieldPersistentState +0x68");

#endif
