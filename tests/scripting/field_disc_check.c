/*
 * field_disc_check: the round trip of the player's own field scripts through Lua, without
 * the game (decision 0024, docs/modding/field-scripts.md). For each script: decode,
 * decompile to Lua and a text table, check both are Lua, compile the Lua back and compare
 * the normal forms. The opcode table comes from `fieldscript.py table` (the player's
 * main.dol and config/field_script_api.json). Nothing it reads or writes may be committed.
 *
 *     python3 tools/scripting/fieldscript.py table --disc <extracted disc>
 *     build/units-only/field_disc_check build/fieldscripts/table.txt <disc>/field/<script>.sct ...
 *         [-o <dir>]   also write <dir>/events/<script>.lua, <dir>/text/<script>.lua, <dir>/names/files.lua
 *         [-v]         print the first difference of each script that fails
 *
 * Exits 1 when a script does not convert or does not come back the same.
 */

#include "field_script.h"

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *length) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = malloc((size_t)n + 1);
    if (data == NULL || fread(data, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(data);
        return NULL;
    }
    fclose(f);
    data[n] = 0;
    *length = (size_t)n;
    return data;
}

/* AKLZ (aklz_decode_slice, src/engine/resource/aklz.c; fieldscript.py aklz). */
static uint8_t *aklz(const uint8_t *data, size_t length, size_t *out_length) {
    if (length < 16 || memcmp(data, "AKLZ", 4) != 0) {
        uint8_t *copy = malloc(length);
        memcpy(copy, data, length);
        *out_length = length;
        return copy;
    }
    size_t size = (size_t)data[12] << 24 | (size_t)data[13] << 16 | (size_t)data[14] << 8 | data[15];
    uint8_t *out = calloc(size + 1, 1);
    uint8_t window[4096] = {0};
    unsigned pos = 0xFEE;
    size_t n = 0, i = 16;
    while (n < size && i < length) {
        uint8_t flags = data[i++];
        for (int bit = 0; bit < 8 && n < size && i < length; bit++) {
            if (flags >> bit & 1) {
                out[n++] = window[pos] = data[i++];
                pos = (pos + 1) & 0xFFF;
            } else {
                if (i + 1 >= length) {
                    break;
                }
                unsigned low = data[i], high = data[i + 1];
                i += 2;
                unsigned offset = low | (high & 0xF0) << 4;
                for (unsigned k = 0; k < (high & 0xF) + 3 && n < size; k++) {
                    out[n++] = window[pos] = window[(offset + k) & 0xFFF];
                    pos = (pos + 1) & 0xFFF;
                }
            }
        }
    }
    *out_length = n;
    return out;
}

static char *copy(const char *text) {
    size_t n = strlen(text) + 1;
    char *c = malloc(n);
    memcpy(c, text, n);
    return c;
}

static int load_table(const char *path, FsTable *table) {
    size_t length;
    char *text = (char *)read_file(path, &length);
    if (text == NULL) {
        return 0;
    }
    memset(table, 0, sizeof(*table));
    for (char *line = strtok(text, "\n"); line != NULL; line = strtok(NULL, "\n")) {
        char *fields[5] = {0};
        int count = 0;
        for (char *p = line; count < 5;) {
            fields[count++] = p;
            char *tab = strchr(p, '\t');
            if (tab == NULL) {
                break;
            }
            *tab = 0;
            p = tab + 1;
        }
        unsigned opcode = (unsigned)strtoul(fields[0], NULL, 16);
        if (opcode >= FS_OPCODES || count < 5 || strcmp(fields[1], "-") == 0) {
            continue;
        }
        static const char *const specials[] = {"", "IF", "SWITCH", "GOTO", "CALL", "RETURN", "FRAME", "LATER",
                                               "SET_VAR", "SET_BYTE", "SET_TABLE"};
        table->op[opcode].name = copy(fields[1]);
        table->op[opcode].layout = copy(strcmp(fields[2], "-") == 0 ? "" : fields[2]);
        table->op[opcode].types = copy(strcmp(fields[3], "-") == 0 ? "" : fields[3]);
        for (int s = 1; s < 11; s++) {
            if (strcmp(fields[4], specials[s]) == 0) {
                table->op[opcode].special = s;
            }
        }
    }
    free(text);
    return 1;
}

