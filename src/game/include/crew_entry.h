/*
 * The ship-battle crew table ship_crew_entries: eight 0x14-byte retail entries, filled by
 * ship_crew_entry_register and looked up by id through ship_crew_entry_find/ship_route_mode_select_and_update. Each entry starts
 * with a host task pointer, so on the host the fields after it sit four bytes later
 * than retail (the units that declare the entry agree: ship_route_entries_register, ship_route_timeline_frame,
 * ship_entry_index_by_id, ship_entry_register_value, ship_crew_subtract_hit). This names the host entry for the units that
 * reach a field of a looked-up entry at its raw retail offset.
 */

#ifndef SKIES_OVERRIDE_CREW_ENTRY_H
#define SKIES_OVERRIDE_CREW_ENTRY_H

/* The ship actor a crew entry's task runs: its id at +0x17A (what the entries are looked
 * up by: ship_crew_entry_find) and its field record at +0x1C8, a guest address. */
typedef struct CrewShipActor {
    unsigned char pad_000[0x17A];
    unsigned short id_17A;
    unsigned char pad_17C[0x4C];
    unsigned int record_1C8;
} CrewShipActor;

/* A crew entry's task: a host task whose first slot holds the ship actor. */
typedef struct CrewTask {
    unsigned char pad_00[0x24];
    CrewShipActor *actor_24;
} CrewTask;

typedef struct CrewEntry {
    CrewTask *task_00;
    unsigned short flags_04; /* status flags (ship_crew_status_flags; ship_crew_subtract_hit tests 0xA0) */
    unsigned short pad_06;
    int value_08;   /* the ship's current value (ship_crew_subtract_hit adds the damage) */
    int maximum_0C;
    int index_10;   /* the ship-battle command index (ship_route_entries_register) */
} CrewEntry;

_Static_assert(__builtin_offsetof(CrewEntry, flags_04) == 0x04 + (sizeof(void *) - 4), "retail +0x04");
_Static_assert(__builtin_offsetof(CrewEntry, value_08) == 0x08 + (sizeof(void *) - 4), "retail +0x08");
_Static_assert(__builtin_offsetof(CrewEntry, index_10) == 0x10 + (sizeof(void *) - 4), "retail +0x10");

#endif
