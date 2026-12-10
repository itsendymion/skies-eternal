/*
 * The field scripts' text tables and string constants, read through the scripting sandbox
 * (field_files.h).
 */

#include "field_files.h"

#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_strings(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* Runs `source` and leaves the table it returns on the stack; 0 with `error` otherwise. */
static int run_table(lua_State *L, const char *source, size_t length, const char *name, char *error, size_t size) {
    if (!skies_script_compile(L, source, length, name)) {
        snprintf(error, size, "%s: does not compile (see the log)", name);
        return 0;
    }
    if (!skies_script_call(L, 0, 1)) {
        snprintf(error, size, "%s: %s", name, lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    if (!lua_istable(L, -1)) {
        snprintf(error, size, "%s: does not return a table", name);
        lua_pop(L, 1);
        return 0;
    }
    return 1;
}

/* The table's string keys, sorted (the caller frees them). */
static char **sorted_keys(lua_State *L, int table, size_t *count, const char *name, char *error, size_t size) {
    size_t n = 0, capacity = 64;
    char **keys = malloc(capacity * sizeof(char *));
    lua_pushnil(L);
    while (lua_next(L, table) != 0) {
        lua_pop(L, 1);
        if (lua_type(L, -1) != LUA_TSTRING) {
            snprintf(error, size, "%s: a key that is not a name", name);
            lua_pop(L, 1);
            for (size_t i = 0; i < n; i++) {
                free(keys[i]);
            }
            free(keys);
            return NULL;
        }
        if (n == capacity) {
            capacity *= 2;
            keys = realloc(keys, capacity * sizeof(char *));
        }
        size_t length;
        const char *key = lua_tolstring(L, -1, &length);
        keys[n] = malloc(length + 1);
        memcpy(keys[n], key, length + 1);
        n++;
    }
    qsort(keys, n, sizeof(char *), compare_strings);
    *count = n;
    return keys;
}

int skies_field_texts_load(lua_State *L, const char *source, size_t length, const char *name, FsMessages *out,
                           char *error, size_t size) {
    if (!run_table(L, source, length, name, error, size)) {
        return 0;
    }
    int table = lua_gettop(L);
    size_t count;
    char **keys = sorted_keys(L, table, &count, name, error, size);
    if (keys == NULL) {
        lua_pop(L, 1);
        return 0;
    }
    int ok = 1;
    for (size_t i = 0; i < count && ok; i++) {
        lua_getfield(L, table, keys[i]);
        if (!lua_istable(L, -1)) {
            snprintf(error, size, "%s: %s is not a table", name, keys[i]);
            ok = 0;
            lua_pop(L, 1);
            break;
        }
        int item = lua_gettop(L);
        size_t text_length = 0;
        lua_rawgeti(L, item, 1);
        const char *text = lua_tolstring(L, -1, &text_length);
        if (lua_type(L, -1) != LUA_TSTRING) {
            snprintf(error, size, "%s: %s has no text", name, keys[i]);
            ok = 0;
        }
        lua_getfield(L, item, "speaker");
        lua_getfield(L, item, "name");
        lua_getfield(L, item, "inline");
        lua_getfield(L, item, "frame");
        int inline_text = lua_toboolean(L, -2);
        const char *entry = lua_type(L, -3) == LUA_TSTRING ? lua_tostring(L, -3) : keys[i];
        uint32_t frame[256];
        size_t words = 2;
        frame[0] = fs_default_frame[0];
        frame[1] = fs_default_frame[1];
        if (lua_istable(L, -1)) {
            words = (size_t)lua_rawlen(L, -1);
            for (size_t w = 0; w < words && w < 256; w++) {
                lua_rawgeti(L, -1, (lua_Integer)w + 1);
                frame[w] = (uint32_t)lua_tointeger(L, -1);
                lua_pop(L, 1);
            }
        }
        if (ok) {
            FsBuffer bytes = {0};
            if (lua_type(L, -4) == LUA_TSTRING) {
                fs_speaker_join(lua_tostring(L, -4), (const uint8_t *)text, text_length, &bytes);
            } else {
                fs_buffer_add(&bytes, text, text_length);
            }
            FsMessage *m = fs_messages_add(out, keys[i], inline_text ? NULL : entry, (const uint8_t *)bytes.data,
                                           bytes.length, inline_text ? NULL : frame, inline_text ? 0 : words);
            m->inline_text = inline_text;
            fs_buffer_free(&bytes);
        }
        lua_settop(L, table);
    }
    for (size_t i = 0; i < count; i++) {
        free(keys[i]);
    }
    free(keys);
    lua_settop(L, table - 1);
    return ok;
}

int skies_field_strings_load(lua_State *L, const char *source, size_t length, const char *name, FsStrings *out,
                             char *error, size_t size) {
    if (!run_table(L, source, length, name, error, size)) {
        return 0;
    }
    int table = lua_gettop(L);
    size_t count;
    char **keys = sorted_keys(L, table, &count, name, error, size);
    if (keys == NULL) {
        lua_pop(L, 1);
        return 0;
    }
    int ok = 1;
    for (size_t i = 0; i < count; i++) {
        lua_getfield(L, table, keys[i]);
        if (ok && lua_type(L, -1) != LUA_TSTRING) {
            snprintf(error, size, "%s: %s is not a string", name, keys[i]);
            ok = 0;
        }
        if (ok) {
            fs_strings_add(out, keys[i], lua_tostring(L, -1));
        }
        lua_pop(L, 1);
        free(keys[i]);
    }
    free(keys);
    lua_settop(L, table - 1);
    return ok;
}

void skies_field_strings_write(const FsStrings *strings, FsBuffer *out) {
    char **order = malloc((strings->count + 1) * sizeof(char *));
    for (size_t i = 0; i < strings->count; i++) {
        order[i] = strings->ident[i];
    }
    qsort(order, strings->count, sizeof(char *), compare_strings);
    fs_buffer_printf(out, "-- names/files.lua: the file and resource names the field scripts pass to their\n");
    fs_buffer_printf(out, "-- commands, as files.<name>. Retail data: never commit this file.\n");
    fs_buffer_printf(out, "return {\n");
    for (size_t i = 0; i < strings->count; i++) {
        fs_buffer_printf(out, "  %s = \"%s\",\n", order[i], fs_strings_value(strings, order[i]));
    }
    fs_buffer_printf(out, "}\n");
    free(order);
}
