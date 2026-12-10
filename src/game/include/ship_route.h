/*
 * The ship battle's route table ship_route_table[0x20] and its records. A HOST layout:
 * each route is {count, total, records}, 12 retail bytes and 16 host bytes with the
 * record pointer (ship_route_commit_selection's departure note); ship_selected_route
 * points at one route.
 *
 * A route's records are 0x58 bytes each, in retail layout: ship_route_entry_init_state
 * allocates four (0x160 bytes) and marks each free (-1 at +0x00 and +0x48),
 * ship_script_publish_parameter_record fills +0x00..+0x47 of one and
 * ship_script_place_enemy_action fills +0x48..+0x57, and ship_route_entries_allocate
 * resizes the array to count * 0x58.
 */
#ifndef SKIES_SHIP_ROUTE_H
#define SKIES_SHIP_ROUTE_H

typedef struct ShipRouteRecord {
    int index;                          /* +0x000 the record's index, -1 while free (ship_route_entry_init_state, ship_script_publish_parameter_record) */
    int duration;                       /* +0x004 frames the round lasts on the clock; the publisher adds it to the route's total */
    int start;                          /* +0x008 the frame the round starts at */
    int value_0C;                       /* +0x00C */
    int value_10;                       /* +0x010 */
    int value_14;                       /* +0x014 */
    int value_18;                       /* +0x018 */
    int value_1C;                       /* +0x01C */
    int ship_id;                        /* +0x020 the ship the round is with (enemy_ship_id; ship_crew_entry_find) */
    int value_24;                       /* +0x024 */
    int value_28;                       /* +0x028 */
    int value_2C;                       /* +0x02C */
    int value_30;                       /* +0x030 */
    float value_34;                     /* +0x034 */
    float value_38;                     /* +0x038 */
    float value_3C;                     /* +0x03C */
    float value_40;                     /* +0x040 */
    unsigned short value_44;            /* +0x044 */
    unsigned short value_46;            /* +0x046 */
    int kind_48;                        /* +0x048 the enemy action's kind, -1 while free (ship_script_place_enemy_action) */
    int mode_4C;                        /* +0x04C */
    int value_50;                       /* +0x050 */
    int extent_54;                      /* +0x054 */
} ShipRouteRecord;

_Static_assert(sizeof(ShipRouteRecord) == 0x58, "a route record keeps retail's 0x58 bytes");

typedef struct ShipRoute {
    int count;                          /* +0x000 how many records */
    int total;                          /* +0x004 the rounds' summed durations */
    ShipRouteRecord *records;           /* +0x008 the records, count x 0x58 retail bytes */
} ShipRoute;

#endif
