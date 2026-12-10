/*
 * A folder of map files (map_files.h).
 */

#include "map_files.h"
#include "map_lua.h"
#include "scripting.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_whole(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    char *text;
    long size;

    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    text = malloc((size_t)size + 1);
    if (text == NULL || fread(text, 1, (size_t)size, file) != (size_t)size) {
        free(text);
        fclose(file);
        return NULL;
    }
    fclose(file);
    text[size] = 0;
    *length = (size_t)size;
    return text;
}

typedef struct Loading {
    lua_State *L;
    SkiesMapFolder *folder;
    int capacity;
} Loading;

static void load_one(void *context, const char *path, const char *relative) {
    Loading *loading = context;
    SkiesMapFolder *folder = loading->folder;
    SkiesMapFile file = {0};
    char error[512];
    size_t length;
    char *text = read_whole(path, &length);

    if (text == NULL) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: cannot read it", relative);
        folder->errors++;
        return;
    }
    if (!skies_map_objects_from_lua(loading->L, text, length, relative, &file.objects, &file.source, error,
                                    sizeof(error))) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", error);
        folder->errors++;
        free(text);
        return;
    }
    free(text);
    file.relative = malloc(strlen(relative) + 1);
    memcpy(file.relative, relative, strlen(relative) + 1);
    if (folder->count == loading->capacity) {
        loading->capacity = loading->capacity ? loading->capacity * 2 : 256;
        folder->files = realloc(folder->files, (size_t)loading->capacity * sizeof(SkiesMapFile));
    }
    folder->files[folder->count++] = file;
}

int skies_map_folder_load(lua_State *L, const char *root, SkiesMapFolder *out) {
    Loading loading = {L, out, 0};
    memset(out, 0, sizeof(*out));
    skies_script_list_files(root, ".lua", load_one, &loading);
    return out->count;
}

SkiesMapFile *skies_map_folder_pick(SkiesMapFolder *folder, uint64_t source, const SkiesMapObjects *disc, int *edited,
                                    int *others) {
    SkiesMapFile *first = NULL, *changed = NULL;
    *edited = 0;
    *others = 0;
    for (int i = 0; i < folder->count; i++) {
        SkiesMapFile *file = &folder->files[i];
        if (file->source != source) {
            continue;
        }
        if (first == NULL) {
            first = file;
        }
        if (!skies_map_objects_equal(&file->objects, disc)) {
            if (changed == NULL) {
                changed = file;
            } else {
                ++*others;
            }
        }
    }
    *edited = changed != NULL;
    return changed != NULL ? changed : first;
}

void skies_map_folder_free(SkiesMapFolder *folder) {
    for (int i = 0; i < folder->count; i++) {
        free(folder->files[i].relative);
        skies_map_objects_free(&folder->files[i].objects);
    }
    free(folder->files);
    memset(folder, 0, sizeof(*folder));
}
