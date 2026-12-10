/*
 * The battle globals battle_state (0x1D0 bytes of .bss) at their retail layout
 * (decision 0010). About 266 decomp units read the block, each through its own partial
 * view; battle_field_state_reset clears 0x1D0 bytes, and the units that declare pointers in it would
 * move every later field on a 64-bit host. The block keeps retail's offsets
 * (config/data_layouts.json), and the words that hold addresses are guest addresses
 * (decision 0008, guest.h): an override reads one with HOST() and stores one with
 * GUEST(); a slot compared with 0 stays a plain compare. Units whose views have only
 * scalars before their first pointer (flags +0x6C, the grid, the counters) compile
 * unchanged.
 *
 * Evidence per field (decomp units):
 *   +0x000 next resource node id: battle_resource_allocate_lists (0x100), battle_resource_node_destroy.
 *   +0x008 the character task being loaded or acted on: battle_character_reload_model (a battle_piece_tasks
 *          piece task), battle_command_call_chara_task (a battle task); battle_character_create_object reads it as a parent.
 *   +0x00C, +0x010 the resource entry tables of damage.std (ARAM 5) and common.std
 *          (ARAM 6): battle_resource_load_common_tables (battle_resource_unpack_table), read by the match calls
 *          (battle_match_dispatch_list_nodes, battle_match_dispatch_with_selectors, battle_match_table_count, battle_resource_register_models, battle_record_apply_entry_30007).
 *   +0x014 the 9x9 battle grid of member indices: battle_field_state_reset, battle_actor_arrival_departure_phases.
 *   +0x068 the battle main task (battle_main_create_task) or the loader that holds the loader
 *          claim (battle_character_loader_task); battle_intro_task, battle_actor_may_start_action and battle_actor_choose_and_queue_command test it.
 *   +0x06C battle flags (bit 31 the loader claim, battle_registry_resources_loaded).
 *   +0x074, +0x07C, +0x084 two cached stream sample banks: size, heap buffer and
 *          name (battle_stv_load_task stores them; battle_stv_release_cached_bank, battle_reload_sample_banks, battle_command_crew_waza_task
 *          release them through sound_track_load_and_wait; battle_voice_is_ready tests them).
 *   +0x0C4 the deferred callback list (battle_deferred_queue_append appends, battle_deferred_queue_run runs and
 *          frees it); +0x0C8 the per-frame callback list (battle_frame_run_tasks). The list
 *          nodes are host heap records private to those units.
 *   +0x0CC two stream slots of 0x10 bytes, whose first word is a sound-manager stream
 *          handle (battle_voice_open_stream stores audio_stream_request_mode1_large's index + 0x10; audio_stream_start_by_handle,
 *          sound_handle_is_playing and sound_request_stop_by_id take it as a u32): not an address.
 *   +0x0EC battle scale (battle_field_state_reset); +0x0F0 the s16 match group filter
 *          (battle_match_set_group_filter writes it, battle_match_dispatch_entries reads it).
 *   +0x0F8..+0x104 files read ahead by battle_character_read_files_ahead / battle_command_call_chara_task: the model file that
 *          battle_model_load_by_path takes, the .std file battle_character_attach_records takes, the resource table
 *          battle_resource_load_character_table takes, and a file battle_archive_load_all_models consumes at once.
 *   +0x108 twelve cached resource entry tables and +0x138 their twelve name keys
 *          (battle_loader_read_registry_files_task writes them, porting rules "battle_loader_read_registry_files_task"; battle_resource_load_character_table).
 *   +0x168 the rumble channel and +0x16C..+0x170 the rumble packet (battle_rumble_packet_set,
 *          battle_rumble_refresh_availability, battle_rumble_packet_flush).
 *   +0x180, +0x184 the match trees built by battle_match_build_tree over the two entry tables
 *          (battle_resource_load_common_tables); +0x190 tested by battle_camera_idle_drift (no writer in the decomp).
 *   +0x194 ten input words, a timer and a cursor: battle_frame_end (battle_state_flags_all_set_for_row and
 *          battle_state_flags_clear read the words as u32 flags).
 *   +0x1C4 the count of live command tasks; +0x1CC command flags.
 */

#ifndef SKIES_OVERRIDE_BATTLE_GLOBALS_H
#define SKIES_OVERRIDE_BATTLE_GLOBALS_H

