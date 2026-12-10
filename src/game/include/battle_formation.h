/*
 * battle_formation: the battle's formation buffer, 0x26 bytes (a pointer, allocated by
 * battle_setup_members_and_formation and cleared to 0xFF): the formation number and
 * group, then where each of the twelve slots starts on the board. An event battle's row
 * is copied in as it is (docs/modding/tables.md, board_start); a random encounter's
 * formation fills the enemy kinds of slots 4 to 11.
 */

#ifndef SKIES_BATTLE_FORMATION_H
#define SKIES_BATTLE_FORMATION_H

typedef struct BattleFormationSlot {
    unsigned char kind;                 /* +0x00 an enemy slot's kind (epevent.evp's table, or the .enp's); 255 an empty slot, or for slots 0 to 3 an unplaced one */
    signed char x;                      /* +0x01 the starting column, or -1 for a random free one */
    signed char y;                      /* +0x02 the starting row */
} BattleFormationSlot;

typedef struct BattleFormation {
    signed char formation;              /* +0x00 the formation number */
    unsigned char group;                /* +0x01 */
    BattleFormationSlot slots[12];      /* +0x02 */
} BattleFormation;

_Static_assert(sizeof(BattleFormation) == 0x26, "the formation buffer is 0x26 bytes");

#endif
