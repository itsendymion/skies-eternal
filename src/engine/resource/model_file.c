/*
 * model_file: a model file's chunks.
 *
 * A model file is a chain of tagged chunks; model_chunk_kinds lists the eight tags and
 * the kind each stands for. model_file_resolve_chunk finds a chunk by tag and, the first time,
 * turns the offsets in it into addresses with the relocator for its kind
 * (0x801DA6A8 packed tables, 0x801DA748 block tree, 0x801DAA5C linked tree,
 * 0x801DAE18 texture list). The file keeps its retail layout, so those addresses are
 * guest addresses (guest.h, decision 0008). model_file_load_and_relocate loads a file and relocates
 * all of it (model_load_relocate_mld).
 */

#include "guest.h"

typedef unsigned short u16;

typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned char u8;
typedef signed char s8;

typedef struct ChunkKind {
    u32 tag;
    u32 field_04;
    s16 index;
    u16 field_0a;
} ChunkKind;

typedef struct ChunkHead {
    u32 tag;
    u32 field_04;
} ChunkHead;

typedef struct ChunkTag {
    u32 tag;
} ChunkTag;

typedef struct ChunkKindFields {
    u32 tag_00;
    u32 field_04;
    s16 type_08;
    s16 pad_0A;
} ChunkKindFields;

typedef struct ModelChunk {
    u32 tag_00;
    s32 flags_04;
    u32 next_08;
    u32 extra_0C;
    u8 body_10[1];
} ModelChunk;

typedef struct PrimaryEntry {
    u8 pad_00[0x0C];
    GuestPtr field_0C;
    GuestPtr field_10;
    u8 pad_14[0x04];
} PrimaryEntry;

typedef struct SecondaryEntry {
    u8 pad_00[0x04];
    GuestPtr field_04;
} SecondaryEntry;

typedef struct PackedTables {
    GuestPtr primary_00;
    GuestPtr secondary_04;
    u8 pad_08[0x10];
    s16 primary_count_18;
    s16 secondary_count_1A;
} PackedTables;

typedef struct RelocationData {
    unsigned char unknown_00[0x10];
    GuestPtr link;
} RelocationData;

typedef struct RelocationBlock {
    GuestPtr data;
    unsigned char unknown_04[0x28];
    GuestPtr child;
    GuestPtr sibling;
} RelocationBlock;

typedef struct LinkedBlock {
    u32 tag;
    GuestPtr data;
    unsigned char unknown_08[0x24];
    GuestPtr child;
    GuestPtr sibling;
} LinkedBlock;

typedef struct RelocatableEntry {
    GuestPtr pointer;
    u32 flags_04;
    u32 resource_08;
} RelocatableEntry;

typedef struct RelocatableTable {
    GuestPtr entries;
    s32 count;
} RelocatableTable;

_Static_assert(sizeof(PrimaryEntry) == 0x18, "primary entries are 0x18 bytes");
_Static_assert(sizeof(PackedTables) == 0x1C, "the counts are at +0x18 and +0x1A");
_Static_assert(sizeof(RelocationBlock) == 0x34, "blocks keep their retail 0x34 bytes");
_Static_assert(sizeof(LinkedBlock) == 0x34, "blocks keep their retail 0x34 bytes");
_Static_assert(sizeof(RelocatableEntry) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(RelocatableTable) == 8, "texture lists are 8 bytes");

extern ChunkKind model_chunk_kinds[8];

extern void model_chunk_apply_pof0(void *chunk);
extern void* file_load_whole(void* source);
extern void model_load_relocate_mld(void* object);
extern s32 texture_cache_register_archive_texture(s32 index, void* object);

u32 model_file_chunk_word4(ChunkHead* object);
s32 model_file_chunk_kind_and_word4(ChunkTag* object);
s16 model_file_resolve_chunk(ModelChunk *chunk);
s32 model_file_chunk_kind(ChunkTag* object);
void model_file_relocate_packed_tables(PackedTables *tables);
void model_file_relocate_block_tree(RelocationBlock *block);
void model_file_relocate_linked_tree(LinkedBlock *block);
void model_file_relocate_texture_list(RelocatableTable* table, u8* base);
void* model_file_load_and_relocate(void* source);

/* --- 0x801DA484: a model chunk's +4 word --- */

