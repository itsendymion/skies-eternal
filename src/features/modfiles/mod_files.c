/*
 * Disc files from mods (docs/modding/files.md, decision 0029).
 *
 * A mod can put whole files in place of the disc's: a model file written by
 * tools/models/models.py import, a texture archive, any file the game opens by path.
 * The files come from each mod's files/ folder in the scripts folder's mods/ (in load
 * order, as the enemy scripts' mods load: skies_script_mods) and then from --files <dir>,
 * each laid out as the disc is (files/field/a002a.mld replaces /field/a002a.mld). A later
 * folder wins. Aurora's DVD layer serves them (aurora_dvd_overlay_files): a replaced file
 * keeps its entry number, so the drive model (src/sdk/dvd.c) still times its reads at the
 * disc file's place, with the new file's length; a path the disc does not have becomes a
 * new file the game can open by name.
 *
 * Registered after the scripts are converted from the disc (skies_scripts_load), so every
 * converter reads the disc's own files. Game thread, once; aurora's DVD worker then calls
 * the callbacks below, each open on a FILE of its own.
 */

#include "platform.h"
#include "scripting.h"

#include <stddef.h>
#include <stdint.h> /* before aurora/dvd.h, whose callbacks use int64_t */

#include <aurora/dvd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::files"

static char files_dir[1024];
static const char files_label[] = "--files";

void skies_mod_files_configure(const char *dir) { snprintf(files_dir, sizeof(files_dir), "%s", dir); }

typedef struct Replacement {
    char disc_path[512]; /* "/field/a002a.mld" */
    char *host_path;
    size_t size;
    const char *mod; /* the mod's name, or "--files" */
} Replacement;

typedef struct Gathering {
    Replacement *items;
    int count, capacity;
    const char *mod;
    int errors;
} Gathering;

static int same_path(const char *a, const char *b) {
    for (; *a != 0 && *b != 0; a++, b++) {
        char x = *a >= 'a' && *a <= 'z' ? (char)(*a - 'a' + 'A') : *a;
        char y = *b >= 'a' && *b <= 'z' ? (char)(*b - 'a' + 'A') : *b;
        if (x != y) {
            return 0;
        }
    }
    return *a == *b;
}

/* Any part of the path starting with '.' (.DS_Store, a folder an editor keeps). */
static int hidden(const char *relative) {
    const char *part = relative;
    while (part != NULL) {
        if (part[0] == '.') {
            return 1;
        }
        part = strchr(part, '/');
        part = part != NULL ? part + 1 : NULL;
    }
    return 0;
}

static void gather(void *context, const char *path, const char *relative) {
    Gathering *gathering = context;
    Replacement *item = NULL;
    char disc_path[512];
    FILE *file;
    long size;
    int i;

    if (hidden(relative)) {
        return;
    }
    if (snprintf(disc_path, sizeof(disc_path), "/%s", relative) >= (int)sizeof(disc_path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: path too long; skipped", gathering->mod, relative);
        gathering->errors++;
        return;
    }
    file = fopen(path, "rb");
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: cannot read it; skipped", gathering->mod, relative);
        if (file != NULL) {
            fclose(file);
        }
        gathering->errors++;
        return;
    }
    fclose(file);
    if ((unsigned long)size > 0x7FFFFFFFul) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: larger than the game can read; skipped", gathering->mod,
                  relative);
        gathering->errors++;
        return;
    }
    for (i = 0; i < gathering->count; i++) {
        if (same_path(gathering->items[i].disc_path, disc_path)) {
            item = &gathering->items[i];
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s replaces %s's", gathering->mod, relative, item->mod);
            free(item->host_path);
            break;
        }
    }
    if (item == NULL) {
        if (gathering->count == gathering->capacity) {
            int capacity = gathering->capacity != 0 ? gathering->capacity * 2 : 64;
            Replacement *grown = realloc(gathering->items, (size_t)capacity * sizeof(*grown));
            if (grown == NULL) {
                gathering->errors++;
                return;
            }
            gathering->items = grown;
            gathering->capacity = capacity;
        }
        item = &gathering->items[gathering->count++];
    }
    snprintf(item->disc_path, sizeof(item->disc_path), "%s", disc_path);
    item->host_path = malloc(strlen(path) + 1);
    if (item->host_path != NULL) {
        memcpy(item->host_path, path, strlen(path) + 1);
    }
    item->size = (size_t)size;
    item->mod = gathering->mod;
}

