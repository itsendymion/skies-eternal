/*
 * The battle effect files as data: reading, building and comparing (effect_script.h).
 * The layouts are src/formats/battle_files.c's (its comments name the readers); this
 * file holds them in the retail byte order and never converts to the host's.
 */

#include "effect_script.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "effect_schema_generated.h"

#define ENTRY_SIZE 0x10u
#define HEADER_SIZE 0x10u
#define ARCHIVE_HEADER_SIZE 8u
#define ARCHIVE_ALIGN 32u /* where the builder starts each stage entry */

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static void put16(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}
static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}
static uint32_t align(uint32_t v, uint32_t a) { return (v + a - 1) / a * a; }

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
static void say(char *out, size_t size, const char *format, ...) {
    if (out != NULL && size != 0) {
        va_list args;
        va_start(args, format);
        vsnprintf(out, size, format, args);
        va_end(args);
    }
}

/* ---- The schema ---------------------------------------------------------------- */

int skies_effect_type_count(int stage) {
    return stage ? SKIES_EFFECT_STAGE_TYPE_COUNT : SKIES_EFFECT_COMMAND_TYPE_COUNT;
}

const SkiesEffectType *skies_effect_type(int stage, int index) {
    if (index < 0 || index >= skies_effect_type_count(stage)) {
        return NULL;
    }
    return stage ? &skies_effect_stage_types[index] : &skies_effect_command_types[index];
}

const SkiesEffectField *skies_effect_field(const SkiesEffectType *type, int index) {
    return &skies_effect_fields[type->first_field + index];
}

int skies_effect_find_command(int group, int id) {
    for (int i = 0; i < SKIES_EFFECT_COMMAND_TYPE_COUNT; i++) {
        if (skies_effect_command_types[i].group == group && skies_effect_command_types[i].id == id) {
            return i;
        }
    }
    return -1;
}

int skies_effect_find_stage(int type) {
    for (int i = 0; i < SKIES_EFFECT_STAGE_TYPE_COUNT; i++) {
        if (skies_effect_stage_types[i].id == type) {
            return i;
        }
    }
    return -1;
}

int skies_effect_control_bits(const SkiesEffectConstant **bits) {
    *bits = skies_effect_control_constants;
    return SKIES_EFFECT_CONTROL_BIT_COUNT;
}

const SkiesEffectType *skies_effect_record(void) { return &skies_effect_record_type; }

int skies_effect_kind_has_sub(int kind) { return kind == 0x18 || kind == 0x1D || kind == 0x1E; }

void skies_effect_scene_key(const uint8_t *payload, int *kind, int *sub) {
    *kind = (int16_t)be16(payload);
    *sub = skies_effect_kind_has_sub(*kind) ? (int16_t)be16(payload + 4) : SKIES_EFFECT_NO_SUB;
}

static int type_width(int type) {
    switch (type) {
    case SKIES_EFFECT_U8:
    case SKIES_EFFECT_S8:
        return 1;
    case SKIES_EFFECT_U16:
    case SKIES_EFFECT_S16:
        return 2;
    default:
        return 4;
    }
}

int64_t skies_effect_get(const uint8_t *payload, const SkiesEffectField *field, int element, int half) {
    const uint8_t *p = payload + field->at + type_width(field->type) * element;
    switch (field->type) {
    case SKIES_EFFECT_U8:
        return p[0];
    case SKIES_EFFECT_S8:
        return (int8_t)p[0];
    case SKIES_EFFECT_U16:
        return be16(p);
    case SKIES_EFFECT_S16:
        return (int16_t)be16(p);
    case SKIES_EFFECT_S32:
        return (int32_t)be32(p);
    case SKIES_EFFECT_KEYFRAME:
        return (int16_t)be16(p + 2 * half);
    default: /* u32, and an f32's bits */
        return be32(p);
    }
}

void skies_effect_set(uint8_t *payload, const SkiesEffectField *field, int element, int half, int64_t value) {
    uint8_t *p = payload + field->at + type_width(field->type) * element;
    switch (field->type) {
    case SKIES_EFFECT_U8:
    case SKIES_EFFECT_S8:
        p[0] = (uint8_t)value;
        break;
    case SKIES_EFFECT_U16:
    case SKIES_EFFECT_S16:
        put16(p, (uint32_t)value);
        break;
    case SKIES_EFFECT_KEYFRAME:
        put16(p + 2 * half, (uint32_t)value);
        break;
    default:
        put32(p, (uint32_t)value);
        break;
    }
}

