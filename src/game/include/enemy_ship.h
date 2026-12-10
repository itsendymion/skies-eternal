/*
 * An enemy ship's template: ship_templates, 45 records of 0x78 bytes, retail layout, in
 * .rodata (docs/modding/tables.md, enemy_ships and ship_weapon).
 * ship_record_init_from_template copies one into a ship battle's ship record.
 */

#ifndef SKIES_ENEMY_SHIP_H
#define SKIES_ENEMY_SHIP_H

#include "ship_table.h"

/* One of the ship's weapons (0x0A bytes); an empty one is all 0xFF. */
typedef struct EnemyShipWeapon {
    short kind;                         /* +0x00 0 cannon, 1 gun, 2 torpedo, 3 special (the disc's values) */
    short attack;                       /* +0x02 the damage it deals (ship_card_effect_accumulate_damage) */
    short value_04;                     /* +0x04 */
    short hit;                          /* +0x06 the hit rate ship_roll_card_miss rolls against */
    short value_08;                     /* +0x08 */
} EnemyShipWeapon;

typedef struct EnemyShip {
    char name[0x14];                    /* +0x00 */
    int hp;                             /* +0x14 */
    short luck;                         /* +0x18 the six stats, named as ship_record_init_from_template copies them */
    short mp;                           /* +0x1A */
    short attack;                       /* +0x1C */
    short defense;                      /* +0x1E */
    short will;                         /* +0x20 */
    short speed;                        /* +0x22 */
    short elements[6];                  /* +0x24 the six element ratings (10 normal) */
    EnemyShipWeapon weapons[4];         /* +0x30 */
    short values_58[6];                 /* +0x58 */
    int experience;                     /* +0x64 the experience reward (apply_ship) */
    int gold;                           /* +0x68 the gold reward */
    ShipTableDrop drops[3];             /* +0x6C the item drops {id, count} */
} EnemyShip;

_Static_assert(sizeof(EnemyShip) == 0x78, "an enemy ship template is 0x78 bytes");

#endif
