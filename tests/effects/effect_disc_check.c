/*
 * effect_disc_check: the round trip of the player's own battle effect files through Lua,
 * without the game (decision 0028, docs/design/effect-scripts.md). For every .std and .sst
 * under an extracted disc's bchara/, field/ and battle/ folders: read, build back and
 * compare with what the game reads, write the Lua, run it and build again, and compare
 * (effect_files.h). Nothing it reads or writes may be committed.
 *
 *     build/units-only/effect_disc_check <extracted disc files folder> [-o <dir>] [-v]
 *         -o <dir>   also write <dir>/effects/<folder>/<name>.lua
 *         -v         name every file
 *
 * Prints the counts, and the first failures. Exits 1 when a file fails.
 */

#include "effect_files.h"
#include "effect_script.h"
#include "scripting.h"

#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *length) {
    FILE *f = fopen(path, "rb");
    long n;
    uint8_t *data;
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc((size_t)n + 1);
    if (data == NULL || fread(data, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(data);
        return NULL;
    }
    fclose(f);
    *length = (size_t)n;
    return data;
}

typedef struct Check {
    lua_State *L;
    const char *root, *out;
    int verbose;
    int files, failed, by_format[4], commands, scenes;
    uint64_t seen[2048];
    int distinct;
} Check;

static void check_one(void *context, const char *path, const char *relative) {
    Check *c = context;
    char disc_path[512], error[600], script[300];
    size_t length;
    uint8_t *data;
    SkiesEffectCounts counts;
    char *text;
    uint64_t hash = 0xCBF29CE484222325ull;
    int known = 0;

    snprintf(disc_path, sizeof(disc_path), "/%s", relative);
    if (!skies_effect_script_path(disc_path, script, sizeof(script)) ||
        (strncmp(relative, "bchara/", 7) != 0 && strncmp(relative, "field/", 6) != 0 &&
         strncmp(relative, "battle/", 7) != 0)) {
        return;
    }
    data = read_file(path, &length);
    if (data == NULL) {
        printf("cannot read %s\n", path);
        c->failed++;
        return;
    }
    text = skies_effect_convert(c->L, disc_path, data, length, &counts, error, sizeof(error));
    if (text == NULL && error[0] == 0) {
        free(data); /* not an effect file (a model archive's name, say) */
        return;
    }
    c->files++;
    if (text == NULL) {
        c->failed++;
        if (c->failed <= 20) {
            printf("FAIL %s\n", error);
        }
        free(data);
        return;
    }
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ data[i]) * 0x100000001B3ull;
    }
    for (int i = 0; i < c->distinct; i++) {
        known |= c->seen[i] == hash;
    }
    if (!known && c->distinct < 2048) {
        c->seen[c->distinct++] = hash;
    }
    c->by_format[counts.format]++;
    c->commands += counts.commands;
    c->scenes += counts.scenes;
    if (c->verbose) {
        printf("ok %s -> effects/%s.lua (%d, %d)\n", relative, script, counts.scenes, counts.commands);
    }
    if (c->out != NULL) {
        char target[1200], folder[1200];
        FILE *f;
        snprintf(target, sizeof(target), "%s/effects/%s.lua", c->out, script);
        snprintf(folder, sizeof(folder), "%s", target);
        *strrchr(folder, '/') = 0;
        skies_script_make_folders(folder);
        f = fopen(target, "wb");
        if (f == NULL) {
            printf("cannot write %s\n", target);
            c->failed++;
        } else {
            fputs(text, f);
            fclose(f);
        }
    }
    free(text);
    free(data);
}

int main(int argc, char **argv) {
    Check c;
    memset(&c, 0, sizeof(c));
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            c.out = argv[++i];
        } else if (strcmp(argv[i], "-v") == 0) {
            c.verbose = 1;
        } else {
            c.root = argv[i];
        }
    }
    if (c.root == NULL) {
        fprintf(stderr, "usage: effect_disc_check <extracted disc files folder> [-o <dir>] [-v]\n");
        return 2;
    }
    c.L = skies_effect_open();
    if (c.L == NULL) {
        fprintf(stderr, "Lua does not start\n");
        return 2;
    }
    skies_script_list_files(c.root, ".std", check_one, &c);
    skies_script_list_files(c.root, ".STD", check_one, &c);
    skies_script_list_files(c.root, ".sst", check_one, &c);
    skies_script_list_files(c.root, ".SST", check_one, &c);
    skies_script_close(c.L);
    printf("effect_disc_check: %d files (%d distinct): %d command tables (%d scenes, %d commands in all files), "
           "%d action record tables, %d stage archives; %d failed\n",
           c.files, c.distinct, c.by_format[SKIES_EFFECT_COMMANDS], c.scenes, c.commands, c.by_format[SKIES_EFFECT_ACTIONS],
           c.by_format[SKIES_EFFECT_STAGE], c.failed);
    return c.failed ? 1 : 0;
}