/* ---- AKLZ ---------------------------------------------------------------------- */

/* "AKLZ", 12 bytes more with the big-endian unpacked size at +0x0C, then LZSS: flag bytes
 * read from the low bit (1 a literal), else a 12-bit window offset and a length of 3 to
 * 18, in a 4 KB window that starts zeroed with its write position at 0xFEE (as
 * src/engine/resource/aklz.c and tools/effects/effects.py read it). */
uint8_t *skies_effect_unpack(const uint8_t *data, size_t length, size_t *out_length) {
    uint8_t *out;
    if (length < 16 || memcmp(data, "AKLZ", 4) != 0) {
        out = malloc(length ? length : 1);
        if (out != NULL) {
            memcpy(out, data, length);
            *out_length = length;
        }
        return out;
    }
    uint32_t size = be32(data + 12);
    uint8_t window[4096] = {0};
    uint32_t pos = 0xFEE, n = 0;
    size_t i = 16;
    out = malloc(size ? size : 1);
    if (out == NULL) {
        return NULL;
    }
    while (n < size && i < length) {
        uint8_t flags = data[i++];
        for (int bit = 0; bit < 8 && n < size && i < length; bit++) {
            if (flags >> bit & 1) {
                out[n++] = window[pos] = data[i++];
                pos = (pos + 1) & 0xFFF;
            } else {
                if (i + 1 >= length) {
                    i = length;
                    break;
                }
                uint32_t offset = data[i] | (uint32_t)(data[i + 1] & 0xF0) << 4;
                uint32_t count = (data[i + 1] & 0xFu) + 3;
                i += 2;
                for (uint32_t k = 0; k < count && n < size; k++) {
                    out[n++] = window[pos] = window[(offset + k) & 0xFFF];
                    pos = (pos + 1) & 0xFFF;
                }
            }
        }
    }
    if (n < size) {
        free(out);
        return NULL;
    }
    *out_length = size;
    return out;
}

/* ---- Reading ------------------------------------------------------------------- */

int skies_effect_classify(const uint8_t *data, size_t length, const char *name) {
    size_t n = name != NULL ? strlen(name) : 0;
    if (n >= 4 && (strcmp(name + n - 4, ".sst") == 0 || strcmp(name + n - 4, ".SST") == 0)) {
        return SKIES_EFFECT_STAGE;
    }
    if (length < HEADER_SIZE) {
        return 0;
    }
    /* The headers skies_battle_std_to_host recognises. */
    if (be16(data + 2) == 4 && be32(data + 4) == 0 && be32(data + 8) == 0 && be16(data) != 0) {
        return SKIES_EFFECT_COMMANDS;
    }
    if (be16(data) == 0 && be16(data + 2) == 1 && be32(data + 4) != 0x14 && be32(data + 4) != 0x18) {
        return SKIES_EFFECT_ACTIONS;
    }
    return 0;
}

static uint8_t *copy_bytes(const uint8_t *from, size_t size, size_t available) {
    uint8_t *out = calloc(1, size ? size : 1);
    if (out != NULL) {
        memcpy(out, from, size < available ? size : available);
    }
    return out;
}

