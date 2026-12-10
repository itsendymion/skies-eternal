/*
 * A map's object list read from and written back to a model file's bytes
 * (map_objects.h, docs/map-objects.md, decision 0026).
 */

#include "map_objects.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAP_WORD 0x47415020u /* "GAP ": the padding after the lists */
#define TEXTURE_ENTRY_SIZE 12u
#define MAX_COUNT 0x100000u  /* far above any record or list on the disc */

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void put32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static int fail(char *error, size_t size, const char *format, ...) {
    va_list args;
    if (error != NULL && size > 0) {
        va_start(args, format);
        vsnprintf(error, size, format, args);
        va_end(args);
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Sizes */

static size_t list_size(const SkiesMapList *list) {
    return list->present ? 4 + 4 * (size_t)list->count : 0;
}

static size_t texture_size(const SkiesMapObject *object) {
    return object->has_textures ? 8 + (TEXTURE_ENTRY_SIZE + SKIES_MAP_NAME_SIZE) * (size_t)object->texture_count : 0;
}

static size_t lists_end(const SkiesMapObjects *objects) {
    size_t at = SKIES_MAP_HEADER_SIZE + SKIES_MAP_RECORD_SIZE * (size_t)objects->count;
    for (uint32_t i = 0; i < objects->count; i++) {
        for (int k = 0; k < SKIES_MAP_LISTS; k++) {
            at += list_size(&objects->objects[i].lists[k]);
        }
        at += texture_size(&objects->objects[i]);
    }
    return at;
}

size_t skies_map_objects_size(const SkiesMapObjects *objects) {
    return (lists_end(objects) + 0x1F) & ~(size_t)0x1F;
}

/* --------------------------------------------------------------------------- */
/* Reading */

/* A name field: text, a terminator, then zeros (as every name on the disc is). */
static int read_name(const uint8_t *p, char *out) {
    size_t n = 0;
    while (n < SKIES_MAP_NAME_SIZE && p[n] != 0) {
        if (p[n] < 0x20 || p[n] >= 0x7F) {
            return 0;
        }
        n++;
    }
    if (n == SKIES_MAP_NAME_SIZE) {
        return 0;
    }
    for (size_t i = n; i < SKIES_MAP_NAME_SIZE; i++) {
        if (p[i] != 0) {
            return 0;
        }
    }
    memcpy(out, p, n);
    out[n] = 0;
    return 1;
}

typedef struct Reader {
    const uint8_t *file;
    size_t length;
    size_t at; /* where the next list must start */
    char *error;
    size_t error_size;
} Reader;

static int read_list(Reader *r, uint32_t offset, SkiesMapList *list, uint32_t index, const char *what) {
    uint32_t count;
    memset(list, 0, sizeof(*list));
    if (offset == 0) {
        return 1;
    }
    if (offset != r->at) {
        return fail(r->error, r->error_size, "record %u: its %s list is at 0x%X, not 0x%zX where the layout puts it",
                    index, what, offset, r->at);
    }
    if ((size_t)offset + 4 > r->length) {
        return fail(r->error, r->error_size, "record %u: its %s list is past the file", index, what);
    }
    count = be32(r->file + offset);
    if (count > MAX_COUNT || (size_t)offset + 4 + 4 * (size_t)count > r->length) {
        return fail(r->error, r->error_size, "record %u: its %s list's count 0x%X runs past the file", index, what,
                    count);
    }
    list->present = 1;
    list->count = count;
    if (count > 0) {
        list->items = malloc(4 * (size_t)count);
        if (list->items == NULL) {
            return fail(r->error, r->error_size, "out of memory");
        }
        for (uint32_t i = 0; i < count; i++) {
            list->items[i] = be32(r->file + offset + 4 + 4 * i);
        }
    }
    r->at += list_size(list);
    return 1;
}

static int read_textures(Reader *r, uint32_t offset, SkiesMapObject *object, uint32_t index) {
    uint32_t entries, count, names;
    if (offset == 0) {
        return 1;
    }
    if (offset != r->at || (size_t)offset + 8 > r->length) {
        return fail(r->error, r->error_size, "record %u: its texture list is at 0x%X, not 0x%zX where the layout puts it",
                    index, offset, r->at);
    }
    entries = be32(r->file + offset);
    count = be32(r->file + offset + 4);
    if (entries != offset + 8 || count > MAX_COUNT ||
        (size_t)entries + (TEXTURE_ENTRY_SIZE + SKIES_MAP_NAME_SIZE) * (size_t)count > r->length) {
        return fail(r->error, r->error_size, "record %u: its texture list {0x%X, %u} is not laid out as on the disc",
                    index, entries, count);
    }
    names = entries + TEXTURE_ENTRY_SIZE * count;
    object->has_textures = 1;
    object->texture_count = count;
    if (count > 0) {
        object->textures = calloc(count, SKIES_MAP_NAME_SIZE);
        if (object->textures == NULL) {
            return fail(r->error, r->error_size, "out of memory");
        }
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *entry = r->file + entries + TEXTURE_ENTRY_SIZE * i;
        if (be32(entry) != names + SKIES_MAP_NAME_SIZE * i || be32(entry + 4) != 0 || be32(entry + 8) != 0) {
            return fail(r->error, r->error_size, "record %u: texture %u's entry is not laid out as on the disc", index,
                        i);
        }
        if (!read_name(r->file + names + SKIES_MAP_NAME_SIZE * i, object->textures[i])) {
            return fail(r->error, r->error_size, "record %u: texture %u's name is not plain text", index, i);
        }
    }
    r->at += texture_size(object);
    return 1;
}

int skies_map_objects_read(const uint8_t *file, size_t length, SkiesMapObjects *out, char *error, size_t error_size) {
    static const char *const what[SKIES_MAP_LISTS] = {"links", "reveals", "parameter", "model", "ground", "motion"};
    Reader r = {file, length, 0, error, error_size};
    uint32_t count, records, start, end;

    memset(out, 0, sizeof(*out));
    if (length < SKIES_MAP_HEADER_SIZE || memcmp(file + 0x14, "NMLD", 4) != 0) {
        return fail(error, error_size, "not a model file with an object list (no \"NMLD\" at +0x14)");
    }
    count = be32(file);
    records = be32(file + 4);
    start = be32(file + 8);
    end = be32(file + 0xC);
    if (count > MAX_COUNT || records != SKIES_MAP_HEADER_SIZE ||
        start != SKIES_MAP_HEADER_SIZE + SKIES_MAP_RECORD_SIZE * count || end < start || end > length) {
        return fail(error, error_size, "header {count %u, records 0x%X, lists 0x%X..0x%X} is not laid out as on the disc",
                    count, records, start, end);
    }
    out->count = count;
    out->objects = count > 0 ? calloc(count, sizeof(SkiesMapObject)) : NULL;
    if (count > 0 && out->objects == NULL) {
        return fail(error, error_size, "out of memory");
    }
    r.at = start;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *record = file + records + SKIES_MAP_RECORD_SIZE * i;
        SkiesMapObject *object = &out->objects[i];
        object->id = be32(record);
        object->key = be32(record + 4);
        if (!read_name(record + 0x24, object->name)) {
            skies_map_objects_free(out);
            return fail(error, error_size, "record %u: its name is not plain text", i);
        }
        for (int k = 0; k < 9; k++) {
            object->place[k] = be32(record + 0x44 + 4 * k);
        }
        for (int k = 0; k < SKIES_MAP_LISTS; k++) {
            if (!read_list(&r, be32(record + 8 + 4 * k), &object->lists[k], i, what[k])) {
                skies_map_objects_free(out);
                return 0;
            }
        }
        if (!read_textures(&r, be32(record + 0x20), object, i)) {
            skies_map_objects_free(out);
            return 0;
        }
    }
    if (((r.at + 0x1F) & ~(size_t)0x1F) != end) {
        skies_map_objects_free(out);
        return fail(error, error_size, "the lists end at 0x%zX, but the header says 0x%X", r.at, end);
    }
    for (size_t at = r.at; at < end; at += 4) {
        if (be32(file + at) != GAP_WORD) {
            skies_map_objects_free(out);
            return fail(error, error_size, "the padding at 0x%zX is not \"GAP \"", at);
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Writing */

static size_t write_list(uint8_t *out, size_t at, const SkiesMapList *list) {
    put32(out + at, list->count);
    for (uint32_t i = 0; i < list->count; i++) {
        put32(out + at + 4 + 4 * i, list->items[i]);
    }
    return at + list_size(list);
}

void skies_map_objects_write(const SkiesMapObjects *objects, uint8_t *out) {
    size_t end = lists_end(objects), size = skies_map_objects_size(objects);
    size_t at = SKIES_MAP_HEADER_SIZE + SKIES_MAP_RECORD_SIZE * (size_t)objects->count;

    memset(out, 0, size);
    put32(out, objects->count);
    put32(out + 4, SKIES_MAP_HEADER_SIZE);
    put32(out + 8, (uint32_t)at);
    put32(out + 0xC, (uint32_t)size);
    for (uint32_t i = 0; i < objects->count; i++) {
        const SkiesMapObject *object = &objects->objects[i];
        uint8_t *record = out + SKIES_MAP_HEADER_SIZE + SKIES_MAP_RECORD_SIZE * i;
        put32(record, object->id);
        put32(record + 4, object->key);
        for (int k = 0; k < SKIES_MAP_LISTS; k++) {
            if (object->lists[k].present) {
                put32(record + 8 + 4 * k, (uint32_t)at);
                at = write_list(out, at, &object->lists[k]);
            }
        }
        if (object->has_textures) {
            size_t entries = at + 8, names = entries + TEXTURE_ENTRY_SIZE * (size_t)object->texture_count;
            put32(record + 0x20, (uint32_t)at);
            put32(out + at, (uint32_t)entries);
            put32(out + at + 4, object->texture_count);
            for (uint32_t t = 0; t < object->texture_count; t++) {
                put32(out + entries + TEXTURE_ENTRY_SIZE * t, (uint32_t)(names + SKIES_MAP_NAME_SIZE * t));
                memcpy(out + names + SKIES_MAP_NAME_SIZE * t, object->textures[t],
                       strnlen(object->textures[t], SKIES_MAP_NAME_SIZE - 1));
            }
            at += texture_size(object);
        }
        memcpy(record + 0x24, object->name, strnlen(object->name, SKIES_MAP_NAME_SIZE - 1));
        for (int k = 0; k < 9; k++) {
            put32(record + 0x44 + 4 * k, object->place[k]);
        }
    }
    for (at = end; at < size; at += 4) {
        put32(out + at, GAP_WORD);
    }
}

uint64_t skies_map_objects_fingerprint(const uint8_t *section, size_t length) {
    uint64_t hash = 0xCBF29CE484222325ull;
    uint32_t end;
    if (length < SKIES_MAP_HEADER_SIZE) {
        return 0;
    }
    end = be32(section + 0xC);
    if (end < SKIES_MAP_HEADER_SIZE || end > length) {
        return 0;
    }
    for (size_t i = 0; i < end; i++) {
        if (i >= 0x10 && i < SKIES_MAP_HEADER_SIZE) {
            continue; /* the texture table's offset and "NMLD" belong to the rest of the file */
        }
        hash ^= section[i];
        hash *= 0x100000001B3ull;
    }
    return hash;
}

/* --------------------------------------------------------------------------- */

static int lists_equal(const SkiesMapList *a, const SkiesMapList *b) {
    return a->present == b->present && a->count == b->count &&
           (a->count == 0 || memcmp(a->items, b->items, 4 * (size_t)a->count) == 0);
}

int skies_map_objects_equal(const SkiesMapObjects *a, const SkiesMapObjects *b) {
    if (a->count != b->count) {
        return 0;
    }
    for (uint32_t i = 0; i < a->count; i++) {
        const SkiesMapObject *x = &a->objects[i], *y = &b->objects[i];
        if (x->id != y->id || x->key != y->key || strcmp(x->name, y->name) != 0 ||
            memcmp(x->place, y->place, sizeof(x->place)) != 0 || x->has_textures != y->has_textures ||
            x->texture_count != y->texture_count) {
            return 0;
        }
        for (int k = 0; k < SKIES_MAP_LISTS; k++) {
            if (!lists_equal(&x->lists[k], &y->lists[k])) {
                return 0;
            }
        }
        for (uint32_t t = 0; t < x->texture_count; t++) {
            if (strcmp(x->textures[t], y->textures[t]) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

void skies_map_object_clear(SkiesMapObject *object) {
    for (int k = 0; k < SKIES_MAP_LISTS; k++) {
        free(object->lists[k].items);
    }
    free(object->textures);
    memset(object, 0, sizeof(*object));
}

void skies_map_objects_free(SkiesMapObjects *objects) {
    for (uint32_t i = 0; i < objects->count && objects->objects != NULL; i++) {
        skies_map_object_clear(&objects->objects[i]);
    }
    free(objects->objects);
    objects->objects = NULL;
    objects->count = 0;
}

/* --------------------------------------------------------------------------- */
/* Command streams */

unsigned skies_map_params_commands(const SkiesMapList *params, SkiesMapCommandVisitor visit, void *context) {
    unsigned at = 8, end = params->count;
    if (!params->present || end <= 8) {
        return 0;
    }
    /* Walk first, so that a list that is not a stream visits nothing. */
    while (at < end) {
        unsigned length = params->items[at] >> 16, key = params->items[at] & 0xFFFF;
        if (key == 0) {
            if (length != 0) {
                return 0;
            }
            break;
        }
        if (length == 0 || at + 1 + length > end) {
            return 0;
        }
        at += 1 + length;
    }
    if (at >= end) {
        return 0;
    }
    if (visit != NULL) {
        for (unsigned i = 8; i < at; i += 1 + (params->items[i] >> 16)) {
            visit(context, params->items[i] & 0xFFFF, params->items + i + 1, params->items[i] >> 16);
        }
    }
    return at + 1;
}

/* model_data.c's MAX_COMMAND_KEY and command_stream, on the words as values. */
#define HOST_MAX_COMMAND_KEY 0x40u

unsigned skies_map_params_host_stream(const SkiesMapList *params) {
    unsigned at = 8, end = params->count;
    if (!params->present || end <= 8) {
        return 8;
    }
    while (at < end) {
        unsigned length = params->items[at] >> 16, key = params->items[at] & 0xFFFF;
        if (key == 0) {
            return length == 0 ? at + 1 : 8;
        }
        if (key > HOST_MAX_COMMAND_KEY || length == 0 || at + 1 + length > end) {
            return 8;
        }
        at += 1 + length;
    }
    return at == end ? at : 8;
}

void skies_map_params_host_words(const SkiesMapList *params, uint32_t *out) {
    unsigned stream = skies_map_params_host_stream(params);
    for (uint32_t i = 0; i < params->count; i++) {
        out[i] = params->items[i];
    }
    for (unsigned i = 8; i < stream; i += 1 + (params->items[i] >> 16)) {
        uint32_t header = params->items[i];
        out[i] = (header & 0xFFFF) << 16 | header >> 16;
    }
}

/* Whether `item` is an item of list `list` of any object of `disc`. */
static int disc_names(const SkiesMapObjects *disc, int list, uint32_t item) {
    for (uint32_t i = 0; i < disc->count; i++) {
        const SkiesMapList *l = &disc->objects[i].lists[list];
        for (uint32_t j = 0; j < l->count; j++) {
            if (l->items[j] == item) {
                return 1;
            }
        }
    }
    return 0;
}

int skies_map_objects_check_edit(const SkiesMapObjects *disc, const SkiesMapObjects *edit, char *error,
                                 size_t error_size) {
    static const char *const names[SKIES_MAP_LISTS] = {"links", "reveals", "params", "models", "ground", "motions"};
    for (uint32_t i = 0; i < edit->count; i++) {
        for (int list = SKIES_MAP_MODELS; list <= SKIES_MAP_MOTIONS; list++) {
            const SkiesMapList *l = &edit->objects[i].lists[list];
            for (uint32_t j = 0; j < l->count; j++) {
                if (l->items[j] != 0 && !disc_names(disc, list, l->items[j])) {
                    return fail(error, error_size,
                                "object %u: %s names 0x%X, which no object of the disc's map names in its %s; an "
                                "object can only use the chunks the map already loads for that list",
                                i, names[list], l->items[j], names[list]);
                }
            }
        }
    }
    return 1;
}
