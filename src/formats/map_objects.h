/*
 * A map's object list: the records of a model file (.mld) that place the field's
 * objects, and the lists each one owns (docs/map-objects.md, decision 0026).
 *
 * Every model file starts with the same header. Its first four words are the record
 * count, the records' offset (0x18), and where the records' lists start and end (where
 * the chunk area starts); +0x10 is the texture table and +0x14 the bytes "NMLD". The
 * records are 0x68 bytes (model_data.c has every field): id, key, the offsets of six
 * lists ({s32 count; u32 items[count]}: linked records, records revealed with this one,
 * the object's parameters, model references, ground chunks, motion chunks), the offset
 * of a texture list, a 0x20-byte name (its kind, by which field_record_spawn_object finds
 * its handler in lbl_802E2888), then position, rotation in degrees and scale, nine f32.
 *
 * On every map file of the disc the lists follow the records in one fixed order: record
 * by record, its links, reveals, parameters, models, ground, motions, then its texture
 * list ({u32 entries offset; u32 count}, entries {u32 name offset; u32 0; u32 0}, then
 * the names, 0x20 bytes each), the whole padded to 0x20 bytes with the text "GAP ".
 * This file reads that section into SkiesMapObjects and writes it back, byte for byte:
 * the same layout is the proof that nothing was missed (all 1,480 files of the disc
 * round-trip, checked by --verify-maps). A section that is laid out any other way is
 * refused rather than half read.
 *
 * Parameter lists are kept as words. Four kinds (linePut, deformv, fscranim, drop) read
 * a command stream from word 8 on ({s16 length; s16 key; u32 words[length]}, ending at
 * a zero key); skies_map_params_commands walks it for the Lua writer.
 *
 * No game or Lua needed: the units-only preset builds it with its tests.
 */

#ifndef SKIES_MAP_OBJECTS_H
#define SKIES_MAP_OBJECTS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_MAP_HEADER_SIZE 0x18u
#define SKIES_MAP_RECORD_SIZE 0x68u
#define SKIES_MAP_NAME_SIZE 0x20u /* a record's name and a texture name, with the terminator */

/* The six word lists of a record, in the order of their offsets at +0x08 .. +0x1C. */
enum {
    SKIES_MAP_LINKS,   /* +0x08: ids of records linked to this one (ground_links_wire) */
    SKIES_MAP_REVEALS, /* +0x0C: ids of records shown with this one (light_area_mark_targets) */
    SKIES_MAP_PARAMS,  /* +0x10: the parameters */
    SKIES_MAP_MODELS,  /* +0x14: model references, offsets into the chunk area */
    SKIES_MAP_GROUND,  /* +0x18: ground collision chunks ("GOBJ", "GRND") */
    SKIES_MAP_MOTIONS, /* +0x1C: motion, camera and shape motion chunks */
    SKIES_MAP_LISTS
};

typedef struct SkiesMapList {
    int present;    /* the record's offset is not 0 */
    uint32_t count; /* the list's count word (never negative on the disc) */
    uint32_t *items;
} SkiesMapList;

typedef struct SkiesMapObject {
    uint32_t id;  /* +0x00 */
    uint32_t key; /* +0x04 */
    char name[SKIES_MAP_NAME_SIZE];
    uint32_t place[9]; /* +0x44: position, rotation (degrees), scale, as f32 bits */
    SkiesMapList lists[SKIES_MAP_LISTS];
    int has_textures;           /* +0x20 is not 0 */
    uint32_t texture_count;
    char (*textures)[SKIES_MAP_NAME_SIZE];
} SkiesMapObject;

typedef struct SkiesMapObjects {
    uint32_t count;
    SkiesMapObject *objects;
} SkiesMapObjects;

/*
 * Reads the object section of a model file in disc byte order. Returns 1, or 0 with the
 * reason in `error` when the file has no "NMLD" header, a field points outside it, or
 * its section is laid out other than as above. Free the result with
 * skies_map_objects_free.
 */
int skies_map_objects_read(const uint8_t *file, size_t length, SkiesMapObjects *out, char *error, size_t error_size);

/* The size of the section skies_map_objects_write writes: the header's 0x18 bytes, the
 * records and their lists, padded to 0x20. */
size_t skies_map_objects_size(const SkiesMapObjects *objects);

/*
 * Writes the section in disc byte order into `out` (skies_map_objects_size bytes): the
 * header's first four words (count, 0x18, lists start, lists end), zeros at +0x10 and
 * +0x14 (the texture table and "NMLD" are not part of it), then the records and lists.
 */
void skies_map_objects_write(const SkiesMapObjects *objects, uint8_t *out);

/*
 * FNV-1a 64 of a section in disc byte order: the header's first 16 bytes, then from
 * +0x18 to the end of the lists. `section` is a whole file or skies_map_objects_write's
 * output; 0 when it is too short for what its header says.
 */
uint64_t skies_map_objects_fingerprint(const uint8_t *section, size_t length);

/* Whether two lists of objects are the same, word for word. */
int skies_map_objects_equal(const SkiesMapObjects *a, const SkiesMapObjects *b);

void skies_map_objects_free(SkiesMapObjects *objects);
/* Frees what one object owns, and clears it. */
void skies_map_object_clear(SkiesMapObject *object);

/*
 * A parameter list's command stream, from word 8: calls `visit` for each command (its
 * key and words) and returns the index of the word after the zero key, or 0 when the
 * words from 8 on do not walk as commands to a zero key within the list (the kinds
 * that read commands always end them so on the disc). `visit` may be NULL.
 */
typedef void (*SkiesMapCommandVisitor)(void *context, unsigned key, const uint32_t *words, unsigned count);
unsigned skies_map_params_commands(const SkiesMapList *params, SkiesMapCommandVisitor visit, void *context);

/*
 * Whether model_data.c (parameter_list) takes the words of `params` from word 8 on as a
 * command stream when it puts the file into host order: then the stream's headers are
 * two halfwords in host order, and the rest words. The in-game loader writes a list the
 * same way. Returns the index of the first word after the stream (or 8 when it is not
 * one).
 */
unsigned skies_map_params_host_stream(const SkiesMapList *params);

/* The words of `params` as model_data.c leaves them in host order (`params->count` words
 * into `out`): each a value, except the command stream's headers (skies_map_params_host_stream),
 * whose length and key become two host halfwords. */
void skies_map_params_host_words(const SkiesMapList *params, uint32_t *out);

/*
 * Whether the in-game loader can play `edit` in place of `disc` (the same file's objects
 * as the disc has them): every model, ground and motion item must be one that some
 * object of `disc` names in the same list, because those chunks are prepared when the
 * file loads (registered, or bound with their POF0 stream) and the loader reuses them.
 * Returns 1, or 0 with the first item that breaks it in `error`.
 */
int skies_map_objects_check_edit(const SkiesMapObjects *disc, const SkiesMapObjects *edit, char *error,
                                 size_t error_size);

#ifdef __cplusplus
}
#endif

#endif