/*
 * Departure from the decomp: the word is a
 * pool index or -1 that ground_pool_register keeps there, so it is read as a u32 at +4 and
 * returned as one. The decomp's void * member would read the 8 bytes at +8 on the
 * host, and a pointer return would not compare equal to (void *)-1 for the 32-bit
 * -1. Prototype change: ground_pool_register (overridden) declares it u32.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Looks the chunk's tag up in model_chunk_kinds and returns the word at +4 whether the
 * tag is known or not.
 */

static inline s16 lookup_tag(u32 tag) {
    s32 remaining = 8;
    ChunkKind* entry = model_chunk_kinds;

    do {
        if (tag == entry->tag) {
            return entry->index;
        }
        entry++;
    } while (--remaining > 0);
    return -1;
}

u32 model_file_chunk_word4(ChunkHead* object) {
    s16 index = lookup_tag(object->tag);

    if (index < 0) {
        return object->field_04;
    }
    return object->field_04;
}

/* --- 0x801DA4D0: a chunk's kind and its +4 word --- */

static inline s16 lookup_chunk_tag(const ChunkTag* object) {
    u32 tag = object->tag;
    s32 remaining = 8;
    ChunkKind* entry = model_chunk_kinds;

    do {
        if (tag == entry->tag) {
            return entry->index;
        }
        entry++;
    } while (--remaining > 0);

    return -1;
}

s32 model_file_chunk_kind_and_word4(ChunkTag* object) {
    s16 index = lookup_chunk_tag(object);

    if (index < 0) {
        return object->tag;
    }
    return 0;
}

/* --- 0x801DA51C: resolve a model file chunk by its tag --- */

/*
 * Departure from the decomp: the chunk's header words are in host order (model_data.h converted them, tag
 * included), and the chunk keeps its retail layout, so the offsets it resolves become
 * guest addresses (guest.h): `next` (kinds 4 and 6) and, for a model reference, `tag`.
 * Offsets are signed, as retail's 32-bit address arithmetic treats them. The "resolved"
 * mark rewrites the tag's first character, which is the host word's high byte. The
 * relocation callees take the addresses as pointers instead of u32s.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; plan section 5.3.
 *
 * Looks the tag up in model_chunk_kinds (eight tags with their kinds). Kind 4 ("GOBJ")
 * relocates the body's block tree (model_file_relocate_block_tree), kind 6 ("GRND") its packed tables
 * (model_file_relocate_packed_tables); both then turn a non-zero `next` offset into the address of the
 * referenced chunk's own +0x08 word, relocate the tree there (model_file_relocate_linked_tree) and mark
 * the chunk resolved ('g'). Kind 7 needs nothing. An unknown tag with bit 31 of
 * `flags` clear is a model reference: `flags` becomes -1, `tag` the address of the
 * chunk it names, a non-zero `next` names a texture list chunk whose POF0 stream is
 * applied (model_chunk_apply_pof0) and whose two body words are copied into `next` and `extra`,
 * and the named chunk's POF0 stream is applied. Returns the kind, -1 when unknown.
 */

static inline s16 kind_of_tag(u32 tag)
{
    s32 count = 8;
    ChunkKindFields *kind = (ChunkKindFields *)model_chunk_kinds;

    do {
        if (tag == kind->tag_00) {
            return kind->type_08;
        }
        kind++;
    } while (--count > 0);
    return -1;
}

/* Retail stores 'g' over the tag's first byte, the most significant on the console. */
static inline void mark_resolved(ModelChunk *chunk)
{
    chunk->tag_00 = (chunk->tag_00 & 0x00FFFFFFu) | ((u32)'g' << 24);
}