static int parse_commands(const uint8_t *data, size_t length, SkiesEffectFile *out, char *error, size_t error_size) {
    uint32_t entries = 0, pos = HEADER_SIZE;
    uint32_t declared = be32(data + 12);
    for (;; entries++, pos += ENTRY_SIZE) {
        if (pos + ENTRY_SIZE > length) {
            say(error, error_size, "no end entry within 0x%lX bytes", (long)length);
            return 0;
        }
        if ((int16_t)be16(data + pos) < 0) {
            break;
        }
    }
    if ((uint64_t)HEADER_SIZE + declared > length) {
        say(error, error_size, "the header declares 0x%lX bytes after it, the file has 0x%lX", (long)declared,
            (long)(length - HEADER_SIZE));
        return 0;
    }
    out->items = calloc(entries ? entries : 1, sizeof(*out->items));
    if (out->items == NULL) {
        return 0;
    }
    for (uint32_t i = 0; i < entries; i++) {
        const uint8_t *entry = data + HEADER_SIZE + i * ENTRY_SIZE;
        int id = (int16_t)be16(entry), group = (int16_t)be16(entry + 2);
        uint32_t size = be32(entry + 8), offset = be32(entry + 12);
        int type = skies_effect_find_command(group, id);
        if (type < 0) {
            say(error, error_size, "entry %ld has an unknown command type 0x%lX", (long)i, (long)(group << 8 | id));
            return 0;
        }
        if (size != skies_effect_command_types[type].size) {
            say(error, error_size, "entry %ld's payload has 0x%lX bytes, not its type's", (long)i, (long)size);
            return 0;
        }
        if (be32(entry + 4) != 0 || offset < (entries + 1) * ENTRY_SIZE || offset + size > declared) {
            say(error, error_size, "entry %ld's payload at +0x%lX is not where the game reads one", (long)i,
                (long)offset);
            return 0;
        }
        out->items[i].type = type;
        out->items[i].bytes = copy_bytes(data + HEADER_SIZE + offset, size, size);
        out->count = (int)i + 1;
        if (out->items[i].bytes == NULL) {
            return 0;
        }
    }
    return 1;
}

static int parse_actions(const uint8_t *data, size_t length, SkiesEffectFile *out, char *error, size_t error_size) {
    uint32_t count = be32(data + 8);
    if (count > (length - HEADER_SIZE) / SKIES_EFFECT_RECORD_SIZE) {
        say(error, error_size, "%ld records do not fit in 0x%lX bytes", (long)count, (long)length);
        return 0;
    }
    out->items = calloc(count ? count : 1, sizeof(*out->items));
    if (out->items == NULL) {
        return 0;
    }
    for (uint32_t i = 0; i < count; i++) {
        out->items[i].type = -1;
        out->items[i].bytes =
            copy_bytes(data + HEADER_SIZE + i * SKIES_EFFECT_RECORD_SIZE, SKIES_EFFECT_RECORD_SIZE, SKIES_EFFECT_RECORD_SIZE);
        out->count = (int)i + 1;
        if (out->items[i].bytes == NULL) {
            return 0;
        }
    }
    return 1;
}

/* A stage command buffer (battle_stage_layout_command_buffer): u32 count, count + 1
 * records of 0x10 bytes (the last {-1, -1}), the payloads back to back by type, then the
 * bytes after them. */
static int parse_stage_entry(const uint8_t *data, uint32_t size, SkiesEffectEntry *entry, char *error,
                             size_t error_size) {
    uint32_t count, pos;
    if (size < 4) {
        say(error, error_size, "entry of 0x%lX bytes", (long)size);
        return 0;
    }
    count = be32(data);
    if (count > 0xFF || 4 + (count + 1) * ENTRY_SIZE > size) {
        say(error, error_size, "%ld commands do not fit in 0x%lX bytes", (long)count, (long)size);
        return 0;
    }
    entry->items = calloc(count ? count : 1, sizeof(*entry->items));
    if (entry->items == NULL) {
        return 0;
    }
    pos = 4 + (count + 1) * ENTRY_SIZE;
    {
        const uint8_t *end = data + 4 + count * ENTRY_SIZE;
        if ((int16_t)be16(end) != -1 || (int16_t)be16(end + 2) != -1 || be32(end + 4) || be32(end + 8) ||
            be32(end + 12)) {
            say(error, error_size, "the end record is not {-1, -1, 0, 0, 0}");
            return 0;
        }
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *record = data + 4 + i * ENTRY_SIZE;
        int type = skies_effect_find_stage((int16_t)be16(record));
        uint32_t need;
        if (type < 0 || be16(record + 2) != 0 || be32(record + 4) != 0 || be32(record + 8) != 0) {
            say(error, error_size, "command %ld has an unknown type or group (0x%08lX)", (long)i,
                (long)be32(record));
            return 0;
        }
        need = skies_effect_stage_types[type].size;
        if (pos + need > size) {
            /* 41 entries on the disc end two (unread, zero) bytes into a last UV_FLIPBOOK. */
            if (i + 1 != count || pos + need - size > 2) {
                say(error, error_size, "command %ld runs 0x%lX bytes past the entry", (long)i,
                    (long)(pos + need - size));
                return 0;
            }
            entry->trim = pos + need - size;
        }
        entry->items[i].type = type;
        entry->items[i].bytes = copy_bytes(data + pos, need, size - pos);
        entry->count = (int)i + 1;
        if (entry->items[i].bytes == NULL) {
            return 0;
        }
        pos += need - entry->trim;
    }
    entry->tail_size = size - pos;
    entry->tail = copy_bytes(data + pos, entry->tail_size, entry->tail_size);
    return entry->tail != NULL;
}

