/*
 * The battle effect files as data (docs/effect-scripts.md, docs/design/effect-scripts.md):
 * the command tables ("%s0.STD", common.std, damage.std), the characters' action record
 * tables ("%s.STD") and the stage archives (battle/sNNN.sst), read from their retail
 * big-endian bytes into a list of typed payloads, and built back.
 *
 * Every payload stays in the retail layout (big-endian, the type's size): the Lua writer
 * and compiler (src/features/effects/effect_lua.c) read and write its fields by the
 * schema, config/effect_commands.json, which tools/effects/effects.py turns into
 * effect_schema_generated.h. A file's bytes are rebuilt from the payloads alone: the
 * headers, entries, offsets and sizes are derived, the way every file on the disc lays
 * them out, so a file whose payloads are the same builds to the same bytes in everything
 * the game reads (skies_effect_same_reads). tools/effects/effects.py is the reference
 * reader these functions agree with.
 *
 * Needs nothing from the game: the units-only preset builds it with its tests.
 */

#ifndef SKIES_EFFECT_SCRIPT_H
#define SKIES_EFFECT_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A field's type in a payload. */
enum {
    SKIES_EFFECT_U8,
    SKIES_EFFECT_S8,
    SKIES_EFFECT_U16,
    SKIES_EFFECT_S16,
    SKIES_EFFECT_U32,
    SKIES_EFFECT_S32,
    SKIES_EFFECT_F32,
    SKIES_EFFECT_KEYFRAME /* {s16 value, s16 frames} */
};

/* A field's flags. */
enum {
    SKIES_EFFECT_FRAMES = 1,  /* a frame count, start or end (what retime scales) */
    SKIES_EFFECT_HEX = 2,     /* a flag word, written in hex */
    SKIES_EFFECT_CONTROL = 4  /* the control halfword, written with control.<bit> */
};

typedef struct SkiesEffectField {
    const char *name;
    unsigned short at;
    unsigned char type;
    unsigned short count; /* 1 for a scalar */
    unsigned char flags;
} SkiesEffectField;

typedef struct SkiesEffectType {
    short group;       /* a command's group (3 or 5); 0 for a stage type */
    short id;          /* a command's id, a stage command's type */
    const char *name;  /* the retail name ("PUTMODEL-") */
    const char *lua;   /* its constructor in Lua ("putmodel_minus") */
    unsigned short size;
    unsigned short first_field, fields;
} SkiesEffectType;

typedef struct SkiesEffectConstant {
    const char *name;
    long long value;
} SkiesEffectConstant;

/* The schema. `stage` 0 for the command types, 1 for the stage types. */
int skies_effect_type_count(int stage);
const SkiesEffectType *skies_effect_type(int stage, int index);
const SkiesEffectField *skies_effect_field(const SkiesEffectType *type, int index);
int skies_effect_find_command(int group, int id);   /* the type's index, or -1 */
int skies_effect_find_stage(int type);              /* the type's index, or -1 */
int skies_effect_control_bits(const SkiesEffectConstant **bits);
const SkiesEffectType *skies_effect_record(void); /* an action record's fields */

/* The largest payload of any type. */
#define SKIES_EFFECT_PAYLOAD_MAX 0x400

/* The three kinds of file. */
enum { SKIES_EFFECT_COMMANDS = 1, SKIES_EFFECT_ACTIONS, SKIES_EFFECT_STAGE };

#define SKIES_EFFECT_RECORD_SIZE 0x18
#define SKIES_EFFECT_BOARD_SIZE 81 /* the battle board's 9 by 9 cell kinds */

/* A payload: a command of a table or a stage entry (`type` indexes that schema), or an
 * action record (`type` -1, SKIES_EFFECT_RECORD_SIZE bytes). Big-endian, as on the disc. */
typedef struct SkiesEffectItem {
    int type;
    uint8_t *bytes;
} SkiesEffectItem;

/* A stage archive's entry: a key, its commands and the bytes after them (the board's
 * cell kinds in the first entry, and the few the readers take past a last payload). */
typedef struct SkiesEffectEntry {
    int32_t key;
    int count;
    SkiesEffectItem *items;
    uint8_t *tail;
    uint32_t tail_size;
    uint32_t trim; /* the entry ends this many bytes before its last payload does */
} SkiesEffectEntry;

typedef struct SkiesEffectFile {
    int format;
    int count;              /* commands or records */
    SkiesEffectItem *items;
    int entries;            /* stage entries */
    SkiesEffectEntry *entry;
} SkiesEffectFile;

/*
 * The bytes of a disc file, unpacked when they are AKLZ-packed (as every .std and .sst
 * on the disc is), copied when not. Returns a block the caller frees, or NULL.
 */
uint8_t *skies_effect_unpack(const uint8_t *data, size_t length, size_t *out_length);

/* Which kind a file is, from its name (".sst") and its header; 0 when none. */
int skies_effect_classify(const uint8_t *data, size_t length, const char *name);

/*
 * Reads an unpacked file of kind `format` into `out` (free with skies_effect_free).
 * Returns 1, or 0 with the reason in `error` (a layout the reader does not know: an
 * unknown command type, a payload of another size, overlapping payloads).
 */
int skies_effect_parse(int format, const uint8_t *data, size_t length, SkiesEffectFile *out, char *error,
                       size_t error_size);

/* The file's retail bytes (big-endian), laid out as the disc's files are. Returns a block
 * the caller frees, or NULL with the reason in `error`. */
uint8_t *skies_effect_build(const SkiesEffectFile *file, size_t *length, char *error, size_t error_size);

/*
 * Whether `built` holds what the game reads of `disc`, a file of kind `format`: for a
 * command table the header, the entries and every payload up to the size the header
 * declares (not the 8-alignment pads between payloads, which hold leftovers of the
 * original tool); for a record table the key, the count and the records (not the two
 * words the loaders overwrite); for a stage archive the count and each entry's key, size
 * and bytes (not the words the loaders overwrite, the pads between entries or the
 * unread header halfwords). Returns 1, or 0 with the first difference in `where`.
 */
int skies_effect_same_reads(int format, const uint8_t *disc, size_t disc_length, const uint8_t *built,
                            size_t built_length, char *where, size_t where_size);

/* A 64-bit fingerprint of a file as the game reads it (of its rebuilt bytes). */
uint64_t skies_effect_fingerprint(const SkiesEffectFile *file);

void skies_effect_free(SkiesEffectFile *file);

/* The scene key of a command payload: its kind (+0x00) and sub (+0x04), the sub counting
 * only for kinds 0x18, 0x1D and 0x1E (battle_kind_sub_match); `*sub` is
 * SKIES_EFFECT_NO_SUB otherwise. */
#define SKIES_EFFECT_NO_SUB (-0x10000)
void skies_effect_scene_key(const uint8_t *payload, int *kind, int *sub);
int skies_effect_kind_has_sub(int kind);

/* Big-endian field access. */
int64_t skies_effect_get(const uint8_t *payload, const SkiesEffectField *field, int element, int half);
void skies_effect_set(uint8_t *payload, const SkiesEffectField *field, int element, int half, int64_t value);

#ifdef __cplusplus
}
#endif

#endif
