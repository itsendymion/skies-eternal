/*
 * The usable item table item_records: 80 records of 0x24 bytes in retail .data, for item
 * ids 0x0F0 to 0x13F (crystals, boxes, seeds, fish, the treasures to sell), so the record
 * of item id is item_records[id - 0xF0]. The menus, the shops, the battle's item commands
 * and the ship battle read it; config/game_tables.json describes the same record for the
 * table exporter (its "items" table, with the evidence for each field, which is where these
 * names come from; a member still named by its offset is not worked out).
 *
 * The record holds only bytes and halfwords, so its host layout is retail's: the loader
 * swaps the halfwords at +0x18, +0x1C, +0x20 and +0x22 (config/retail_data.json). The
 * halfword at +0x1A is 0 in every record and nothing reads it, so it stays bytes here and
 * is not swapped, as before.
 */
#ifndef SKIES_ITEM_RECORD_H
#define SKIES_ITEM_RECORD_H

typedef struct ItemRecord {
    char name[0x11];             /* the name the menus show, NUL-terminated */
    unsigned char usable;        /* where it can be used: bit 2 the battle item menu, 1 the ship battle, 4 the inventory query */
    signed char effect;          /* what using it does: the effect code the magic table shares */
    unsigned char target;        /* who it targets: the code the magic table shares */
    signed char value_14;        /* 100 for most items, the box's number for boxes; read as a chance; not worked out */
    unsigned char sell_percent;  /* item_price_scale */
    unsigned char sort_by_kind;  /* inventory_compare_second_key */
    unsigned char sort_by_name;  /* inventory_compare_first_key */
    unsigned short price;        /* item_base_price */
    unsigned char pad_1A[2];
    short power;                 /* how much it heals or hurts */
    signed char value_1E;        /* read as an element or category by the damage code; not worked out */
    signed char value_1F;        /* read as a physical or magical switch; not worked out */
    short status;                /* the status it inflicts or cures */
    short status_chance;         /* the percent chance of the status */
} ItemRecord;

_Static_assert(sizeof(ItemRecord) == 0x24, "an item record is 0x24 bytes");

/* 80 records, item ids 0xF0 on; the bound is left out (decision 0034). */
extern ItemRecord item_records[];

#endif
