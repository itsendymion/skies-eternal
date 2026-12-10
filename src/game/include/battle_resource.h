/*
 * The battle resource manager's records (docs/decisions/0010-battle-objects-and-data.md):
 * the resource registry battle_resource_registry, the loaded-resource list battle_loaded_resources, the MLD
 * reference list battle_mld_references and the loader task payload are HOST layouts, private to
 * the units that build them (battle_resource_allocate_lists and the battle_character_loader_task..battle_model_load_by_path family). The
 * resource entry tables (common.std, damage.std, the characters' "%s0.STD" tables), the
 * .std record header and the archives (.mlk, .sml, .sst) keep their RETAIL layouts: their
 * counts come from disc files, they are allocated at retail strides, and their address
 * words hold guest addresses (decision 0008, guest.h).
 *
 * Host layouts. Each is chosen so that the decomp's own views, compiled for the host,
 * agree with it wherever they can; the overrides that build the records allocate them
 * with sizeof. The retail offset of each field is given.
 *
 *   BattleRegistryEntry (battle_resource_registry, retail 128 x 0x1C, -1-terminated): the names and
 *   ids the loaders fetch. `{s32 key; void *payload; char name[0x14]}` views (battle_record_table_find_named_payload,
 *   battle_resources_ready, battle_character_loader_task, battle_model_load_by_path, battle_resources_count_pending) compile to this shape; owner_20 is
 *   an id (battle_register_character_models, battle_cupil_models_register pass s32 keys, battle_queue_crew_archive 0, battle_register_character_models -1), never
 *   an address, so it stays 32 bits. battle_resource_register_id and battle_registry_register_name write the terminator at
 *   index + 1 with index up to 0x7F (porting rules "Recovered 2026-09-27 (batch 11)",
 *   battle_resource_register_id), so the table has 0x81 entries.
 *
 *   BattleResourceNode (battle_loaded_resources, retail 0x44): a loaded model and its tables, found
 *   by name. The views that walk the list declare `next` after a 0x2C-byte name area
 *   (battle_resource_node_find_by_id, battle_resource_node_name_exists, battle_resources_sweep_pending, battle_resource_has_single_reference) or after the name, a pointer and
 *   8 bytes (battle_resources_finish_cleanup), which the host puts at +0x40; battle_character_attach_records/battle_character_load_records_from_registry put the
 *   resource table (retail +0x30) at +0x38 and battle_model_reference_fill's records (retail +0x2C) at
 *   +0x30. The previous link moves behind next.
 *
 *   BattleMldReference (battle_mld_references, retail 0x14): reference counts per MLD file id.
 *   Most views (battle_resources_ready, battle_resources_pending_total, battle_resources_sweep_pending, battle_resources_finish_cleanup, battle_mld_all_released,
 *   battle_mld_file_id_release) declare `{s32 id; s32 count; u8 pad[8]; next}`, which puts next at +0x10;
 *   the previous link moves behind it (battle_mld_free_released, battle_mld_add_reference use it).
 *
 *   BattleLoader (retail 0xAC, the slot-0 payload of the loader tasks battle_character_loader_task,
 *   battle_loader_read_registry_files_task, battle_loader_fetch_character_files_task, created by battle_queue_crew_archive, battle_queue_model_archives, battle_start_resource_table_loader,
 *   battle_start_character_file_loader): +0xA4 holds battle_archive_load_next_few's next-entry cursor, a pointer in a 4-byte
 *   slot in retail.
 *
 *   BattleStdCall: the {node, model reference} pair battle_character_attach_records, battle_character_load_records and
 *   battle_character_load_records_from_registry hand to the record dispatch (battle_record_dispatch_unless_negative -> battle_character_create_object) through the
 *   .std record's +0x04 word. Retail passes a stack address there; a guest address must
 *   name MEM1, so the overrides allocate the pair.
 *
 * Plain C types only: the header is included by overrides with their own typedefs.
 */

#ifndef SKIES_OVERRIDE_BATTLE_RESOURCE_H
#define SKIES_OVERRIDE_BATTLE_RESOURCE_H

#include "guest.h"

/* ---- Host layouts ------------------------------------------------------------- */

#define BATTLE_REGISTRY_ENTRIES 0x81    /* 0x80 entries and the terminator after them */
#define BATTLE_REGISTRY_NAMED 9999999   /* key of an entry fetched by name */

typedef struct BattleRegistryEntry {
    int key_00;                   /* retail +0x00: > 0 an id or BATTLE_REGISTRY_NAMED, -1 ends */
    void *payload_08;             /* retail +0x04: the loaded file, 0 until loaded */
    char name_10[0x10];           /* retail +0x08 */
    int owner_20;                 /* retail +0x18: an owner id (battle_loader_read_registry_files_task publishes it) */
} BattleRegistryEntry;

typedef struct BattleResourceNode BattleResourceNode;

struct BattleResourceNode {
    unsigned int identifier_00;   /* retail +0x00 */
    short count_04;               /* retail +0x04: references */
    unsigned short field_06;      /* retail +0x06 */
    void *model_08;               /* retail +0x08: the MLD file (model_load_register_textures) */
    char name_10[0x20];           /* retail +0x0C */
    void *records_30;             /* retail +0x2C: ninja_records_allocate_from_object's records, freed with the node */
    void *table_38;               /* retail +0x30: the resource entry table (battle_resource_free_table) */
    BattleResourceNode *next_40;  /* retail +0x38 */
    BattleResourceNode *previous_48; /* retail +0x34 */
    unsigned int flags_50;        /* retail +0x3C: 0x20000000 textures registered */
    unsigned int word_54;         /* retail +0x40 */
};