/* Aurora's callbacks: a handle is a FILE. */
static void *overlay_open(void *userdata) { return fopen((const char *)userdata, "rb"); }

static void overlay_close(void *handle) { fclose((FILE *)handle); }

static int64_t overlay_read(void *handle, uint8_t *buffer, size_t length) {
    size_t read = fread(buffer, 1, length, (FILE *)handle);
    return read == 0 && ferror((FILE *)handle) ? -1 : (int64_t)read;
}

static int64_t overlay_seek(void *handle, int64_t offset, int32_t whence) {
    FILE *file = handle;
    if (fseek(file, (long)offset, whence) != 0) {
        return -1;
    }
    return (int64_t)ftell(file);
}

int skies_mod_files_load(void) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    static char mod_labels[SKIES_SCRIPT_MODS_MAX][80];
    Gathering gathering = {0};
    AuroraOverlayCallbacks callbacks = {overlay_open, overlay_close, overlay_read, overlay_seek};
    AuroraOverlayFile *files;
    s32 *entries;
    const char *scripts = skies_scripts_folder();
    char path[1300];
    int count = 0, replaced = 0, added = 0, mod_errors, i;
    s32 base = aurora_dvd_base_entry_count();

    if (scripts != NULL) {
        count = skies_script_mods(scripts, mods, SKIES_SCRIPT_MODS_MAX);
        for (i = 0; i < count; i++) {
            snprintf(path, sizeof(path), "%s/mods/%s/files", scripts, mods[i]);
            snprintf(mod_labels[i], sizeof(mod_labels[i]), "mod %s", mods[i]);
            gathering.mod = mod_labels[i];
            skies_script_list_files(path, "", gather, &gathering);
        }
    }
    mod_errors = gathering.errors;
    if (files_dir[0] != 0) {
        gathering.mod = files_label;
        if (!skies_script_list_files(files_dir, "", gather, &gathering)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--files %s is not a folder", files_dir);
            free(gathering.items);
            return 0;
        }
    }
    /* A file under --files that cannot be used stops the game; one in a mod is skipped. */
    if (gathering.count == 0) {
        free(gathering.items);
        return gathering.errors == mod_errors;
    }

    files = calloc((size_t)gathering.count, sizeof(*files));
    entries = calloc((size_t)gathering.count, sizeof(*entries));
    if (files == NULL || entries == NULL) {
        free(files);
        free(entries);
        free(gathering.items);
        return 0;
    }
    for (i = 0; i < gathering.count; i++) {
        files[i].fileName = gathering.items[i].disc_path;
        files[i].userData = gathering.items[i].host_path;
        files[i].size = gathering.items[i].size;
    }
    aurora_dvd_overlay_callbacks(&callbacks);
    aurora_dvd_overlay_files(files, (size_t)gathering.count, entries);
    for (i = 0; i < gathering.count; i++) {
        const Replacement *item = &gathering.items[i];
        if (entries[i] < 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s could not be put on the disc", item->mod, item->disc_path + 1);
            gathering.errors++;
            mod_errors += item->mod != files_label;
        } else if (entries[i] < base) {
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s in place of the disc's", item->mod, item->disc_path + 1);
            replaced++;
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s added (the disc has no such file)", item->mod,
                      item->disc_path + 1);
            added++;
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%d disc files replaced and %d added by mods", replaced, added);
    /* Aurora copies the paths; the host paths stay with it (userData) for the rest of the run. */
    free(files);
    free(entries);
    free(gathering.items);
    return gathering.errors == mod_errors;
}
