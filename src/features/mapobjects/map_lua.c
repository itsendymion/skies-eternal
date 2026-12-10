/*
 * Map object lists as Lua data: the writer --extract-maps uses and the reader the game
 * and --verify-maps use (map_lua.h, docs/map-objects.md, decision 0026).
 */

#include "map_lua.h"
#include "map_kinds_generated.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_WIDTH 100

/* --------------------------------------------------------------------------- */
/* Kinds and parameter names */

static const SkiesMapKind *kind_by_name(const char *name) {
    for (int i = 0; i < SKIES_MAP_KIND_COUNT; i++) {
        if (strcmp(skies_map_kinds[i].name, name) == 0) {
            return &skies_map_kinds[i];
        }
    }
    return NULL;
}

static const SkiesMapKind *kind_by_value(long long value) {
    for (int i = 0; i < SKIES_MAP_KIND_COUNT; i++) {
        if (skies_map_kinds[i].value == value) {
            return &skies_map_kinds[i];
        }
    }
    return NULL;
}

const char *skies_map_kind_name(long long value) {
    const SkiesMapKind *kind = kind_by_value(value);
    return kind != NULL ? kind->name : NULL;
}

void skies_map_lua_install(lua_State *L) {
    SkiesScriptConstant constants[SKIES_MAP_KIND_COUNT];
    for (int i = 0; i < SKIES_MAP_KIND_COUNT; i++) {
        constants[i].name = skies_map_kinds[i].constant;
        constants[i].value = skies_map_kinds[i].value;
    }
    skies_script_set_constants(L, "kinds", constants, SKIES_MAP_KIND_COUNT);
}

/* The name and type of parameter `index` of `kind`: the kind's own, else the header's,
 * else p<index> with no type (0). `name` holds at least 16 bytes. */
static char param_name(const SkiesMapKind *kind, unsigned index, char *name, size_t size) {
    for (int i = 0; kind != NULL && i < kind->param_count; i++) {
        if ((unsigned)kind->params[i].index == index) {
            snprintf(name, size, "%s", kind->params[i].name);
            return kind->params[i].type;
        }
    }
    for (int i = 0; i < SKIES_MAP_HEADER_PARAM_COUNT; i++) {
        if ((unsigned)skies_map_header_params[i].index == index) {
            snprintf(name, size, "%s", skies_map_header_params[i].name);
            return skies_map_header_params[i].type;
        }
    }
    snprintf(name, size, "p%u", index);
    return 0;
}

/* The index a parameter name stands for in `kind`, or -1. */
static long param_index(const SkiesMapKind *kind, const char *name) {
    char *end;
    for (int i = 0; kind != NULL && i < kind->param_count; i++) {
        if (strcmp(kind->params[i].name, name) == 0) {
            return kind->params[i].index;
        }
    }
    for (int i = 0; i < SKIES_MAP_HEADER_PARAM_COUNT; i++) {
        if (strcmp(skies_map_header_params[i].name, name) == 0) {
            char check[64];
            /* A header name stands for its index only where the kind has no name of its own. */
            param_name(kind, (unsigned)skies_map_header_params[i].index, check, sizeof(check));
            return strcmp(check, name) == 0 ? skies_map_header_params[i].index : -1;
        }
    }
    if (name[0] == 'p' && name[1] >= '0' && name[1] <= '9' && (name[1] != '0' || name[2] == 0)) {
        long index = strtol(name + 1, &end, 10);
        if (*end == 0 && index < 0x100000) {
            return index;
        }
    }
    return -1;
}

/* --------------------------------------------------------------------------- */
/* Writing */

typedef struct Text {
    char *data;
    size_t length, capacity;
    size_t line_start;
} Text;

