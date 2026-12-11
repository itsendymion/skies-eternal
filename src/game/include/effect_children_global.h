/*
 * EffectChildrenGlobal: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_CHILDREN_GLOBAL_H
#define SKIES_EFFECT_CHILDREN_GLOBAL_H

typedef struct EffectChildrenGlobal {
    union { int previous_route_id; unsigned int previous_route_id_u32; };
    int route_id;
    union { unsigned char route_letter; signed char route_letter_s8; };
    unsigned char pad_09[0x7F];
    int flags_88;
} EffectChildrenGlobal;

_Static_assert(__builtin_offsetof(EffectChildrenGlobal, previous_route_id) == 0x0, "EffectChildrenGlobal +0x0");
_Static_assert(__builtin_offsetof(EffectChildrenGlobal, route_id) == 0x4, "EffectChildrenGlobal +0x4");
_Static_assert(__builtin_offsetof(EffectChildrenGlobal, route_letter) == 0x8, "EffectChildrenGlobal +0x8");
_Static_assert(__builtin_offsetof(EffectChildrenGlobal, flags_88) == 0x88, "EffectChildrenGlobal +0x88");

#endif
