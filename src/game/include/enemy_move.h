/*
 * A record of the enemy move table, enemy_moves: 0x24 bytes, retail layout, in .rodata.
 * The first 36 records are the spells; the enemy specials follow, move N at record
 * N + 36 (docs/game/battles.md; the fields are docs/modding/tables.md's "moves" table,
 * which cites the function that reads each one).
 */

#ifndef SKIES_ENEMY_MOVE_H
#define SKIES_ENEMY_MOVE_H

typedef struct EnemyMove {
    char name[0x14];                    /* +0x000 the name the battle shows */
    unsigned char value_14;             /* +0x014 0 on the spells */
    signed char spell;                  /* +0x015 1 for the spells, 0 for the enemy moves; the enemy AI reads it as an enable switch */
    unsigned char effect;               /* +0x016 the effect code (as in the magic table) */
    unsigned char targeting;            /* +0x017 how a target is chosen (battle_move_targeting_code) */
    short value_18;                     /* +0x018 the amount healed for the healing spells; for others a count or a summoned enemy */
    short power;                        /* +0x01A */
    signed char element;                /* +0x01C read as an element by the damage code */
    signed char physical;               /* +0x01D read as a physical or magical switch */
    signed char source_stat;            /* +0x01E which stat of the user the effect uses */
    signed char target_stat;            /* +0x01F which stat of the target resists it */
    signed char status;                 /* +0x020 the status it inflicts */
    signed char status_chance;          /* +0x021 */
    unsigned char pad_22[2];
} EnemyMove;

_Static_assert(sizeof(EnemyMove) == 0x24, "an enemy move is 0x24 bytes");

#endif