static void put(Text *text, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
static void put(Text *text, const char *format, ...) {
    va_list args;
    for (;;) {
        size_t room = text->capacity - text->length;
        int needed;
        va_start(args, format);
        needed = vsnprintf(text->data + text->length, room, format, args);
        va_end(args);
        if (needed < 0) {
            return;
        }
        if ((size_t)needed < room) {
            for (int i = 0; i < needed; i++) {
                if (text->data[text->length + (size_t)i] == '\n') {
                    text->line_start = text->length + (size_t)i + 1;
                }
            }
            text->length += (size_t)needed;
            return;
        }
        text->capacity = text->capacity * 2 + (size_t)needed + 64;
        text->data = realloc(text->data, text->capacity);
        if (text->data == NULL) {
            abort();
        }
    }
}

/* Puts `item` after a separator, starting a new line at `indent` when the line is full. */
static void put_item(Text *text, int *first, int indent, const char *item) {
    size_t column = text->length - text->line_start;
    if (!*first) {
        if (column + 2 + strlen(item) > LINE_WIDTH) {
            put(text, ",\n%*s", indent, "");
        } else {
            put(text, ", ");
        }
    }
    put(text, "%s", item);
    *first = 0;
}

/* Whether `text` reads back (as Lua reads a number, then narrowed) to `bits`. */
static int reads_back(const char *text, uint32_t bits) {
    float back = (float)strtod(text, NULL);
    uint32_t check;
    memcpy(&check, &back, sizeof(check));
    return check == bits;
}

/* An f32 as the shortest decimal that reads back to the same bits, always with a point
 * or an exponent so that Lua reads a float: plain decimals from 0.0001 to a billion, an
 * exponent outside. 0 when it is not finite. */
static int format_float(uint32_t bits, char *out, size_t size) {
    float value;
    memcpy(&value, &bits, sizeof(value));
    if (!isfinite(value)) {
        return 0;
    }
    if (value == 0.0f || (fabsf(value) >= 1e-4f && fabsf(value) < 1e9f)) {
        for (int decimals = 1; decimals <= 14; decimals++) {
            size_t n;
            snprintf(out, size, "%.*f", decimals, (double)value);
            if (!reads_back(out, bits)) {
                continue;
            }
            n = strlen(out);
            while (n > 2 && out[n - 1] == '0' && out[n - 2] != '.') {
                out[--n] = 0;
            }
            return 1;
        }
    }
    for (int digits = 1; digits <= 9; digits++) {
        snprintf(out, size, "%.*g", digits, (double)value);
        if (reads_back(out, bits)) {
            break;
        }
    }
    if (strpbrk(out, ".e") == NULL) {
        strncat(out, ".0", size - strlen(out) - 1);
    }
    return 1;
}

/* A word whose meaning is not known: a small integer as such, a float that reads as a
 * designed value (seven digits or fewer) as a float, anything else in hex. */
static void format_word(uint32_t word, char *out, size_t size) {
    int32_t value = (int32_t)word;
    float f;
    memcpy(&f, &word, sizeof(f));
    if (value >= -1000000 && value <= 1000000) {
        snprintf(out, size, "%d", (int)value);
        return;
    }
    if (isfinite(f) && fabsf(f) >= 1e-5f && fabsf(f) <= 1e7f && format_float(word, out, size)) {
        char digits[32];
        int count = 0;
        snprintf(digits, sizeof(digits), "%s", out);
        for (char *p = digits; *p && *p != 'e'; p++) {
            count += *p >= '0' && *p <= '9';
        }
        if (count <= 8) {
            return;
        }
    }
    snprintf(out, size, "0x%08X", word);
}

/* A typed word; 0 when a float word is not finite. */
static int format_typed(char type, uint32_t word, char *out, size_t size) {
    switch (type) {
    case 'i':
        snprintf(out, size, "%d", (int)(int32_t)word);
        return 1;
    case 'x':
        snprintf(out, size, "0x%X", word);
        return 1;
    case 'f':
        return format_float(word, out, size);
    default:
        format_word(word, out, size);
        return 1;
    }
}

typedef struct CommandWriter {
    Text *text;
} CommandWriter;

static void write_command(void *context, unsigned key, const uint32_t *words, unsigned count) {
    CommandWriter *writer = context;
    char item[32];
    int first = 0;
    put(writer->text, "        { key = %u", key);
    for (unsigned i = 0; i < count; i++) {
        format_word(words[i], item, sizeof(item));
        put_item(writer->text, &first, 10, item);
    }
    put(writer->text, " },\n");
}

static int write_params(Text *text, const SkiesMapKind *kind, const SkiesMapList *params, unsigned object, char *error,
                        size_t error_size) {
    unsigned plain = params->count, after = 0;
    int first = 1;
    char item[96], name[64], value[48];

    if (kind != NULL && kind->commands) {
        after = skies_map_params_commands(params, NULL, NULL);
        if (after != 0) {
            plain = 8;
        }
    }
    if (params->count == 0) {
        put(text, "    params = {},\n");
        return 1;
    }
    put(text, "    params = {\n      ");
    for (unsigned i = 0; i < plain; i++) {
        char type = param_name(kind, i, name, sizeof(name));
        if (!format_typed(type, params->items[i], value, sizeof(value))) {
            snprintf(error, error_size, "object %u: parameter %s (0x%08X) is a float that is not finite", object,
                     name, params->items[i]);
            return 0;
        }
        snprintf(item, sizeof(item), "%s = %s", name, value);
        put_item(text, &first, 6, item);
    }
    put(text, ",\n");
    if (after != 0) {
        CommandWriter writer = {text};
        put(text, "      commands = {\n");
        skies_map_params_commands(params, write_command, &writer);
        put(text, "      },\n");
        if (after < params->count) {
            first = 1;
            put(text, "      after = { ");
            for (unsigned i = after; i < params->count; i++) {
                format_word(params->items[i], item, sizeof(item));
                put_item(text, &first, 8, item);
            }
            put(text, " },\n");
        }
    }
    put(text, "    },\n");
    return 1;
}

static void write_list(Text *text, const char *field, const SkiesMapList *list, int hex) {
    int first = 1;
    char item[24];
    if (!list->present) {
        return;
    }
    put(text, "%s = {", field);
    if (list->count == 0) {
        put(text, "}");
        return;
    }
    put(text, " ");
    for (uint32_t i = 0; i < list->count; i++) {
        if (hex) {
            snprintf(item, sizeof(item), "0x%X", list->items[i]);
        } else {
            snprintf(item, sizeof(item), "%u", list->items[i]);
        }
        put_item(text, &first, 6, item);
    }
    put(text, " }");
}

static int write_vector(Text *text, const char *field, const uint32_t *bits, unsigned object, char *error,
                        size_t error_size) {
    char value[3][48];
    for (int k = 0; k < 3; k++) {
        if (!format_float(bits[k], value[k], sizeof(value[k]))) {
            snprintf(error, error_size, "object %u: its %s is not finite", object, field);
            return 0;
        }
    }
    put(text, "%s = { %s, %s, %s }", field, value[0], value[1], value[2]);
    return 1;
}

char *skies_map_objects_to_lua(const SkiesMapObjects *objects, uint64_t source, const char *disc_path, char *error,
                               size_t error_size) {
    Text text = {0};
    text.capacity = 64 * 1024;
    text.data = malloc(text.capacity);
    if (text.data == NULL) {
        snprintf(error, error_size, "out of memory");
        return NULL;
    }
    put(&text,
        "-- The objects of %s on your disc, written by --extract-maps (converter %d).\n"
        "-- Edit them and play with --map-objects; the kinds and parameters are in\n"
        "-- docs/modding/map-objects.md. This is your disc's data: don't share it. A new\n"
        "-- extraction replaces this file.\n"
        "return {\n"
        "  source = 0x%016llX,\n"
        "  objects = {\n",
        disc_path, SKIES_MAP_CONVERTER_VERSION, (unsigned long long)source);
    for (uint32_t i = 0; i < objects->count; i++) {
        const SkiesMapObject *object = &objects->objects[i];
        const SkiesMapKind *kind = kind_by_name(object->name);
        if (kind == NULL) {
            snprintf(error, error_size, "object %u: its name '%s' is not a kind config/map_objects.json lists", i,
                     object->name);
            free(text.data);
            return NULL;
        }
        put(&text, "  { -- %u\n    kind = kinds.%s, id = %u, key = %u,\n    ", i, kind->constant, object->id,
            object->key);
        if (!write_vector(&text, "at", object->place, i, error, error_size) ||
            (put(&text, ", "), !write_vector(&text, "turn", object->place + 3, i, error, error_size)) ||
            (put(&text, ",\n    "), !write_vector(&text, "scale", object->place + 6, i, error, error_size))) {
            free(text.data);
            return NULL;
        }
        put(&text, ",\n");
        if (object->lists[SKIES_MAP_PARAMS].present &&
            !write_params(&text, kind, &object->lists[SKIES_MAP_PARAMS], i, error, error_size)) {
            free(text.data);
            return NULL;
        }
        if (object->lists[SKIES_MAP_LINKS].present || object->lists[SKIES_MAP_REVEALS].present) {
            put(&text, "    ");
            write_list(&text, "links", &object->lists[SKIES_MAP_LINKS], 0);
            put(&text, object->lists[SKIES_MAP_LINKS].present && object->lists[SKIES_MAP_REVEALS].present ? ", " : "");
            write_list(&text, "reveals", &object->lists[SKIES_MAP_REVEALS], 0);
            put(&text, ",\n");
        }
        if (object->lists[SKIES_MAP_MODELS].present || object->lists[SKIES_MAP_GROUND].present ||
            object->lists[SKIES_MAP_MOTIONS].present) {
            static const char *const fields[3] = {"models", "ground", "motions"};
            int any = 0;
            put(&text, "    ");
            for (int k = 0; k < 3; k++) {
                if (object->lists[SKIES_MAP_MODELS + k].present) {
                    put(&text, any ? ", " : "");
                    write_list(&text, fields[k], &object->lists[SKIES_MAP_MODELS + k], 1);
                    any = 1;
                }
            }
            put(&text, ",\n");
        }
        if (object->has_textures) {
            int first = 1;
            char item[48];
            put(&text, "    textures = {");
            if (object->texture_count > 0) {
                put(&text, " ");
            }
            for (uint32_t t = 0; t < object->texture_count; t++) {
                snprintf(item, sizeof(item), "\"%s\"", object->textures[t]);
                put_item(&text, &first, 6, item);
            }
            put(&text, "%s},\n", object->texture_count > 0 ? " " : "");
        }
        put(&text, "  },\n");
    }
    put(&text, "  },\n}\n");
    return text.data;
}

/* --------------------------------------------------------------------------- */
/* Reading */

typedef struct Reader {
    lua_State *L;
    const char *name;
    char *error;
    size_t error_size;
} Reader;

static int fail(Reader *r, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
static int fail(Reader *r, const char *format, ...) {
    char message[400];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    snprintf(r->error, r->error_size, "%s: %s", r->name, message);
    return 0;
}

/* The value at the top of the stack as a word: an integer as it is (-2^31 .. 2^32 - 1), a
 * float as f32 bits; for type 'f' an integer is a float's value, for 'i' and 'x' only an
 * integer will do. */
static int read_word(Reader *r, char type, uint32_t *out, const char *what, unsigned object) {
    lua_State *L = r->L;
    if (lua_isinteger(L, -1)) {
        lua_Integer value = lua_tointeger(L, -1);
        if (value < -2147483648LL || value > 4294967295LL) {
            return fail(r, "object %u: %s = %lld does not fit in 32 bits", object, what, (long long)value);
        }
        if (type == 'f') {
            float f = (float)value;
            memcpy(out, &f, sizeof(f));
        } else {
            *out = (uint32_t)value;
        }
        return 1;
    }
    if (lua_type(L, -1) == LUA_TNUMBER) {
        float f = (float)lua_tonumber(L, -1);
        if (type == 'i' || type == 'x') {
            return fail(r, "object %u: %s must be a whole number", object, what);
        }
        memcpy(out, &f, sizeof(f));
        return 1;
    }
    return fail(r, "object %u: %s must be a number, not %s", object, what, luaL_typename(L, -1));
}

/* Reads the array at the top of the stack into `list`. */
static int read_list(Reader *r, SkiesMapList *list, const char *field, unsigned object) {
    lua_State *L = r->L;
    lua_Integer n;
    if (!lua_istable(L, -1)) {
        return fail(r, "object %u: %s must be a list of numbers", object, field);
    }
    n = (lua_Integer)lua_rawlen(L, -1);
    list->present = 1;
    list->count = (uint32_t)n;
    list->items = n > 0 ? calloc((size_t)n, sizeof(uint32_t)) : NULL;
    for (lua_Integer i = 1; i <= n; i++) {
        char what[48];
        snprintf(what, sizeof(what), "%s[%lld]", field, (long long)i);
        lua_rawgeti(L, -1, i);
        if (!lua_isinteger(L, -1)) {
            lua_pop(L, 1);
            return fail(r, "object %u: %s must be a whole number", object, what);
        }
        if (!read_word(r, 'i', &list->items[i - 1], what, object)) {
            lua_pop(L, 1);
            return 0;
        }
        lua_pop(L, 1);
    }
    return 1;
}

static int read_vector(Reader *r, uint32_t *bits, const char *field, unsigned object) {
    lua_State *L = r->L;
    if (!lua_istable(L, -1) || lua_rawlen(L, -1) != 3) {
        return fail(r, "object %u: %s must be three numbers { x, y, z }", object, field);
    }
    for (int k = 0; k < 3; k++) {
        lua_rawgeti(L, -1, k + 1);
        if (!read_word(r, 'f', &bits[k], field, object)) {
            lua_pop(L, 1);
            return 0;
        }
        lua_pop(L, 1);
    }
    return 1;
}

typedef struct Words {
    uint32_t *items;
    uint8_t *set;
    unsigned count, capacity;
} Words;

static int words_put(Words *words, unsigned index, uint32_t value) {
    if (index >= words->capacity) {
        unsigned capacity = index + 64;
        uint32_t *items = realloc(words->items, capacity * sizeof(uint32_t));
        uint8_t *set = realloc(words->set, capacity);
        if (items == NULL || set == NULL) {
            free(items);
            free(set);
            return 0;
        }
        memset(set + words->capacity, 0, capacity - words->capacity);
        words->items = items;
        words->set = set;
        words->capacity = capacity;
    }
    words->items[index] = value;
    words->set[index] = 1;
    if (index + 1 > words->count) {
        words->count = index + 1;
    }
    return 1;
}

static int read_commands(Reader *r, Words *tail, unsigned object) {
    lua_State *L = r->L;
    lua_Integer n;
    if (!lua_istable(L, -1)) {
        return fail(r, "object %u: commands must be a list of { key = k, words... }", object);
    }
    n = (lua_Integer)lua_rawlen(L, -1);
    for (lua_Integer c = 1; c <= n; c++) {
        lua_Integer key, length;
        unsigned header = tail->count;
        lua_rawgeti(L, -1, c);
        if (!lua_istable(L, -1)) {
            lua_pop(L, 1);
            return fail(r, "object %u: command %lld must be a table { key = k, words... }", object, (long long)c);
        }
        lua_getfield(L, -1, "key");
        key = lua_isinteger(L, -1) ? lua_tointeger(L, -1) : 0;
        lua_pop(L, 1);
        length = (lua_Integer)lua_rawlen(L, -1);
        if (key < 1 || key > 0xFFFF || length < 1 || length > 0x7FFF) {
            lua_pop(L, 1);
            return fail(r, "object %u: command %lld needs a key from 1 to 65535 and 1 to 32767 words", object,
                        (long long)c);
        }
        if (!words_put(tail, header, (uint32_t)length << 16 | (uint32_t)key)) {
            lua_pop(L, 1);
            return fail(r, "out of memory");
        }
        for (lua_Integer i = 1; i <= length; i++) {
            uint32_t word;
            lua_rawgeti(L, -1, i);
            if (!read_word(r, 0, &word, "a command word", object) || !words_put(tail, tail->count, word)) {
                lua_pop(L, 2);
                return 0;
            }
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    return words_put(tail, tail->count, 0) ? 1 : fail(r, "out of memory"); /* the zero key ends the stream */
}

static int read_params(Reader *r, const SkiesMapKind *kind, SkiesMapList *list, unsigned object) {
    lua_State *L = r->L;
    Words words = {0}, tail = {0};
    int has_commands = 0, has_after = 0, ok = 1;

    if (!lua_istable(L, -1)) {
        return fail(r, "object %u: params must be a table of name = value", object);
    }
    lua_pushnil(L);
    while (ok && lua_next(L, -2) != 0) {
        const char *name;
        long index;
        char type, check[64];
        uint32_t word;
        if (lua_type(L, -2) != LUA_TSTRING) {
            ok = fail(r, "object %u: params are written name = value (p0 = ..., or a name)", object);
            break;
        }
        name = lua_tostring(L, -2);
        if (strcmp(name, "commands") == 0 || strcmp(name, "after") == 0) {
            if (kind == NULL || !kind->commands) {
                ok = fail(r, "object %u: kinds.%s does not read commands", object, kind ? kind->constant : "?");
                break;
            }
            if (strcmp(name, "commands") == 0) {
                has_commands = 1;
            } else {
                has_after = 1;
            }
            lua_pop(L, 1);
            continue;
        }
        index = param_index(kind, name);
        if (index < 0) {
            ok = fail(r, "object %u: kinds.%s has no parameter named '%s' (write p<index> for one without a name)",
                      object, kind ? kind->constant : "?", name);
            break;
        }
        if ((unsigned)index < words.capacity && words.set[index]) {
            ok = fail(r, "object %u: parameter %ld is given twice (by its name and as p%ld)", object, index, index);
            break;
        }
        type = param_name(kind, (unsigned)index, check, sizeof(check));
        if (!read_word(r, type, &word, name, object) || !words_put(&words, (unsigned)index, word)) {
            ok = 0;
            break;
        }
        lua_pop(L, 1);
    }
    if (!ok) {
        lua_pop(L, 2); /* the key and the value */
    }
    for (unsigned i = 0; ok && i < words.count; i++) {
        if (!words.set[i]) {
            char name[64];
            param_name(kind, i, name, sizeof(name));
            ok = fail(r, "object %u: parameter %u (%s) is missing: a list has every word up to its last", object, i,
                      name);
        }
    }
    if (ok && has_after && !has_commands) {
        ok = fail(r, "object %u: after needs commands", object);
    }
    if (ok && has_commands) {
        if (words.count != 8) {
            ok = fail(r, "object %u: with commands, the parameters are exactly p0 to p7", object);
        } else {
            lua_getfield(L, -1, "commands");
            ok = read_commands(r, &tail, object);
            lua_pop(L, 1);
            if (ok && has_after) {
                lua_getfield(L, -1, "after");
                if (!lua_istable(L, -1)) {
                    ok = fail(r, "object %u: after must be a list of numbers", object);
                }
                for (lua_Integer i = 1; ok && i <= (lua_Integer)lua_rawlen(L, -1); i++) {
                    uint32_t word;
                    lua_rawgeti(L, -1, i);
                    ok = read_word(r, 0, &word, "after", object) && words_put(&tail, tail.count, word);
                    lua_pop(L, 1);
                }
                lua_pop(L, 1);
            }
        }
    }
    if (ok) {
        list->present = 1;
        list->count = words.count + tail.count;
        list->items = list->count > 0 ? malloc(list->count * sizeof(uint32_t)) : NULL;
        if (list->count > 0 && list->items == NULL) {
            ok = fail(r, "out of memory");
        } else {
            if (words.count > 0) {
                memcpy(list->items, words.items, words.count * sizeof(uint32_t));
            }
            if (tail.count > 0) {
                memcpy(list->items + words.count, tail.items, tail.count * sizeof(uint32_t));
            }
        }
    }
    free(words.items);
    free(words.set);
    free(tail.items);
    free(tail.set);
    return ok;
}

static int read_textures(Reader *r, SkiesMapObject *object, unsigned index) {
    lua_State *L = r->L;
    lua_Integer n;
    if (!lua_istable(L, -1)) {
        return fail(r, "object %u: textures must be a list of names", index);
    }
    n = (lua_Integer)lua_rawlen(L, -1);
    object->has_textures = 1;
    object->texture_count = (uint32_t)n;
    object->textures = n > 0 ? calloc((size_t)n, SKIES_MAP_NAME_SIZE) : NULL;
    for (lua_Integer i = 1; i <= n; i++) {
        size_t length;
        const char *name;
        lua_rawgeti(L, -1, i);
        name = lua_type(L, -1) == LUA_TSTRING ? lua_tolstring(L, -1, &length) : NULL;
        if (name == NULL || length >= SKIES_MAP_NAME_SIZE || strlen(name) != length) {
            lua_pop(L, 1);
            return fail(r, "object %u: texture %lld must be a name of at most 31 characters", index, (long long)i);
        }
        for (size_t c = 0; c < length; c++) {
            if (name[c] < 0x20 || name[c] >= 0x7F) {
                lua_pop(L, 1);
                return fail(r, "object %u: texture %lld's name must be plain text", index, (long long)i);
            }
        }
        memcpy(object->textures[i - 1], name, length);
        lua_pop(L, 1);
    }
    return 1;
}

static const char *const object_fields[] = {"kind",  "id",      "key",    "at",     "turn",    "scale", "params",
                                            "links", "reveals", "models", "ground", "motions", "textures", NULL};

static int read_object(Reader *r, SkiesMapObject *object, unsigned index) {
    lua_State *L = r->L;
    const SkiesMapKind *kind;
    static const char *const lists[SKIES_MAP_LISTS] = {"links", "reveals", NULL, "models", "ground", "motions"};

    if (!lua_istable(L, -1)) {
        return fail(r, "object %u must be a table", index);
    }
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        int known = 0;
        lua_pop(L, 1);
        if (lua_type(L, -1) == LUA_TSTRING) {
            for (int f = 0; object_fields[f] != NULL; f++) {
                known |= strcmp(lua_tostring(L, -1), object_fields[f]) == 0;
            }
        }
        if (!known) {
            char key[64];
            snprintf(key, sizeof(key), "%s", lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "a number");
            lua_pop(L, 1);
            return fail(r, "object %u has a field '%s' that is not one of kind, id, key, at, turn, scale, params, "
                           "links, reveals, models, ground, motions, textures", index, key);
        }
    }
    lua_getfield(L, -1, "kind");
    kind = lua_isinteger(L, -1) ? kind_by_value((long long)lua_tointeger(L, -1)) : NULL;
    lua_pop(L, 1);
    if (kind == NULL) {
        return fail(r, "object %u: kind must be one of the kinds constants (kinds.treasure, ...)", index);
    }
    snprintf(object->name, sizeof(object->name), "%s", kind->name);
    lua_getfield(L, -1, "id");
    if (!read_word(r, 'i', &object->id, "id", index)) {
        lua_pop(L, 1);
        return 0;
    }
    lua_pop(L, 1);
    lua_getfield(L, -1, "key");
    if (!read_word(r, 'i', &object->key, "key", index)) {
        lua_pop(L, 1);
        return 0;
    }
    lua_pop(L, 1);
    {
        static const char *const vectors[3] = {"at", "turn", "scale"};
        for (int v = 0; v < 3; v++) {
            lua_getfield(L, -1, vectors[v]);
            if (!read_vector(r, object->place + 3 * v, vectors[v], index)) {
                lua_pop(L, 1);
                return 0;
            }
            lua_pop(L, 1);
        }
    }
    lua_getfield(L, -1, "params");
    if (!lua_isnil(L, -1) && !read_params(r, kind, &object->lists[SKIES_MAP_PARAMS], index)) {
        lua_pop(L, 1);
        return 0;
    }
    lua_pop(L, 1);
    for (int k = 0; k < SKIES_MAP_LISTS; k++) {
        if (lists[k] == NULL) {
            continue;
        }
        lua_getfield(L, -1, lists[k]);
        if (!lua_isnil(L, -1) && !read_list(r, &object->lists[k], lists[k], index)) {
            lua_pop(L, 1);
            return 0;
        }
        lua_pop(L, 1);
    }
    lua_getfield(L, -1, "textures");
    if (!lua_isnil(L, -1) && !read_textures(r, object, index)) {
        lua_pop(L, 1);
        return 0;
    }
    lua_pop(L, 1);
    return 1;
}

int skies_map_objects_from_lua(lua_State *L, const char *text, size_t length, const char *name, SkiesMapObjects *out,
                               uint64_t *source, char *error, size_t error_size) {
    Reader r = {L, name, error, error_size};
    int top = lua_gettop(L);
    lua_Integer n;

    memset(out, 0, sizeof(*out));
    *source = 0;
    if (!skies_script_compile(L, text, length, name)) {
        return fail(&r, "does not compile (the log has the error)");
    }
    if (!skies_script_call(L, 0, 1)) {
        fail(&r, "%s", lua_tostring(L, -1));
        lua_settop(L, top);
        return 0;
    }
    if (!lua_istable(L, -1)) {
        lua_settop(L, top);
        return fail(&r, "a map file returns a table { source = ..., objects = { ... } }");
    }
    lua_getfield(L, -1, "source");
    if (!lua_isinteger(L, -1)) {
        lua_settop(L, top);
        return fail(&r, "source must be the fingerprint --extract-maps wrote");
    }
    *source = (uint64_t)lua_tointeger(L, -1);
    lua_pop(L, 1);
    lua_getfield(L, -1, "objects");
    if (!lua_istable(L, -1)) {
        lua_settop(L, top);
        return fail(&r, "objects must be a list of objects");
    }
    n = (lua_Integer)lua_rawlen(L, -1);
    if (n > 0x10000) {
        lua_settop(L, top);
        return fail(&r, "more than 65536 objects");
    }
    out->count = (uint32_t)n;
    out->objects = n > 0 ? calloc((size_t)n, sizeof(SkiesMapObject)) : NULL;
    for (lua_Integer i = 1; i <= n; i++) {
        lua_rawgeti(L, -1, i);
        if (!read_object(&r, &out->objects[i - 1], (unsigned)(i - 1))) {
            lua_settop(L, top);
            skies_map_objects_free(out);
            return 0;
        }
        lua_pop(L, 1);
    }
    lua_settop(L, top);
    return 1;
}