#include "guest.h"

/* +0x0CC: a cached stream (battle_voice_open_stream, battle_stream_stop_actor, battle_command_stream_set_task). */
typedef struct BattleGlobalsStream {
    unsigned int handle_00;       /* sound-manager stream handle, 0 when free */
    signed char selector_04;
    signed char variant_05;
    short first_06;
    short second_08;
    unsigned char pad_0A[6];
} BattleGlobalsStream;

typedef struct BattleGlobals {
    unsigned int next_resource_id;            /* +0x000 */
    unsigned char pad_04[4];
    GuestPtr current_character_task;          /* +0x008 a character task */
    GuestPtr damage_entries;                  /* +0x00C damage.std resource entries */
    GuestPtr common_entries;                  /* +0x010 common.std resource entries */
    signed char grid[9][9];                   /* +0x014 */
    unsigned char pad_65[3];
    GuestPtr main_task;                       /* +0x068 main task / loader claim holder */
    unsigned int flags;                       /* +0x06C */
    short count_70;                           /* +0x070 */
    signed char slot_72;                      /* +0x072 */
    unsigned char pad_73;
    unsigned int sample_bank_sizes[2];        /* +0x074 */
    GuestPtr sample_banks[2];                 /* +0x07C stream sample bank buffers */
    char sample_bank_names[2][0x20];          /* +0x084 */
    GuestPtr deferred_callbacks;              /* +0x0C4 deferred callback list */
    GuestPtr frame_callbacks;                 /* +0x0C8 per-frame callback list */
    BattleGlobalsStream streams[2];           /* +0x0CC */
    float scale;                              /* +0x0EC */
    short match_group_filter;                 /* +0x0F0 */
    unsigned char pad_F2[2];
    unsigned int actor_mask_F4;               /* +0x0F4 */
    GuestPtr read_ahead_model;                /* +0x0F8 read-ahead model file */
    GuestPtr read_ahead_std;                  /* +0x0FC read-ahead .std file */
    GuestPtr read_ahead_resources;            /* +0x100 read-ahead resource table */
    GuestPtr read_ahead_archive;              /* +0x104 read-ahead archive, consumed at once */
    GuestPtr cached_tables[12];               /* +0x108 cached resource entry tables */
    int cached_table_keys[12];                /* +0x138 their keys */
    unsigned int rumble_channel;              /* +0x168 rumble channel */
    unsigned char rumble_active;              /* +0x16C rumble packet */
    unsigned char rumble_level;
    signed char rumble_adjustment;
    unsigned char rumble_minimum;
    unsigned char rumble_maximum;
    unsigned char pad_171[0xF];
    GuestPtr damage_match_tree;               /* +0x180 match tree over damage_entries */
    GuestPtr common_match_tree;               /* +0x184 match tree over common_entries */
    unsigned int colour_188;                  /* +0x188 */
    unsigned char pad_18C[4];
    GuestPtr field_190;                       /* +0x190 */
    unsigned int input_history[10];           /* +0x194 input words */
    unsigned int input_timer;                 /* +0x1BC */
    unsigned int input_cursor;                /* +0x1C0 */
    int pending_command_tasks;                /* +0x1C4 live command tasks */
    short value_1C8;                          /* +0x1C8 */
    short value_1CA;                          /* +0x1CA */
    unsigned int command_flags;               /* +0x1CC */
} BattleGlobals;

