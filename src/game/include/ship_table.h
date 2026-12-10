/*
 * The ship-battle table ship_battle_table, retail layout (decision 0008). ship_battle_create_table
 * allocates it as one 0xAB4-byte block, and about 45 decomp units read it at raw retail
 * offsets: side flags +0x00/+0x02, the busy halfword +0x04, the count byte +0x28, the
 * side flag bytes +0x29/+0x2A , 0x3E-byte card rows from +0x2C
 * (and the per-slot bytes from the base at stride 0x3E), 0x90-byte score records at
 * +0x124 and +0x5A4, and the side entry ship_battle_setup_sides copies out of +0xA24. The two side
 * pointers at +0x20 (the party's ship, party record shared_party_record + 0x238) and +0x24 (the
 * enemy's, ship_side_record_table) are therefore guest addresses (guest.h), read through HOST().
 * Before, the units that declare them put two 8-byte host pointers at +0x20..+0x2F, so
 * every field from +0x28 moved for some units and not for others, and the raw readers of
 * +0x24 (ship_card_effect_boost_gauge, ship_card_damage_roll, ship_card_effect_store_deficit) loaded a torn pointer.
 *
 * ShipBattleTable is the whole block.
 */

#ifndef SKIES_OVERRIDE_SHIP_TABLE_H
#define SKIES_OVERRIDE_SHIP_TABLE_H

#include "guest.h"

/* The block's size, as ship_battle_create_table allocates it. */
#define SHIP_TABLE_SIZE 0xAB4

/* One play in a score record (0x10 bytes). */
typedef struct ShipTablePlay {
    signed char kind_00;                /* +0x00 the play's kind; ship_battle_setup_sides turns the first 0 into 8 */
    signed char side_01;                /* +0x01 0 in the first side entry's first play when the party acts first (ship_battle_setup_sides) */
    unsigned char byte_02;
    unsigned char byte_03;
    unsigned char byte_04;
    unsigned char byte_05;
    unsigned char byte_06;
    signed char state_07;               /* +0x07 */
    short value_08;
    short value_0A;
    int value_0C;
} ShipTablePlay;

/* A score record (0x90 bytes): eight per side from +0x124 and +0x5A4, one at +0xA24. */
typedef struct ShipTableScore {
    short count_00;
    short value_02;
    unsigned char pad_04[4];
    int value_08;
    int value_0C;
    ShipTablePlay plays[8];
} ShipTableScore;

/* One side's card in a row (0x18 bytes). */
typedef struct ShipTableCard {
    signed char kind_00;
    unsigned char byte_01;
    signed char slot_02;
    signed char element_03;
    unsigned char byte_04;
    signed char type_05;
    short index_06;
    signed char target_08;
    unsigned char byte_09;
    unsigned char pad_0A[2];
    short value_0C;
    short flags_0E;
    short cost_10;
    short value_12;
    short value_14;
    unsigned char byte_16;
    unsigned char byte_17;
} ShipTableCard;

/* A card row (0x3E bytes): four from +0x2C. */
typedef struct ShipTableRow {
    short result;                       /* +0x000 ship_card_score_clash's result for the row: 1 the party's card resolves first */
    short status;                       /* +0x002 the row's outcome: 2 the party's ship sank, 1 the enemy's sank and the next ship loaded */
    short value_04;                     /* +0x004 */
    short value_06;                     /* +0x006 */
    short value_08;                     /* +0x008 */
    short value_0A;                     /* +0x00A */
    short value_0C;                     /* +0x00C */
    ShipTableCard sides[2];             /* +0x00E */
} ShipTableRow;

typedef struct ShipTableDrop {
    short id;
    short count;
} ShipTableDrop;

typedef struct ShipBattleTable {
    short party_status;                 /* +0x000 the party's status bits; ship_timed_effects_step clears them as effects run out; bit 3 voids the side's card (its play scores 0) */
    short enemy_status;                 /* +0x002 the same for the enemy */
    short phase;                        /* +0x004 the battle's phase: 1 a ship loaded, 2 the party ran, 3 the party's ship sank (ship_apply_slot_score, ship_party_play_card) */
    ShipTableDrop drops[4];             /* +0x006 the enemy ship's item drops {id, count} (ship_apply_slot_score's apply_ship; the reward screen reads them) */
    unsigned char pad_16[2];
    int experience;                     /* +0x018 the enemy ship's experience reward */
    int money;                          /* +0x01C the enemy ship's gold reward (skies_rates_gold) */
    GuestPtr party_ship;                /* +0x020 guest address of the party's ship record (shared_party_record + 0x238) */
    GuestPtr enemy_ship;                /* +0x024 guest address of the enemy's ship record */
    signed char count_28;               /* +0x028 */
    unsigned char party_effects;        /* +0x029 the party side's effect flags, set by the card effects (ship_card_effect_side_flag_*; bit 0 the gauge boost) */
    unsigned char enemy_effects;        /* +0x02A the same for the enemy side */
    unsigned char pad_2B;
    ShipTableRow rows[4];               /* +0x02C */
    ShipTableScore scores_124[8];       /* +0x124 */
    ShipTableScore scores_5A4[8];       /* +0x5A4 */
    ShipTableScore score_A24;           /* +0xA24 */
} ShipBattleTable;

_Static_assert(sizeof(ShipTablePlay) == 0x10, "a play is 0x10 retail bytes");
_Static_assert(sizeof(ShipTableScore) == 0x90, "a score record is 0x90 retail bytes");
_Static_assert(sizeof(ShipTableCard) == 0x18, "a row's card is 0x18 retail bytes");
_Static_assert(sizeof(ShipTableRow) == 0x3E, "a card row is 0x3E retail bytes");
_Static_assert(__builtin_offsetof(ShipBattleTable, party_ship) == 0x20, "side 0 is retail +0x20");
_Static_assert(__builtin_offsetof(ShipBattleTable, rows) == 0x2C, "the rows start at retail +0x2C");
_Static_assert(__builtin_offsetof(ShipBattleTable, scores_124) == 0x124, "the scores start at retail +0x124");
_Static_assert(__builtin_offsetof(ShipBattleTable, score_A24) == 0xA24, "the side entry is retail +0xA24");
_Static_assert(sizeof(ShipBattleTable) == SHIP_TABLE_SIZE, "the table is 0xAB4 retail bytes");

/* The side records at +0x20 and +0x24, as host pointers. */
#define SHIP_TABLE_SIDE_20(table) HOST(((ShipBattleTable *)(table))->party_ship)
#define SHIP_TABLE_SIDE_24(table) HOST(((ShipBattleTable *)(table))->enemy_ship)

#endif