static int parse_stage(const uint8_t *data, size_t length, SkiesEffectFile *out, char *error, size_t error_size) {
    int count;
    if (length < ARCHIVE_HEADER_SIZE) {
        say(error, error_size, "shorter than the archive header");
        return 0;
    }
    count = (int16_t)be16(data + 4);
    if (count < 0 || ARCHIVE_HEADER_SIZE + (size_t)count * ENTRY_SIZE > length) {
        say(error, error_size, "the archive's %ld entries do not fit", (long)count);
        return 0;
    }
    out->entry = calloc(count ? (size_t)count : 1, sizeof(*out->entry));
    if (out->entry == NULL) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const uint8_t *e = data + ARCHIVE_HEADER_SIZE + (size_t)i * ENTRY_SIZE;
        uint32_t offset = be32(e + 4), size = be32(e + 8);
        char inner[200];
        out->entries = i + 1;
        out->entry[i].key = (int32_t)be32(e);
        if (offset > length || size > length - offset) {
            say(error, error_size, "entry %ld runs past the file", (long)i);
            return 0;
        }
        if (!parse_stage_entry(data + offset, size, &out->entry[i], inner, sizeof(inner))) {
            if (error != NULL && error_size != 0) {
                snprintf(error, error_size, "entry %d: %s", i, inner);
            }
            return 0;
        }
    }
    return 1;
}

int skies_effect_parse(int format, const uint8_t *data, size_t length, SkiesEffectFile *out, char *error,
                       size_t error_size) {
    int ok;
    memset(out, 0, sizeof(*out));
    out->format = format;
    if (error != NULL && error_size != 0) {
        error[0] = 0;
    }
    if (format != SKIES_EFFECT_STAGE && length < HEADER_SIZE) {
        say(error, error_size, "shorter than the header");
        return 0;
    }
    switch (format) {
    case SKIES_EFFECT_COMMANDS:
        ok = parse_commands(data, length, out, error, error_size);
        break;
    case SKIES_EFFECT_ACTIONS:
        ok = parse_actions(data, length, out, error, error_size);
        break;
    case SKIES_EFFECT_STAGE:
        ok = parse_stage(data, length, out, error, error_size);
        break;
    default:
        say(error, error_size, "not an effect file");
        ok = 0;
        break;
    }
    if (!ok) {
        if (error != NULL && error_size != 0 && error[0] == 0) {
            snprintf(error, error_size, "out of memory");
        }
        skies_effect_free(out);
    }
    return ok;
}

/* ---- Building ------------------------------------------------------------------ */

/* A command table: {u16 entries, u16 4, u32 0, u32 0, u32 bytes after the header}, the
 * entries {id, group, 0, size, offset from the first entry}, the end {-1, -1, 0, 0, the
 * total}, the payloads each at the next multiple of 8, the total a multiple of 8 (the
 * layout of all 217 tables on the disc). */