s16 model_file_resolve_chunk(ModelChunk *chunk)
{
    s16 type;
    s32 offset;
    u8 *target;
    ModelChunk *next;

    type = kind_of_tag(chunk->tag_00);
    if (type >= 0) {
        switch (type) {
        case 4:
            model_file_relocate_block_tree(chunk->body_10);
            offset = (s32)chunk->next_08;
            if (offset != 0) {
                next = (ModelChunk *)((u8 *)chunk + offset);
                chunk->next_08 = GUEST(&next->next_08);
                model_file_relocate_linked_tree(&next->next_08);
            }
            mark_resolved(chunk);
            break;
        case 6:
            model_file_relocate_packed_tables(chunk->body_10);
            offset = (s32)chunk->next_08;
            if (offset != 0) {
                next = (ModelChunk *)((u8 *)chunk + offset);
                chunk->next_08 = GUEST(&next->next_08);
                model_file_relocate_linked_tree(&next->next_08);
            }
            mark_resolved(chunk);
            break;
        case 7:
            break;
        }
    } else if ((chunk->flags_04 & 0x80000000) == 0) {
        chunk->flags_04 = -1;
        target = (u8 *)chunk + (s32)chunk->tag_00;
        chunk->tag_00 = GUEST(target);
        if (chunk->next_08 != 0) {
            next = (ModelChunk *)((u8 *)chunk + (s32)chunk->next_08);
            model_chunk_apply_pof0(next);
            chunk->next_08 = next->next_08;
            chunk->extra_0C = next->extra_0C;
        }
        model_chunk_apply_pof0(target);
    }
    return type;
}

/* --- 0x801DA66C: a chunk's kind, by its tag --- */

s32 model_file_chunk_kind(ChunkTag* object) {
    u32 tag = object->tag;
    s32 remaining = 8;
    ChunkKind* entry = model_chunk_kinds;

    do {
        if (tag == entry->tag) {
            return entry->index;
        }
        entry++;
    } while (--remaining > 0);

    return -1;
}

/* --- 0x801DA6A8: relocate a model chunk's packed tables --- */

/*
 * Departure from the decomp: the tables keep their retail layout, so each relocated offset becomes a guest
 * address (guest.h) instead of `x + (u32)base`; model_data.h has put the words read
 * here into host byte order. Field-relative offsets are signed, as retail's 32-bit
 * address arithmetic treats them.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; plan section 5.3.
 *
 * A non-zero primary offset (+0x00, from the tables) becomes the address of the
 * primary entries; each 0x18-byte entry's non-zero words at +0x0C and +0x10 are
 * rebased to their own fields, for the s16 count at +0x18 (at least once). A non-zero
 * secondary offset (+0x04, from its own field) becomes the address of the 8-byte
 * secondary entries, whose words at +0x04 are rebased the same way for the count at
 * +0x1A (at least once).
 */

void model_file_relocate_packed_tables(PackedTables *tables) {
    PrimaryEntry *primary;
    SecondaryEntry *secondary;
    s32 count;

    if (tables->primary_00 != 0) {
        primary = (PrimaryEntry *)((u8 *)tables + tables->primary_00);
        tables->primary_00 = GUEST(primary);
        count = tables->primary_count_18;
        do {
            if (primary->field_0C != 0) {
                primary->field_0C = GUEST((u8 *)&primary->field_0C + (s32)primary->field_0C);
            }
            if (primary->field_10 != 0) {
                primary->field_10 = GUEST((u8 *)&primary->field_10 + (s32)primary->field_10);
            }
            count--;
            primary++;
        } while (count > 0);
    }

    if (tables->secondary_04 == 0) {
        return;
    }

    secondary = (SecondaryEntry *)((u8 *)&tables->secondary_04 + (s32)tables->secondary_04);
    tables->secondary_04 = GUEST(secondary);
    count = tables->secondary_count_1A;
    do {
        if (secondary->field_04 != 0) {
            secondary->field_04 = GUEST((u8 *)&secondary->field_04 + (s32)secondary->field_04);
        }
        count--;
        secondary++;
    } while (count > 0);
}

/* --- 0x801DA748: relocate a model chunk's block tree --- */

/*
 * Departure from the decomp: the
 * blocks keep their retail layout, so each relocated offset becomes a guest address
 * (guest.h) instead of `x + (u32)&x`; model_data.h has put the words read here into
 * host byte order. Offsets are signed, as retail's 32-bit address arithmetic treats
 * them, and the recursion follows host pointers.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; plan section 5.3.
 *
 * A non-zero `data` word at +0x00 becomes the address block + data, and a non-zero
 * link at that data's +0x10 the address of the link field plus its value. A non-zero
 * `child` at +0x2C is made relative to its own field and recursed into, then
 * `sibling` at +0x30 the same way. Zero offsets stay zero.
 */

