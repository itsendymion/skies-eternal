/*
 * The crew roster crew_records: 22 records of 0x24 bytes in retail .data, one for each crew
 * member Vyse can recruit, with what they add to the ship and their ship battle special.
 * The field menu's crew page, the ship's stats and the ship battle read it;
 * config/game_tables.json describes the same record for the table exporter (its "crew"
 * table, with the evidence it has for each field, which is where these names come from; a
 * member still named by its offset is not worked out).
 *
 * The record holds only bytes and halfwords, so its host layout is retail's: the loader
 * swaps the halfwords at +0x14 and +0x1C (config/retail_data.json). +0x20 to +0x23 are two
 * halfwords that nothing reads, so they stay bytes here and are not swapped, as before.
 */
#ifndef SKIES_CREW_RECORD_H
#define SKIES_CREW_RECORD_H

typedef struct CrewRecord {
    char name[0x11];             /* NUL-terminated; the crew page and the ship battle show it */
    unsigned char value_11;      /* 0 to 10, two crew each; the field menu reads it; not worked out */
    signed char bonus_stat;      /* the ship stat the crew member adds to (ship_stats: the bonus of that kind) */
    unsigned char pad_13;
    short bonus_value;           /* how much */
    signed char ship_effect;     /* their ship battle special's effect code, or -1 */
    signed char ship_sp;         /* its Spirit cost */
    signed char value_18;        /* the ship battle caps a Spirit value at it; not worked out */
    unsigned char pad_19[3];
    short power;                 /* the special's power (ship_card_apply_selector_amount) */
    signed char value_1E;
    signed char value_1F;
    unsigned char pad_20[4];
} CrewRecord;

_Static_assert(sizeof(CrewRecord) == 0x24, "a crew record is 0x24 bytes");

/* 22 records; the bound is left out (decision 0034). */
extern CrewRecord crew_records[];

#endif
