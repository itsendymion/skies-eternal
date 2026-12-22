/*
 * model_chunk: the chunks of a model file as it is loaded.
 *
 * model_chunk_apply_pof0 applies a chunk's POF0 relocation stream (the offsets in the chunk
 * become addresses), model_chunk_skip_ninja_header steps a model handle over its Ninja chunk header
 * in place and model_chunk_skip_known_header does the same for an object pointer, model_chunk_vertex_data_offset gives
 * where a vertex chunk kind's data starts. model_chunk_find_name (a name table lookup, called
 * from the field) and model_chunk_clear_slots (a reset) are here by address only.
 */

#include "guest.h"

typedef unsigned char u8;

typedef signed int s32;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;

typedef struct ModelChunkSkipKnownHeaderFallback {
    u32 value_00;
} ModelChunkSkipKnownHeaderFallback;

typedef struct ModelChunkSkipKnownHeaderObject {
    int identifier_00;
    u32 value_04;
    ModelChunkSkipKnownHeaderFallback fallback_08;
} ModelChunkSkipKnownHeaderObject;

typedef struct ModelChunkFindNameEntry {
    s8 first_00;
    char pad_01[0x0F];
    s16 length_10;
    s16 suffixes_12;
    s8 suffix_14[0x04];
    s32 value_18;
} ModelChunkFindNameEntry;

extern u32 ninja_chunk_tags[];
extern ModelChunkFindNameEntry collision_volume_names[];
extern u32 lbl_8030B454[];
extern u32 lbl_803474C8;
extern u32 lbl_803474CC;
extern u32 lbl_803474D4;

extern s32 fn_8025EF48(const s8 *left, const s8 *right, u32 count);
extern s32 fn_8025EF88(const s8 *left, const s8 *right);

void *model_chunk_vertex_data_offset(int token, u8 *base);
void model_chunk_apply_pof0(u8 *chunk);
void *model_chunk_skip_known_header(ModelChunkSkipKnownHeaderObject *object);
int model_chunk_skip_ninja_header(GuestPtr *handle);
s32 model_chunk_find_name(s8 *name);
void model_chunk_clear_slots(void);

/* --- 0x801C87C8: the offset of a vertex chunk kind's data --- */

void *model_chunk_vertex_data_offset(int token, u8 *base) {
    int kind = (u8)token;

    switch (kind) {
    case 0x29:
        return base + 0x18;
    case 0x22:
        return base + 0x0C;
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x30:
        return base + 0x10;
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
        return base + 0x1C;
    case 0x31:
    case 0x32:
        return base + 0x14;
    default:
        return (void *)(__INTPTR_TYPE__)token;
    }
}

/* --- 0x801C8828: apply a model chunk's POF0 relocation stream --- */

/*
 * Departure from the decomp: the chunk keeps its retail layout, so each pointer word the stream names
 * becomes a guest address (guest.h) instead of `base + *target`; model_data.h has put
 * the chunk length, the stream length and every word the stream names into host
 * byte order.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * The body starts at chunk + 8; the "POF0" section follows it (body + the length at
 * +4), and its command bytes run from section + 8 for the length at section + 4. The
 * top two bits of each command select a word-offset delta of 6, 14 or 30 bits (one,
 * two or four bytes, big-endian), shifted left by 2; 0x00 skips the byte. Consumed
 * command bytes are zeroed, which makes a second pass over the chunk do nothing. The
 * target is the cursor plus the delta; a non-zero target word gets the body's address
 * added, and the cursor moves to the target.
 */

u32 skies_model_chunks_relocated; /* counts the chunks of model files loaded: skies_model_reach (motion.c) */