void model_file_relocate_block_tree(RelocationBlock *block)
{
    RelocationBlock *next;

    if (block->data != 0) {
        RelocationData *data = (RelocationData *)((char *)block + (s32)block->data);
        block->data = GUEST(data);
        if (data->link != 0) {
            data->link = GUEST((char *)&data->link + (s32)data->link);
        }
    }
    if (block->child != 0) {
        next = (RelocationBlock *)((char *)&block->child + (s32)block->child);
        block->child = GUEST(next);
        model_file_relocate_block_tree(next);
    }
    if (block->sibling != 0) {
        next = (RelocationBlock *)((char *)&block->sibling + (s32)block->sibling);
        block->sibling = GUEST(next);
        model_file_relocate_block_tree(next);
    }
}

/* --- 0x801DAA5C: relocate a model chunk's linked tree --- */

/*
 * Departure from the decomp: the blocks keep their retail layout, so each relocated offset becomes a guest
 * address (guest.h) instead of `x + (u32)&x`; model_data.h has put the words read
 * here into host byte order. Offsets are signed, as retail's 32-bit address
 * arithmetic treats them, and the recursion follows host pointers.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; plan section 5.3.
 *
 * The data word at +4 is relative to the block; its target's second word becomes
 * the stored entry, and the entry's two words, each relative to its own address, are
 * relocated when non-zero. The child (+0x2C) and sibling (+0x30) links are rebased to
 * their own fields and recursed into. Zero links stay null; the operation is not
 * idempotent.
 */

/* Serialized links are byte offsets from each link field; zero stays null. */

void model_file_relocate_linked_tree(LinkedBlock *block)
{
    LinkedBlock *next;

    if (block->data != 0) {
        GuestPtr *base = (GuestPtr *)((char *)block + (s32)block->data);
        GuestPtr *entry = base + 1;
        block->data = GUEST(entry);
        if (base[1] != 0) {
            entry[0] = GUEST((char *)entry + (s32)base[1]);
        }
        if (entry[1] != 0) {
            entry[1] = GUEST((char *)&entry[1] + (s32)entry[1]);
        }
    }

    if (block->child != 0) {
        next = (LinkedBlock *)((char *)&block->child + (s32)block->child);
        block->child = GUEST(next);
        model_file_relocate_linked_tree(next);
    }
    if (block->sibling != 0) {
        next = (LinkedBlock *)((char *)&block->sibling + (s32)block->sibling);
        block->sibling = GUEST(next);
        model_file_relocate_linked_tree(next);
    }
}

/* --- 0x801DAE18: relocate a model record's texture list --- */

/*
 * Departure from the decomp: the list is the texture data format of the model file, so its words are put into
 * host byte order here, once per load as retail relocates it once (plan section
 * 5.3): the entries offset and count, and each 12-byte name record's file name
 * offset, flags and resource word. The list and its records keep their retail layout
 * (8 and 12 bytes, in the file), so the relocated addresses are guest addresses
 * (guest.h). The base arrives as the model file's host address instead of a u32; the
 * model relocation model_load_relocate_mld passes it so, and has already put the record's +0x20
 * offset that locates this list into host order.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; plan section 5.3.
 *
 * A list without entries is left as it is (its count still converted). Otherwise the
 * entries offset becomes the entries' address, and each record's first word (its
 * file name offset) the name's address.
 */

static u32 swap32(u32 value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

void model_file_relocate_texture_list(RelocatableTable* table, u8* base) {
    RelocatableEntry* entry;
    s32 i;

    table->entries = swap32(table->entries);
    table->count = (s32)swap32((u32)table->count);
    if (table->entries == 0) {
        return;
    }

    entry = (RelocatableEntry*)(base + table->entries);
    table->entries = GUEST(entry);
    for (i = 0; i < table->count; i++, entry++) {
        entry->flags_04 = swap32(entry->flags_04);
        entry->resource_08 = swap32(entry->resource_08);
        entry->pointer = GUEST(base + swap32(entry->pointer));
    }
}

/* --- 0x801DAE58: load a model file and relocate it --- */

void* model_file_load_and_relocate(void* source) {
    s32 index;
    void* object = file_load_whole(source);
    index = 0;

    do {
        if (texture_cache_register_archive_texture(index, object) == 0) {
            break;
        }
        index++;
    } while (1);

    model_load_relocate_mld(object);
    return object;
}
