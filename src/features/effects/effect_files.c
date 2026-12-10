/*
 * One battle effect file from the disc to Lua and back, checked (effect_files.h).
 */

#include "effect_files.h"
#include "effect_lua.h"
#include "scripting.h"

#include "lua.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

lua_State *skies_effect_open(void) {
    lua_State *L = skies_script_open(NULL);
    if (L != NULL) {
        skies_effect_lua_install(L);
    }
    return L;
}

static int ends_with(const char *name, const char *suffix) {
    size_t n = strlen(name), s = strlen(suffix);
    if (n < s) {
        return 0;
    }
    for (size_t i = 0; i < s; i++) {
        if (tolower((unsigned char)name[n - s + i]) != tolower((unsigned char)suffix[i])) {
            return 0;
        }
    }
    return 1;
}

int skies_effect_script_path(const char *disc_path, char *out, size_t size) {
    const char *start = disc_path[0] == '/' ? disc_path + 1 : disc_path;
    const char *slash = strrchr(start, '/');
    const char *folder_start;
    size_t n = 0;
    if (!ends_with(start, ".std") && !ends_with(start, ".sst")) {
        return 0;
    }
    if (slash == NULL) {
        return 0;
    }
    /* The innermost folder ("bchara") and the name ("ma0010.std" -> "ma0010_std"). */
    folder_start = slash;
    while (folder_start > start && folder_start[-1] != '/') {
        folder_start--;
    }
    for (const char *p = folder_start; p < slash && n + 1 < size; p++) {
        out[n++] = (char)tolower((unsigned char)*p);
    }
    if (n + 1 >= size) {
        return 0;
    }
    out[n++] = '/';
    for (const char *p = slash + 1; *p && n + 1 < size; p++) {
        char c = (char)tolower((unsigned char)*p);
        out[n++] = c == '.' ? '_' : c;
    }
    out[n] = 0;
    for (size_t i = 0; i < n; i++) {
        char c = out[i];
        if (!(islower((unsigned char)c) || isdigit((unsigned char)c) || c == '_' || c == '/')) {
            return 0;
        }
    }
    return !isdigit((unsigned char)out[0]) && !isdigit((unsigned char)slash[1]);
}

/* The unpacked disc file read into `file`; `*bytes` holds the unpacked bytes (freed by the caller). */
static int read_disc(const char *disc_path, const uint8_t *data, size_t length, uint8_t **bytes, size_t *size,
                     SkiesEffectFile *file, char *error, size_t error_size) {
    int format;
    char reason[300];
    *bytes = skies_effect_unpack(data, length, size);
    if (*bytes == NULL) {
        snprintf(error, error_size, "%s does not unpack", disc_path);
        return 0;
    }
    format = skies_effect_classify(*bytes, *size, disc_path);
    if (format == 0) {
        error[0] = 0;
        return 0;
    }
    if (!skies_effect_parse(format, *bytes, *size, file, reason, sizeof(reason))) {
        snprintf(error, error_size, "%s does not read: %s", disc_path, reason);
        return 0;
    }
    return 1;
}

static void count(const SkiesEffectFile *file, SkiesEffectCounts *counts) {
    memset(counts, 0, sizeof(*counts));
    counts->format = file->format;
    if (file->format == SKIES_EFFECT_STAGE) {
        counts->scenes = file->entries;
        for (int e = 0; e < file->entries; e++) {
            counts->commands += file->entry[e].count;
        }
        return;
    }
    counts->commands = file->count;
    if (file->format == SKIES_EFFECT_COMMANDS) {
        int kind = 0, sub = 0;
        for (int i = 0; i < file->count; i++) {
            int k, s;
            skies_effect_scene_key(file->items[i].bytes, &k, &s);
            if (i == 0 || k != kind || s != sub) {
                counts->scenes++;
            }
            kind = k;
            sub = s;
        }
    }
}

