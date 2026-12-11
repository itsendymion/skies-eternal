/*
 * BattleEventFormation: what battle_event_formation points at.
 * The formation of an event battle, used when battle_setup has no formation
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto battle_event_formation itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_BATTLE_EVENT_FORMATION_H
#define SKIES_BATTLE_EVENT_FORMATION_H

typedef struct BattleEventFormation {
    unsigned char id_00;
    unsigned char group;
    unsigned char enemies[8];
} BattleEventFormation;

_Static_assert(__builtin_offsetof(BattleEventFormation, id_00) == 0x0, "battle_event_formation +0x0");
_Static_assert(__builtin_offsetof(BattleEventFormation, group) == 0x1, "battle_event_formation +0x1");
_Static_assert(__builtin_offsetof(BattleEventFormation, enemies) == 0x2, "battle_event_formation +0x2");

#endif