static void write_out(const char *dir, const char *kind, const char *script, const FsBuffer *b) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s/%s.lua", dir, kind, script);
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "cannot write %s (does %s/%s exist?)\n", path, dir, kind);
        return;
    }
    fwrite(b->data, 1, b->length, f);
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: field_disc_check <table.txt> <script.sct>... [-o dir] [-v]\n");
        return 2;
    }
    FsTable table;
    if (!load_table(argv[1], &table)) {
        fprintf(stderr, "%s: cannot read the opcode table\n", argv[1]);
        return 2;
    }
    const char *out_dir = NULL;
    int verbose = 0;
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        }
    }
    lua_State *L = luaL_newstate();
    FsStrings strings = {0};
    int scripts = 0, converted = 0, same = 0, identical = 0;
    unsigned long raw = 0, unstructured = 0, instructions = 0;
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            i++;
            continue;
        }
        if (strcmp(argv[i], "-v") == 0) {
            continue;
        }
        const char *path = argv[i];
        const char *base = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
        char name[64];
        snprintf(name, sizeof(name), "%s", base);
        char *dot = strchr(name, '.');
        if (dot != NULL) {
            *dot = 0;
        }
        for (char *p = name; *p; p++) {
            if (*p >= 'A' && *p <= 'Z') {
                *p = (char)(*p - 'A' + 'a');
            }
        }
        scripts++;
        size_t packed_length, length;
        uint8_t *packed = read_file(path, &packed_length);
        if (packed == NULL) {
            printf("%-10s cannot read\n", name);
            continue;
        }
        uint8_t *data = aklz(packed, packed_length, &length);
        free(packed);
        FsScript first;
        char error[700];
        if (!fs_decode(&first, &table, data, (uint32_t)length)) {
            printf("%-10s FAIL decode: %s\n", name, first.problem);
            fs_free(&first);
            free(data);
            continue;
        }
        FsDecompiled lua;
        if (!fs_decompile(&first, name, &strings, &lua, error, sizeof(error))) {
            printf("%-10s FAIL decompile: %s\n", name, error);
            fs_decompiled_free(&lua);
            fs_free(&first);
            free(data);
            continue;
        }
        converted++;
        FsBuffer text = {0};
        fs_messages_write(&lua.messages, name, &text);
        int lua_ok = luaL_loadbuffer(L, lua.lua.data, lua.lua.length, "=field") == LUA_OK;
        if (!lua_ok) {
            printf("%-10s FAIL not Lua: %s\n", name, lua_tostring(L, -1));
        }
        lua_settop(L, 0);
        int text_ok = luaL_loadbuffer(L, text.data, text.length, "=text") == LUA_OK;
        if (!text_ok) {
            printf("%-10s FAIL text table not Lua: %s\n", name, lua_tostring(L, -1));
        }
        lua_settop(L, 0);
        if (out_dir != NULL) {
            write_out(out_dir, "events", name, &lua.lua);
            write_out(out_dir, "text", name, &text);
        }
        FsBuffer again = {0};
        if (!fs_compile(&table, &strings, &lua.messages, lua.lua.data, lua.lua.length, name, &again, error,
                        sizeof(error))) {
            printf("%-10s FAIL compile: %s\n", name, error);
        } else {
            FsScript second;
            fs_decode(&second, &table, (const uint8_t *)again.data, (uint32_t)again.length);
            if (fs_compare(&first, &second, error, sizeof(error))) {
                if (lua_ok && text_ok) {
                    same++;
                }
                int bytes = again.length == length && memcmp(again.data, data, length) == 0;
                identical += bytes;
                size_t code = 0;
                for (size_t k = 0; k < first.ins_count; k++) {
                    code += !first.ins[k].message && !first.ins[k].inner;
                }
                instructions += code;
                raw += lua.raw;
                unstructured += lua.unstructured;
                printf("%-10s ok   %6zu instructions, %4u rpn, %4u if-goto, %zu -> %zu bytes%s\n", name, code,
                       lua.raw, lua.unstructured, length, again.length, bytes ? ", identical" : "");
            } else {
                printf("%-10s FAIL normal forms differ: %s\n", name, verbose ? error : "(-v shows where)");
            }
            fs_free(&second);
        }
        fs_buffer_free(&again);
        fs_buffer_free(&text);
        fs_decompiled_free(&lua);
        fs_free(&first);
        free(data);
    }
    if (out_dir != NULL) {
        FsBuffer names = {0};
        fs_buffer_printf(&names, "return {\n");
        for (size_t k = 0; k < strings.count; k++) {
            fs_buffer_printf(&names, "  %s = \"%s\",\n", strings.ident[k], strings.value[k]);
        }
        fs_buffer_printf(&names, "}\n");
        write_out(out_dir, "names", "files", &names);
        fs_buffer_free(&names);
    }
    printf("%d scripts: %d converted, %d come back the same (%d byte for byte); %lu instructions, %lu rpn "
           "expressions, %lu ifs left as if-goto; %zu file names\n",
           scripts, converted, same, identical, instructions, raw, unstructured, strings.count);
    fs_strings_free(&strings);
    lua_close(L);
    return same == scripts ? 0 : 1;
}