void model_chunk_apply_pof0(u8 *chunk)
{
    u8 *base;
    u8 *end;
    u32 byte;
    u8 *command;
    u32 offset;
    u8 *current;
    GuestPtr *target;
    u8 *section;

    skies_model_chunks_relocated++; /* skies */
    current = chunk + 8;
    base = current;
    section = base + *(u32 *)(chunk + 4);
    command = section + 8;
    end = command + *(u32 *)(section + 4);

    while (end > command) {
        byte = *command;
        switch (byte & 0xC0) {
        case 0x00:
            command++;
            continue;
        case 0x40:
            offset = (byte & ~0xC0) << 2;
            *command = 0;
            command += 1;
            break;
        case 0x80:
            *command = 0;
            offset = (byte & ~0xC0) << 8;
            offset += command[1];
            command[1] = 0;
            offset <<= 2;
            command += 2;
            break;
        case 0xC0:
            *command = 0;
            offset = (byte & ~0xC0) << 24;
            offset += command[1] << 16;
            command[1] = 0;
            offset += command[2] << 8;
            command[2] = 0;
            offset += command[3];
            command[3] = 0;
            offset <<= 2;
            command += 4;
            break;
        }
        target = (GuestPtr *)(current + offset);
        if (*target != 0) {
            *target = GUEST(base + *target);
        }
        current = (u8 *)target;
    }
}

/* --- 0x801C8930: step over a model header whose identifier is known --- */

static inline int identifier_is_known(int identifier) {
    if (identifier > 0) {
        u32 *entry = ninja_chunk_tags;

        while (*entry != 0 && (u32)identifier != *entry) {
            entry++;
        }
        return *entry != 0;
    }
    return 0;
}

void *model_chunk_skip_known_header(ModelChunkSkipKnownHeaderObject *object) {
    if (object == 0) {
        return 0;
    }

    if (identifier_is_known(object->identifier_00) != 1) {
        return object;
    }
    return &object->fallback_08;
}

/* --- 0x801C8994: step a model handle over its Ninja chunk header in place --- */

/*
 * Departure from the decomp: the draw paths (model_draw_with_staged_command, route_object_draw_three_ways, route_object_draw_animated,
 * model_draw_blended_motions, model_draw_with_motions) carry the model as the actor's +0xE4 word, a guest
 * address (decision 0009), so the handle is a u32 slot read with HOST(); the decomp's
 * `void **` read 8 bytes from it. A recognised chunk tag moves the handle to the
 * chunk's body (+8), still a guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * A null handle stays null and returns 0. A positive first word found in the
 * zero-terminated tag list ninja_chunk_tags moves the handle to the object's +0x08 and
 * returns 1; anything else leaves it and returns 0.
 */

int model_chunk_skip_ninja_header(GuestPtr *handle) {
    ModelChunkSkipKnownHeaderObject *object = (ModelChunkSkipKnownHeaderObject *)HOST(*handle);
    int known;

    if (object == 0) {
        *handle = 0;
        return 0;
    }

    known = identifier_is_known(object->identifier_00);
    if (known == 1) {
        *handle = GUEST(&object->fallback_08);
    }
    return known;
}

/* --- 0x801C8A0C: look a name up in the table collision_volume_names --- */

s32 model_chunk_find_name(s8 *name)
{
    ModelChunkFindNameEntry *entry = collision_volume_names;
    s8 *cursor = name;
    s32 remaining = 0x37;
    s32 length;
    s8 c;

    do {
        if (entry->first_00 == *cursor) {
            length = entry->length_10;
            if (length > 0 && fn_8025EF48(cursor, (s8 *)entry, length) == 0) {
                c = cursor[length];
                if (c == 0) {
                    if (entry->suffixes_12 == 0) {
                        return entry->value_18;
                    }
                }
                if (c != 0) {
                    if (entry->suffixes_12 > 0) {
                        cursor += length;
                        do {
                            if (fn_8025EF88(cursor, entry->suffix_14) == 0) {
                                return entry->value_18;
                            }
                            remaining--;
                            entry++;
                        } while (entry->length_10 == 0 && remaining > 0);
                        cursor = name;
                        remaining++;
                        entry--;
                    }
                }
            }
        } else if (entry->first_00 > *cursor) {
            break;
        }
        remaining--;
        entry++;
    } while (remaining > 0);
    return -1;
}

/* --- 0x801C8B18: clear the 32 words of lbl_8030B454 and their counters --- */

void model_chunk_clear_slots(void) {
    u32 i;

    for (i = 0; i < 0x20; i++) {
        lbl_8030B454[i] = 0;
    }

    lbl_803474C8 = 0;
    lbl_803474D4 = 1;
    lbl_803474CC = 0;
    ((u32 *)&lbl_803474CC)[1] = 0;
}
