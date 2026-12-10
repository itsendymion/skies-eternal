/*
 * --extract-maps <dir> and --verify-maps <dir>: the object lists of the player's own
 * disc as Lua, and checked (docs/map-objects.md, decision 0026).
 *
 * Nothing extracted from a disc is ever committed: the repository holds this converter,
 * and each player runs it on their own disc. It writes <dir>/retail:
 *
 *   maps/<disc path>.lua   one file per model file (.mld) with an object list, at the disc
 *                          file's path with .lua (maps/field/a0/a000.lua): the section's
 *                          fingerprint and its objects (map_lua.h)
 *   extraction.txt         the converter's version and the counts
 *
 * Before it writes anything it compares every entry of the loaded route object table
 * lbl_802E2888 (name and handler) with config/map_objects.json, so a wrong row there
 * cannot turn into a wrong kind. Each file's section is read (map_objects.c, which
 * refuses any layout it does not know), written as Lua, read back, written as bytes and
 * compared with the disc's section byte for byte; only a file that comes back exact is
 * written. --verify-maps loads the folder as the game does and checks every model file
 * of the disc against it: unchanged, edited (and playable: map_objects_check_edit), or
 * missing; it fails on a file that does not read, an edit the loader cannot play, a
 * missing file, or a file whose disc section is not on this disc.
 */

#include "platform.h"
#include "../../formats/map_objects.h"
#include "map_files.h"
#include "map_kinds_generated.h"
#include "map_lua.h"
#include "scripting.h"

#include <dolphin/dvd.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::maps"

/* lbl_802E2888 in the host layout (config/retail_data.json: 24-byte entries, the name's
 * 16 bytes then the handler). */
typedef struct RouteEntry {
    char name[16];
    void *handler;
} RouteEntry;

extern RouteEntry lbl_802E2888[];

/* The handlers config/map_objects.json names, declared only to take their addresses. */
#define DECLARE(index, text, function) extern void function(void);
SKIES_MAP_TABLE(DECLARE)
#undef DECLARE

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

static int table_matches(void) {
    int ok = 1;
#define CHECK_ENTRY(index, text, function)                                                                             \
    if (strncmp(lbl_802E2888[index].name, text, 16) != 0 || lbl_802E2888[index].handler != (void *)function) {        \
        skies_log(SKIES_LOG_ERROR, MODULE, "entry %d of lbl_802E2888 is not %s (%s) as config/map_objects.json says",   \
                  index, text, #function);                                                                             \
        ok = 0;                                                                                                        \
    }
    SKIES_MAP_TABLE(CHECK_ENTRY)
#undef CHECK_ENTRY
    if (lbl_802E2888[SKIES_MAP_TABLE_ENTRIES].name[0] != 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "lbl_802E2888 has more than %d entries", SKIES_MAP_TABLE_ENTRIES);
        ok = 0;
    }
    return ok;
}

typedef void (*FileVisitor)(void *context, const char *path, const uint8_t *data, size_t length);

/* Every .mld on the disc with an object list, in the disc's directory order. */
static void walk(const char *directory, FileVisitor visit, void *context) {
    DVDDir dir;
    DVDDirEntry entry;
    if (!DVDOpenDir(directory, &dir)) {
        return;
    }
    while (DVDReadDir(&dir, &entry)) {
        char path[512];
        snprintf(path, sizeof(path), "%s%s%s", directory, strcmp(directory, "/") == 0 ? "" : "/", entry.name);
        if (entry.isDir) {
            walk(path, visit, context);
        } else if (ends_with(path, ".mld")) {
            size_t length;
            unsigned char *data = skies_disc_read_whole(entry.entryNum, &length);
            if (data == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", path);
                continue;
            }
            if (length >= SKIES_MAP_HEADER_SIZE && memcmp(data + 0x14, "NMLD", 4) == 0) {
                visit(context, path, data, length);
            }
            free(data);
        }
    }
    DVDCloseDir(&dir);
}

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

static lua_State *map_state(void) {
    lua_State *L = skies_script_open(NULL);
    if (L != NULL) {
        skies_map_lua_install(L);
    }
    return L;
}

static int write_text(const char *path, const char *text, size_t length) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", path);
        return 0;
    }
    fwrite(text, 1, length, file);
    fclose(file);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Extracting */

typedef struct Extract {
    lua_State *L;
    const char *root;
    int files, objects, refused, failed, written;
} Extract;

/* Whether `objects`, written as Lua and read back, gives the disc's bytes; the Lua text
 * in `*lua` when it does. */
static int round_trip(Extract *x, const char *path, const uint8_t *data, size_t length, const SkiesMapObjects *objects,
                      uint64_t source, char **lua) {
    SkiesMapObjects back;
    uint64_t back_source;
    char error[512];
    size_t size;
    uint8_t *bytes;
    int same;

    *lua = skies_map_objects_to_lua(objects, source, path, error, sizeof(error));
    if (*lua == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s", path, error);
        return 0;
    }
    if (!skies_map_objects_from_lua(x->L, *lua, strlen(*lua), path, &back, &back_source, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the Lua does not read back: %s", path, error);
        free(*lua);
        *lua = NULL;
        return 0;
    }
    size = skies_map_objects_size(&back);
    bytes = malloc(size);
    skies_map_objects_write(&back, bytes);
    /* +0x10 and +0x14 are the texture table and "NMLD", not the section's. */
    same = back_source == source && skies_map_objects_equal(&back, objects) && size <= length &&
           memcmp(bytes, data, 0x10) == 0 &&
           memcmp(bytes + SKIES_MAP_HEADER_SIZE, data + SKIES_MAP_HEADER_SIZE, size - SKIES_MAP_HEADER_SIZE) == 0 &&
           skies_map_objects_fingerprint(bytes, size) == source;
    if (!same) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the Lua reads back to other bytes than the disc's", path);
        free(*lua);
        *lua = NULL;
    }
    free(bytes);
    skies_map_objects_free(&back);
    return same;
}