typedef struct BattleMldReference BattleMldReference;

struct BattleMldReference {
    int id_00;                    /* retail +0x00: MLD file id, > 0 */
    int count_04;                 /* retail +0x04: references */
    int word_08;                  /* retail +0x08 */
    unsigned int pad_0C;
    BattleMldReference *next_10;  /* retail +0x10 */
    BattleMldReference *previous_18; /* retail +0x0C */
};

typedef struct BattleLoader {
    unsigned int word_00;         /* retail +0x00 */
    BattleRegistryEntry *entries_08; /* retail +0x04: battle_resource_registry */
    void *handle_10;              /* retail +0x08: the file request */
    char name_18[0x80];           /* retail +0x0C */
    short index_98;               /* retail +0x8C: next registry entry */
    unsigned char bytes_9A[0x12]; /* retail +0x8E */
    short cursor_AC;              /* retail +0xA0: archive entries done */
    void *entry_B0;               /* retail +0xA4: battle_archive_load_next_few's next archive entry */
    signed char mode_B8;          /* retail +0xA8: 0 relocate in steps, else at once */
} BattleLoader;

/* The model reference is battle_object.h's BattleModelRef; void * here keeps this
 * header independent of it. */
typedef struct BattleStdCall {
    BattleResourceNode *node_00;
    void *lookup_08;
} BattleStdCall;

_Static_assert(sizeof(BattleRegistryEntry) == 0x28, "{s32; void *; char[0x14]} on the host");
_Static_assert(__builtin_offsetof(BattleResourceNode, records_30) == 0x30, "battle_model_reference_fill's records");
_Static_assert(__builtin_offsetof(BattleResourceNode, table_38) == 0x38, "battle_character_attach_records's table");
_Static_assert(__builtin_offsetof(BattleResourceNode, next_40) == 0x40, "`u8 pad[8]; void *; char[0x2C]; next`");
_Static_assert(__builtin_offsetof(BattleMldReference, next_10) == 0x10, "`s32; s32; u8 pad[8]; next`");

/* ---- Retail layouts ----------------------------------------------------------- */

/*
 * A resource entry, 0x10 bytes (common.std, damage.std, "%s0.STD"; battle_resource_unpack_table,
 * battle_resource_load_character_table, battle_resource_unpack_file, battle_resource_append_table, battle_resource_load_table_file). On disc payload_0C is an offset
 * from the first entry; the loaders allocate the payload (battle_command_allocate_payload, battle_command_allocate_payload_second) and
 * store its guest address. Entry 0 of a node's table is kind 1: the character .std
 * header (BattleStdRecord's first 0x10 bytes), whose payload is the 0x18-byte records.
 */
typedef struct BattleResourceEntry {
    short id_00;                  /* the command id; < 0 ends the table */
    short kind_02;                /* 3 or 5 (a command group), 1 the .std records */
    unsigned int word_04;         /* 0 on disc; kind 1: the BattleStdCall */
    int size_08;                  /* payload bytes */
    GuestPtr payload_0C;
} BattleResourceEntry;

/* The character .std record header, 0x20 bytes (battle_character_attach_records): the file's 0x10-byte
 * header and the dispatch state after it. */
typedef struct BattleStdRecord {
    short key_lo_00;              /* battle_record_dispatch_unless_negative's key: (key_hi << 16) | key_lo */
    short key_hi_02;
    GuestPtr call_04;             /* a BattleStdCall (battle_resource_attach_dispatch_pair) */
    unsigned int count_08;        /* 0x18-byte records */
    GuestPtr records_0C;
    short state_10;
    short state_12;
    unsigned int word_14;
    unsigned int word_18;
    unsigned int word_1C;
} BattleStdRecord;

/* An archive (.mlk, battle/sNNN.sml and .sst): an 8-byte header and 0x10-byte entries
 * whose data word is an offset from the header until a loader relocates it to a guest
 * address. */
typedef struct BattleArchiveEntry {
    int key_00;                   /* resource id (battle_resource_id_format_name names it) */
    GuestPtr data_04;
    unsigned int size_08;
    unsigned int word_0C;
} BattleArchiveEntry;

typedef struct BattleArchive {
    short word_00;
    short word_02;
    short count_04;
    short word_06;
    BattleArchiveEntry entries_08[1];
} BattleArchive;

_Static_assert(sizeof(BattleResourceEntry) == 0x10, "resource entries are 0x10 retail bytes");
_Static_assert(sizeof(BattleStdRecord) == 0x20, "the .std record is 0x20 retail bytes");
_Static_assert(sizeof(BattleArchiveEntry) == 0x10, "archive entries are 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleArchive, entries_08) == 8, "entries follow the 8-byte header");

/*
 * The size of a tracked-arena block (arena_allocate_tracked, file_request_take_result, aram_cache_read_back results),
 * from the 0x20-byte header the arena keeps before it (as model_load_relocate_mld's override reads
 * it); 0 when the header does not describe `block`.
 */
static inline unsigned int battle_block_length(const void *block)
{
    const unsigned int *header = (const unsigned int *)((const unsigned char *)block - 0x20);

    return header[0] == GUEST(block) ? header[1] : 0;
}

#endif