char *skies_effect_convert(lua_State *L, const char *disc_path, const uint8_t *data, size_t length,
                           SkiesEffectCounts *counts, char *error, size_t error_size) {
    SkiesEffectFile disc, back;
    uint8_t *bytes = NULL, *built = NULL, *rebuilt = NULL;
    size_t size = 0, built_size = 0, rebuilt_size = 0;
    uint64_t fingerprint;
    char relative[256], name[300], reason[400];
    char *text = NULL;

    error[0] = 0;
    if (!skies_effect_script_path(disc_path, relative, sizeof(relative))) {
        return NULL;
    }
    if (!read_disc(disc_path, data, length, &bytes, &size, &disc, error, error_size)) {
        free(bytes);
        return NULL;
    }
    count(&disc, counts);
    built = skies_effect_build(&disc, &built_size, reason, sizeof(reason));
    if (built == NULL) {
        snprintf(error, error_size, "%s does not build back: %s", disc_path, reason);
        goto done;
    }
    if (!skies_effect_same_reads(disc.format, bytes, size, built, built_size, reason, sizeof(reason))) {
        snprintf(error, error_size, "%s builds back differently: %s", disc_path, reason);
        goto done;
    }
    text = skies_effect_to_lua(&disc, relative, disc_path, reason, sizeof(reason));
    if (text == NULL) {
        snprintf(error, error_size, "%s does not convert: %s", disc_path, reason);
        goto done;
    }
    snprintf(name, sizeof(name), "effects/%s.lua", relative);
    skies_script_add_file_constant(L, relative);
    if (!skies_effect_from_lua(L, text, strlen(text), name, &back, &fingerprint, reason, sizeof(reason))) {
        snprintf(error, error_size, "%s: its Lua does not compile: %s", disc_path, reason);
        free(text);
        text = NULL;
        goto done;
    }
    rebuilt = skies_effect_build(&back, &rebuilt_size, reason, sizeof(reason));
    if (rebuilt == NULL || rebuilt_size != built_size || memcmp(rebuilt, built, built_size) != 0 ||
        fingerprint != skies_effect_fingerprint(&disc)) {
        size_t k = 0;
        while (rebuilt != NULL && k < built_size && k < rebuilt_size && rebuilt[k] == built[k]) {
            k++;
        }
        snprintf(error, error_size, "%s: its Lua builds to other bytes (from +0x%zX; 0x%zX bytes, not 0x%zX)", disc_path,
                 k, rebuilt_size, built_size);
        free(text);
        text = NULL;
    }
    skies_effect_free(&back);
done:
    skies_effect_free(&disc);
    free(bytes);
    free(built);
    free(rebuilt);
    return text;
}

int skies_effect_compare(lua_State *L, const char *name, const char *text, size_t text_length, const char *disc_path,
                         const uint8_t *data, size_t length, int *from_this_disc, char *detail, size_t detail_size) {
    SkiesEffectFile disc, mine;
    uint8_t *bytes = NULL, *built = NULL;
    size_t size = 0, built_size = 0;
    uint64_t fingerprint;
    int verdict;

    *from_this_disc = 0;
    if (!read_disc(disc_path, data, length, &bytes, &size, &disc, detail, detail_size)) {
        free(bytes);
        return SKIES_EFFECT_BROKEN;
    }
    if (!skies_effect_from_lua(L, text, text_length, name, &mine, &fingerprint, detail, detail_size)) {
        skies_effect_free(&disc);
        free(bytes);
        return SKIES_EFFECT_BROKEN;
    }
    *from_this_disc = fingerprint == skies_effect_fingerprint(&disc);
    built = skies_effect_build(&mine, &built_size, detail, detail_size);
    if (built == NULL) {
        verdict = SKIES_EFFECT_BROKEN;
    } else if (mine.format != disc.format) {
        snprintf(detail, detail_size, "%s is another kind of file than %s", name, disc_path);
        verdict = SKIES_EFFECT_EDITED;
    } else if (skies_effect_same_reads(disc.format, bytes, size, built, built_size, detail, detail_size)) {
        detail[0] = 0;
        verdict = SKIES_EFFECT_SAME;
    } else {
        verdict = SKIES_EFFECT_EDITED;
    }
    skies_effect_free(&mine);
    skies_effect_free(&disc);
    free(bytes);
    free(built);
    return verdict;
}