_Static_assert(sizeof(BattleGlobalsStream) == 0x10, "a stream slot is 0x10 bytes");
_Static_assert(sizeof(BattleGlobals) == 0x1D0, "the battle globals keep their retail 0x1D0 bytes");
_Static_assert(__builtin_offsetof(BattleGlobals, current_character_task) == 0x08, "retail +0x08");
_Static_assert(__builtin_offsetof(BattleGlobals, damage_entries) == 0x0C, "retail +0x0C");
_Static_assert(__builtin_offsetof(BattleGlobals, common_entries) == 0x10, "retail +0x10");
_Static_assert(__builtin_offsetof(BattleGlobals, grid) == 0x14, "retail +0x14");
_Static_assert(__builtin_offsetof(BattleGlobals, main_task) == 0x68, "retail +0x68");
_Static_assert(__builtin_offsetof(BattleGlobals, flags) == 0x6C, "retail +0x6C");
_Static_assert(__builtin_offsetof(BattleGlobals, count_70) == 0x70, "retail +0x70");
_Static_assert(__builtin_offsetof(BattleGlobals, slot_72) == 0x72, "retail +0x72");
_Static_assert(__builtin_offsetof(BattleGlobals, sample_bank_sizes) == 0x74, "retail +0x74");
_Static_assert(__builtin_offsetof(BattleGlobals, sample_banks) == 0x7C, "retail +0x7C");
_Static_assert(__builtin_offsetof(BattleGlobals, sample_bank_names) == 0x84, "retail +0x84");
_Static_assert(__builtin_offsetof(BattleGlobals, deferred_callbacks) == 0xC4, "retail +0xC4");
_Static_assert(__builtin_offsetof(BattleGlobals, frame_callbacks) == 0xC8, "retail +0xC8");
_Static_assert(__builtin_offsetof(BattleGlobals, streams) == 0xCC, "retail +0xCC");
_Static_assert(__builtin_offsetof(BattleGlobals, scale) == 0xEC, "retail +0xEC");
_Static_assert(__builtin_offsetof(BattleGlobals, match_group_filter) == 0xF0, "retail +0xF0");
_Static_assert(__builtin_offsetof(BattleGlobals, actor_mask_F4) == 0xF4, "retail +0xF4");
_Static_assert(__builtin_offsetof(BattleGlobals, read_ahead_model) == 0xF8, "retail +0xF8");
_Static_assert(__builtin_offsetof(BattleGlobals, read_ahead_std) == 0xFC, "retail +0xFC");
_Static_assert(__builtin_offsetof(BattleGlobals, read_ahead_resources) == 0x100, "retail +0x100");
_Static_assert(__builtin_offsetof(BattleGlobals, read_ahead_archive) == 0x104, "retail +0x104");
_Static_assert(__builtin_offsetof(BattleGlobals, cached_tables) == 0x108, "retail +0x108");
_Static_assert(__builtin_offsetof(BattleGlobals, cached_table_keys) == 0x138, "retail +0x138");
_Static_assert(__builtin_offsetof(BattleGlobals, rumble_channel) == 0x168, "retail +0x168");
_Static_assert(__builtin_offsetof(BattleGlobals, rumble_active) == 0x16C, "retail +0x16C");
_Static_assert(__builtin_offsetof(BattleGlobals, rumble_maximum) == 0x170, "retail +0x170");
_Static_assert(__builtin_offsetof(BattleGlobals, damage_match_tree) == 0x180, "retail +0x180");
_Static_assert(__builtin_offsetof(BattleGlobals, common_match_tree) == 0x184, "retail +0x184");
_Static_assert(__builtin_offsetof(BattleGlobals, colour_188) == 0x188, "retail +0x188");
_Static_assert(__builtin_offsetof(BattleGlobals, field_190) == 0x190, "retail +0x190");
_Static_assert(__builtin_offsetof(BattleGlobals, input_history) == 0x194, "retail +0x194");
_Static_assert(__builtin_offsetof(BattleGlobals, input_timer) == 0x1BC, "retail +0x1BC");
_Static_assert(__builtin_offsetof(BattleGlobals, input_cursor) == 0x1C0, "retail +0x1C0");
_Static_assert(__builtin_offsetof(BattleGlobals, pending_command_tasks) == 0x1C4, "retail +0x1C4");
_Static_assert(__builtin_offsetof(BattleGlobals, value_1C8) == 0x1C8, "retail +0x1C8");
_Static_assert(__builtin_offsetof(BattleGlobals, command_flags) == 0x1CC, "retail +0x1CC");

/*
 * How overrides use it: declare `extern BattleGlobals battle_state;` (or keep a
 * scalar-only view of the decomp's, whose offsets equal these), and convert the
 * GuestPtr slots at each use: `(T *)HOST(battle_state.damage_entries)`,
 * `battle_state.main_task = GUEST(task)`. The entry tables and match trees are passed to
 * the match functions as host pointers (battle_match_dispatch_list_nodes and battle_match_dispatch_resource_tables take them as
 * pointers on the host, where the decomp passes the table through an int).
 */

#endif
