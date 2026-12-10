/*
 * The game's side of the data tables in Lua (decision 0025, docs/game-tables.md):
 * --extract-tables, --verify-tables and --tables.
 *
 * The records come from the disc: the executable's tables from the DOL as the disc has
 * it (skies_retail_disc_bytes, before any table is applied), and the growth tables from
 * battle/first.lmt. Nothing read here is written anywhere but the player's own folder.
 *
 * --tables <dir> loads <dir>/retail/tables before the retail data loader fills the game's
 * data: the executable's changed tables go into the loader's copy of the DOL (so the swap
 * program and the host layouts see them as if the disc had them), and the file's into
 * growth_tables_load's copy of first.lmt before it converts it to host order.
 */

#include "platform.h"
#include "scripting.h"
#include "tables.h"

#include <dolphin/dvd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::tables"

static char folder[1024];
static int enabled;
static SkiesTables *loaded;

/* The disc's files the tables read, whole, each read once. */
typedef struct DiscFile {
    const char *name;
    unsigned char *data;
    size_t length;
} DiscFile;

static DiscFile files[4];

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

static const char *plain_name(const char *name) { return name[0] == '/' ? name + 1 : name; }

static const DiscFile *disc_file(const char *name) {
    int slot;
    for (slot = 0; slot < (int)(sizeof(files) / sizeof(files[0])) && files[slot].name != NULL; slot++) {
        if (strcmp(files[slot].name, name) == 0) {
            return &files[slot];
        }
    }
    if (slot == (int)(sizeof(files) / sizeof(files[0]))) {
        return NULL;
    }
    {
        char path[256];
        s32 entry = DVDConvertPathToEntrynum(name);
        if (entry < 0) {
            snprintf(path, sizeof(path), "/%s", plain_name(name));
            entry = DVDConvertPathToEntrynum(path);
        }
        files[slot].name = name;
        if (entry >= 0) {
            files[slot].data = skies_disc_read_whole(entry, &files[slot].length);
        }
        if (files[slot].data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s from the disc", name);
        }
    }
    return &files[slot];
}

static const unsigned char *disc_records(void *context, const SkiesTableDef *table) {
    size_t size = (size_t)table->record_size * table->count;
    (void)context;
    if (table->source == SKIES_TABLE_FROM_DOL) {
        return skies_retail_disc_bytes(table->address, (unsigned int)size);
    }
    {
        const DiscFile *file = disc_file(table->file);
        if (file == NULL || file->data == NULL || file->length != table->file_size ||
            (size_t)table->address + size > file->length) {
            if (file != NULL && file->data != NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s is %u bytes on this disc, not the %u the tables expect",
                          table->file, (unsigned)file->length, table->file_size);
            }
            return NULL;
        }
        return file->data + table->address;
    }
}

static const char *disc_text(void *context, unsigned int address) {
    static char text[128];
    (void)context;
    for (unsigned int n = 0; n + 1 < sizeof(text); n++) {
        const unsigned char *p = skies_retail_disc_bytes(address + n, 1);
        if (p == NULL) {
            return NULL;
        }
        text[n] = (char)*p;
        if (*p == 0) {
            return text;
        }
    }
    text[sizeof(text) - 1] = 0;
    return text;
}

static const SkiesTablesSource source = {disc_records, disc_text, NULL};

const SkiesTablesSource *skies_tables_game_source(void) { return &source; }

static void root_of(const char *dir, char *out, size_t size) { snprintf(out, size, "%s/retail", dir); }

int skies_extract_tables(const char *dir) {
    char root[1100];
    skies_script_set_reporter(report);
    root_of(dir, root, sizeof(root));
    return skies_tables_extract(&source, root);
}

int skies_verify_tables(const char *dir) {
    char root[1100];
    skies_script_set_reporter(report);
    root_of(dir, root, sizeof(root));
    return skies_tables_verify(&source, root);
}

void skies_tables_configure(const char *dir) {
    snprintf(folder, sizeof(folder), "%s", dir);
    enabled = 1;
}

int skies_tables_apply_dol(unsigned char *dol, unsigned int dol_size) {
    char root[1100];
    int changed = 0;

    if (!enabled) {
        return 1;
    }
    skies_script_set_reporter(report);
    root_of(folder, root, sizeof(root));
    loaded = skies_tables_load(&source, root);
    if (loaded == NULL) {
        return 0;
    }
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        int differs = 0;
        const unsigned char *records = skies_tables_records(loaded, i, &differs);
        unsigned int size = table->record_size * table->count;
        long offset;
        if (table->source != SKIES_TABLE_FROM_DOL || !differs) {
            continue;
        }
        offset = skies_retail_dol_offset(table->address, size);
        if (offset < 0 || (unsigned long)offset + size > dol_size) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s at 0x%08X is not in the executable's data", table->name,
                      table->address);
            return 0;
        }
        memcpy(dol + offset, records, size);
        changed++;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "--tables %s: %d of the executable's tables changed", folder, changed);
    return 1;
}

void skies_tables_apply_file(const char *name, unsigned char *data, unsigned int length) {
    if (loaded == NULL) {
        return;
    }
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        int differs = 0;
        const unsigned char *records = skies_tables_records(loaded, i, &differs);
        unsigned int size = table->record_size * table->count;
        if (table->source != SKIES_TABLE_FROM_FILE || !differs ||
            strcmp(plain_name(table->file), plain_name(name)) != 0) {
            continue;
        }
        if (table->address + size > length) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s is shorter than the table; not applied", table->name, name);
            continue;
        }
        memcpy(data + table->address, records, size);
        skies_log(SKIES_LOG_INFO, MODULE, "%s: applied to %s", table->name, name);
    }
}