static uint8_t *build_commands(const SkiesEffectFile *file, size_t *length, char *error, size_t error_size) {
    uint32_t pos = (uint32_t)(file->count + 1) * ENTRY_SIZE, total;
    uint32_t *offsets = calloc((size_t)file->count + 1, sizeof(uint32_t));
    uint8_t *out;
    if (offsets == NULL) {
        return NULL;
    }
    if (file->count >= 0x7FFF) {
        say(error, error_size, "%ld commands are more than a table holds", (long)file->count);
        free(offsets);
        return NULL;
    }
    for (int i = 0; i < file->count; i++) {
        pos = align(pos, 8);
        offsets[i] = pos;
        pos += skies_effect_command_types[file->items[i].type].size;
    }
    total = align(pos, 8);
    out = calloc(1, HEADER_SIZE + total);
    if (out == NULL) {
        free(offsets);
        return NULL;
    }
    put16(out, (uint32_t)file->count + 1);
    put16(out + 2, 4);
    put32(out + 12, total);
    for (int i = 0; i < file->count; i++) {
        const SkiesEffectType *type = &skies_effect_command_types[file->items[i].type];
        uint8_t *entry = out + HEADER_SIZE + (size_t)i * ENTRY_SIZE;
        put16(entry, (uint32_t)type->id);
        put16(entry + 2, (uint32_t)type->group);
        put32(entry + 8, type->size);
        put32(entry + 12, offsets[i]);
        memcpy(out + HEADER_SIZE + offsets[i], file->items[i].bytes, type->size);
    }
    {
        uint8_t *end = out + HEADER_SIZE + (size_t)file->count * ENTRY_SIZE;
        put16(end, 0xFFFF);
        put16(end + 2, 0xFFFF);
        put32(end + 12, total);
    }
    free(offsets);
    *length = HEADER_SIZE + total;
    return out;
}

/* A record table: {s16 0, s16 1, u32 0, u32 count, u32 0} and the records (+0x04 and
 * +0x0C are stale on the disc and replaced by the loaders). */
static uint8_t *build_actions(const SkiesEffectFile *file, size_t *length) {
    uint8_t *out = calloc(1, HEADER_SIZE + (size_t)file->count * SKIES_EFFECT_RECORD_SIZE);
    if (out == NULL) {
        return NULL;
    }
    put16(out + 2, 1);
    put32(out + 8, (uint32_t)file->count);
    for (int i = 0; i < file->count; i++) {
        memcpy(out + HEADER_SIZE + (size_t)i * SKIES_EFFECT_RECORD_SIZE, file->items[i].bytes, SKIES_EFFECT_RECORD_SIZE);
    }
    *length = HEADER_SIZE + (size_t)file->count * SKIES_EFFECT_RECORD_SIZE;
    return out;
}

static uint32_t stage_entry_size(const SkiesEffectEntry *entry) {
    uint32_t size = 4 + (uint32_t)(entry->count + 1) * ENTRY_SIZE;
    for (int i = 0; i < entry->count; i++) {
        size += skies_effect_stage_types[entry->items[i].type].size;
    }
    return size - entry->trim + entry->tail_size;
}

/* A stage archive: {0, -1, count, -1} (the halfwords around the count are read by no
 * unit), the entries {key, offset, size, -1}, each entry's buffer at the next multiple
 * of 32. A buffer: the count, the records {type, 0, 0, 0, 0} and the end {-1, -1, 0, 0,
 * 0} (the loader stores each payload's address in a record's last word), the payloads,
 * the tail. */