static void extract_file(void *context, const char *path, const uint8_t *data, size_t length) {
    Extract *x = context;
    SkiesMapObjects objects;
    char error[512], target[1400], folder[1400], *slash, *lua;
    uint64_t source;

    x->files++;
    if (!skies_map_objects_read(data, length, &objects, error, sizeof(error))) {
        x->refused++;
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: not extracted: %s", path, error);
        return;
    }
    source = skies_map_objects_fingerprint(data, length);
    x->objects += (int)objects.count;
    if (!round_trip(x, path, data, length, &objects, source, &lua)) {
        x->failed++;
        skies_map_objects_free(&objects);
        return;
    }
    skies_map_objects_free(&objects);
    snprintf(target, sizeof(target), "%s/maps/%s", x->root, path + 1);
    snprintf(target + strlen(target) - 4, 5, ".lua");
    snprintf(folder, sizeof(folder), "%s", target);
    slash = strrchr(folder, '/');
    *slash = 0;
    if (!skies_script_make_folders(folder)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make %s", folder);
        x->failed++;
    } else if (write_text(target, lua, strlen(lua))) {
        x->written++;
    } else {
        x->failed++;
    }
    free(lua);
}

int skies_extract_maps(const char *dir) {
    Extract x = {0};
    char root[1100], path[1200], summary[512];
    int length;

    skies_script_set_reporter(report);
    if (!table_matches()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "config/map_objects.json disagrees with the disc's table; nothing written");
        return 0;
    }
    snprintf(root, sizeof(root), "%s/retail", dir);
    x.root = root;
    x.L = map_state();
    if (x.L == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start");
        return 0;
    }
    walk("/", extract_file, &x);
    skies_script_close(x.L);
    length = snprintf(summary, sizeof(summary),
                      "converter %d\nmodel files %d\nobjects %d\nwritten %d\nnot an object list %d\nfailed %d\n",
                      SKIES_MAP_CONVERTER_VERSION, x.files, x.objects, x.written, x.refused, x.failed);
    snprintf(path, sizeof(path), "%s/maps", root);
    if (skies_script_make_folders(path)) {
        snprintf(path, sizeof(path), "%s/maps/extraction.txt", root);
        write_text(path, summary, (size_t)length);
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-maps: %d model files, %d objects: %d written and read back byte for byte, %d not laid out "
              "as an object list, %d failed",
              x.files, x.objects, x.written, x.refused, x.failed);
    /* Load what was written, as the game will, and check it again. */
    return skies_verify_maps(dir) && x.failed == 0;
}

/* --------------------------------------------------------------------------- */
/* Verifying */

typedef struct Verify {
    SkiesMapFolder folder;
    int files, unchanged, edited, missing, unplayable, refused;
} Verify;

static void verify_file(void *context, const char *path, const uint8_t *data, size_t length) {
    Verify *v = context;
    SkiesMapObjects disc;
    SkiesMapFile *file;
    char error[512];
    int edited, others;

    v->files++;
    if (!skies_map_objects_read(data, length, &disc, error, sizeof(error))) {
        v->refused++;
        return;
    }
    file = skies_map_folder_pick(&v->folder, skies_map_objects_fingerprint(data, length), &disc, &edited, &others);
    if (file == NULL) {
        v->missing++;
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: no map file comes from it", path);
    } else if (!edited) {
        v->unchanged++;
    } else if (!skies_map_objects_check_edit(&disc, &file->objects, error, sizeof(error))) {
        v->unplayable++;
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s", file->relative, error);
    } else {
        v->edited++;
        skies_log(SKIES_LOG_INFO, MODULE, "%s: edited (%u objects, %u on the disc), plays for %s", file->relative,
                  file->objects.count, disc.count, path);
        if (others > 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%d other edited files come from the same section as %s; only %s plays",
                      others, path, file->relative);
        }
    }
    if (file != NULL) {
        for (int i = 0; i < v->folder.count; i++) {
            if (v->folder.files[i].source == file->source) {
                v->folder.files[i].used = 1;
            }
        }
    }
    skies_map_objects_free(&disc);
}

int skies_verify_maps(const char *dir) {
    static Verify v;
    char root[1100];
    lua_State *L;
    int stale = 0;

    skies_script_set_reporter(report);
    memset(&v, 0, sizeof(v));
    snprintf(root, sizeof(root), "%s/retail/maps", dir);
    L = map_state();
    if (L == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start");
        return 0;
    }
    if (skies_map_folder_load(L, root, &v.folder) == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-maps: no map files in %s", root);
        skies_script_close(L);
        return 0;
    }
    walk("/", verify_file, &v);
    for (int i = 0; i < v.folder.count; i++) {
        if (!v.folder.files[i].used) {
            stale++;
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: its source is no section of this disc", v.folder.files[i].relative);
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-maps: %d model files: %d match their map file, %d edited and playable, %d edits the loader "
              "cannot play, %d with no map file, %d not object lists; %d map files, %d did not read, %d from no "
              "section of this disc",
              v.files, v.unchanged, v.edited, v.unplayable, v.missing, v.refused, v.folder.count, v.folder.errors,
              stale);
    skies_map_folder_free(&v.folder);
    skies_script_close(L);
    return v.unplayable == 0 && v.missing == 0 && v.folder.errors == 0 && stale == 0;
}
