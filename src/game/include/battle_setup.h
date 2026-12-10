/*
 * The battle's set-up, battle_setup (0xD8 bytes of .bss): the three values the field
 * publishes when a battle starts (docs/game/random-encounters.md: the event, -1 when it
 * is not an event battle, the formation and the stage number), then each of the twelve
 * slots' place on the board.
 */

#ifndef SKIES_BATTLE_SETUP_H
#define SKIES_BATTLE_SETUP_H

/* A slot's place on the board (battle_board_place_all_pieces, battle_board_create_grid_piece
 * and battle_piece_try_move_footprint write it; battle_enemy_character_task and
 * battle_actor_find_target_position read it). */
typedef struct BattlePlacement {
    unsigned char pad_00;
    signed char cell_x;      /* the board cell, 1 to 9 */
    signed char cell_y;
    unsigned char pad_03;
    float x;                 /* the cell's world position */
    float z;
    int facing;              /* the facing, a 16-bit turn (0 or 0x8000 when placed) */
} BattlePlacement;

typedef struct BattleSetup {
    short event;             /* the event battle, -1 for none */
    short formation;         /* the formation, -1 when an event sets the members */
    short stage;             /* the stage number (the arena's s%03d files) */
    unsigned char pad_06[0x12];
    BattlePlacement slots[12];
} BattleSetup;

_Static_assert(sizeof(BattlePlacement) == 0x10, "a placement is 0x10 bytes");
_Static_assert(sizeof(BattleSetup) == 0xD8, "battle_setup is 0xD8 retail bytes");
_Static_assert(__builtin_offsetof(BattleSetup, slots) == 0x18, "the placements start at retail +0x18");

#endif