static uint8_t *build_stage(const SkiesEffectFile *file, size_t *length, char *error, size_t error_size) {
    uint32_t pos = ARCHIVE_HEADER_SIZE + (uint32_t)file->entries * ENTRY_SIZE;
    uint8_t *out;
    if (file->entries > 0x7FFF) {
        say(error, error_size, "%ld entries are more than an archive holds", (long)file->entries);
        return NULL;
    }
    for (int i = 0; i < file->entries; i++) {
        const SkiesEffectEntry *entry = &file->entry[i];
        if (entry->count > 0xFF) {
            say(error, error_size, "entry %ld has %ld commands, more than 255", (long)i, (long)entry->count);
            return NULL;
        }
        if (entry->trim != 0) {
            const SkiesEffectItem *last = entry->count ? &entry->items[entry->count - 1] : NULL;
            uint32_t size = last ? skies_effect_stage_types[last->type].size : 0;
            if (last == NULL || entry->tail_size != 0 || entry->trim > size) {
                say(error, error_size, "entry %ld trims more than its last payload", (long)i);
                return NULL;
            }
            for (uint32_t k = size - entry->trim; k < size; k++) {
                if (last->bytes[k] != 0) {
                    say(error, error_size, "entry %ld trims bytes of its last payload that are not zero",
                        (long)i);
                    return NULL;
                }
            }
        }
        pos = align(pos, ARCHIVE_ALIGN) + stage_entry_size(entry);
    }
    out = calloc(1, pos ? pos : 1);
    if (out == NULL) {
        return NULL;
    }
    put16(out + 2, 0xFFFF);
    put16(out + 4, (uint32_t)file->entries);
    put16(out + 6, 0xFFFF);
    pos = ARCHIVE_HEADER_SIZE + (uint32_t)file->entries * ENTRY_SIZE;
    for (int i = 0; i < file->entries; i++) {
        const SkiesEffectEntry *entry = &file->entry[i];
        uint8_t *e = out + ARCHIVE_HEADER_SIZE + (size_t)i * ENTRY_SIZE;
        uint32_t size = stage_entry_size(entry), at;
        uint8_t *buffer;
        pos = align(pos, ARCHIVE_ALIGN);
        put32(e, (uint32_t)entry->key);
        put32(e + 4, pos);
        put32(e + 8, size);
        put32(e + 12, 0xFFFFFFFFu);
        buffer = out + pos;
        put32(buffer, (uint32_t)entry->count);
        for (int k = 0; k < entry->count; k++) {
            put16(buffer + 4 + (size_t)k * ENTRY_SIZE, (uint32_t)skies_effect_stage_types[entry->items[k].type].id);
        }
        put16(buffer + 4 + (size_t)entry->count * ENTRY_SIZE, 0xFFFF);
        put16(buffer + 6 + (size_t)entry->count * ENTRY_SIZE, 0xFFFF);
        at = 4 + (uint32_t)(entry->count + 1) * ENTRY_SIZE;
        for (int k = 0; k < entry->count; k++) {
            uint32_t n = skies_effect_stage_types[entry->items[k].type].size;
            if (k + 1 == entry->count) {
                n -= entry->trim;
            }
            memcpy(buffer + at, entry->items[k].bytes, n);
            at += n;
        }
        if (entry->tail_size) {
            memcpy(buffer + at, entry->tail, entry->tail_size);
        }
        pos += size;
    }
    *length = pos;
    return out;
}

uint8_t *skies_effect_build(const SkiesEffectFile *file, size_t *length, char *error, size_t error_size) {
    switch (file->format) {
    case SKIES_EFFECT_COMMANDS:
        return build_commands(file, length, error, error_size);
    case SKIES_EFFECT_ACTIONS:
        return build_actions(file, length);
    case SKIES_EFFECT_STAGE:
        return build_stage(file, length, error, error_size);
    default:
        say(error, error_size, "not an effect file");
        return NULL;
    }
}

/* ---- Comparing ----------------------------------------------------------------- */

static int same_range(const uint8_t *a, size_t a_length, const uint8_t *b, size_t b_length, size_t at, size_t size,
                      const char *what, char *where, size_t where_size) {
    if (at + size > a_length || at + size > b_length) {
        say(where, where_size, "%s: +0x%lX..+0x%lX is past the end", what, (long)at, (long)(at + size));
        return 0;
    }
    for (size_t k = 0; k < size; k++) {
        if (a[at + k] != b[at + k]) {
            say(where, where_size, "%s: byte +0x%lX differs (+0x%lX into it)", what, (long)(at + k), (long)k);
            return 0;
        }
    }
    return 1;
}

static int same_commands(const uint8_t *a, size_t al, const uint8_t *b, size_t bl, char *where, size_t ws) {
    uint32_t entries = 0, declared;
    if (al < HEADER_SIZE || !same_range(a, al, b, bl, 0, HEADER_SIZE, "the header", where, ws)) {
        return 0;
    }
    declared = be32(a + 12);
    while (HEADER_SIZE + (entries + 1) * ENTRY_SIZE <= al && (int16_t)be16(a + HEADER_SIZE + entries * ENTRY_SIZE) >= 0) {
        entries++;
    }
    if (!same_range(a, al, b, bl, HEADER_SIZE, (entries + 1) * ENTRY_SIZE, "the entries", where, ws)) {
        return 0;
    }
    for (uint32_t i = 0; i < entries; i++) {
        const uint8_t *entry = a + HEADER_SIZE + i * ENTRY_SIZE;
        uint32_t size = be32(entry + 8), offset = be32(entry + 12);
        char what[64];
        snprintf(what, sizeof(what), "the payload of entry %u", i);
        if (offset + size > declared ||
            !same_range(a, al, b, bl, HEADER_SIZE + offset, size, what, where, ws)) {
            if (offset + size > declared) {
                say(where, ws, "%s ends past the declared 0x%lX bytes", what, (long)declared);
            }
            return 0;
        }
    }
    return 1;
}

static int same_actions(const uint8_t *a, size_t al, const uint8_t *b, size_t bl, char *where, size_t ws) {
    uint32_t count;
    if (al < HEADER_SIZE || !same_range(a, al, b, bl, 0, 4, "the header's key", where, ws) ||
        !same_range(a, al, b, bl, 8, 4, "the record count", where, ws)) {
        return 0;
    }
    count = be32(a + 8);
    return same_range(a, al, b, bl, HEADER_SIZE, (size_t)count * SKIES_EFFECT_RECORD_SIZE, "the records", where, ws);
}

static int same_stage(const uint8_t *a, size_t al, const uint8_t *b, size_t bl, char *where, size_t ws) {
    int count;
    if (al < ARCHIVE_HEADER_SIZE || !same_range(a, al, b, bl, 4, 2, "the entry count", where, ws)) {
        return 0;
    }
    count = (int16_t)be16(a + 4);
    for (int i = 0; i < count; i++) {
        size_t e = ARCHIVE_HEADER_SIZE + (size_t)i * ENTRY_SIZE;
        uint32_t ao, as, bo, bs, records;
        char what[64];
        snprintf(what, sizeof(what), "entry %d's key and size", i);
        if (!same_range(a, al, b, bl, e, 4, what, where, ws) || !same_range(a, al, b, bl, e + 8, 4, what, where, ws)) {
            return 0;
        }
        ao = be32(a + e + 4);
        as = be32(a + e + 8);
        bo = be32(b + e + 4);
        bs = be32(b + e + 8);
        if (ao > al || as > al - ao || bo > bl || bs > bl - bo || as < 4) {
            say(where, ws, "entry %ld lies outside its file", (long)i);
            return 0;
        }
        records = be32(a + ao) + 1;
        for (uint32_t k = 0; k < as; k++) {
            /* A record's last word is stale on the disc: the loader stores its payload's
             * address there (battle_stage_layout_command_buffer). */
            if (k >= 4 && k < 4 + records * ENTRY_SIZE && (k - 4) % ENTRY_SIZE >= 12) {
                continue;
            }
            if (a[ao + k] != b[bo + k]) {
                say(where, ws, "entry %ld: byte +0x%lX differs", (long)i, (long)k);
                return 0;
            }
        }
    }
    return 1;
}

int skies_effect_same_reads(int format, const uint8_t *disc, size_t disc_length, const uint8_t *built,
                            size_t built_length, char *where, size_t where_size) {
    switch (format) {
    case SKIES_EFFECT_COMMANDS:
        return same_commands(disc, disc_length, built, built_length, where, where_size);
    case SKIES_EFFECT_ACTIONS:
        return same_actions(disc, disc_length, built, built_length, where, where_size);
    case SKIES_EFFECT_STAGE:
        return same_stage(disc, disc_length, built, built_length, where, where_size);
    default:
        return 0;
    }
}

uint64_t skies_effect_fingerprint(const SkiesEffectFile *file) {
    size_t length = 0;
    uint8_t *bytes = skies_effect_build(file, &length, NULL, 0);
    uint64_t hash = 0xCBF29CE484222325ull; /* FNV-1a */
    if (bytes == NULL) {
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ bytes[i]) * 0x100000001B3ull;
    }
    free(bytes);
    return hash;
}

void skies_effect_free(SkiesEffectFile *file) {
    for (int i = 0; i < file->count; i++) {
        free(file->items[i].bytes);
    }
    free(file->items);
    for (int i = 0; i < file->entries; i++) {
        for (int k = 0; k < file->entry[i].count; k++) {
            free(file->entry[i].items[k].bytes);
        }
        free(file->entry[i].items);
        free(file->entry[i].tail);
    }
    free(file->entry);
    memset(file, 0, sizeof(*file));
}
