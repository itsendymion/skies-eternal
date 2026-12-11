/*
 * The field scripts as Lua in the game (decision 0024, docs/modding/field-scripts.md):
 * extraction from the player's disc, the check of what was written, and the hook in
 * field_script_load that runs a script's Lua in place of the disc's bytecode.
 *
 * The opcode table is the retail descriptor table script_opcode_table (filled from the
 * player's main.dol at startup), each handler named by its row of
 * config/field_script_api.json (field_api_generated.h): the decompiler and compiler
 * (src/formats/field_script.h) take a command's name, layout and types from there.
 *
 * <dir>/retail gains (never committed; it is the player's disc):
 *
 *   events/<script>.lua   one per field/<script>.sct: the script as Lua
 *   text/<script>.lua     its messages, keyed by name, with the speaker taken out
 *   names/files.lua       the file and resource names the scripts pass (files.<name>)
 *
 * Extraction decompiles each script, compiles the Lua back and compares the two in the
 * normal form (fs_normal_form: the instructions, operands, expressions, jump targets and
 * messages, in address order), which is a proof that the interpreter does the same on
 * every path. --verify-scripts repeats the comparison from the files on disk.
 *
 * With --scripts, field_script_load asks skies_field_script_compiled for each script it
 * loads: the Lua is compiled to the disc's big-endian format and handed to the unchanged
 * load path (byte order, entry table, body). A script without Lua, or whose Lua does not
 * compile (reported with its line), loads from the disc.
 */

#include "platform.h"
#include "../../formats/field_script.h"
#include "../../game/include/script_data.h"
#include "field_api_generated.h"
#include "field_files.h"
#include "moonfish.h"
#include "scripting.h"

#include "lua.h"

#include <dolphin/dvd.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::scripts"

/* script_opcode_table on the host (src/formats/script_data.c): {flags, kind, handler}. */
typedef struct ScriptDescriptor {
    int32_t flags;
    uint16_t kind;
    uint16_t pad;
    void (*handler)(void);
} ScriptDescriptor;
extern const ScriptDescriptor script_opcode_table[];

/* The handlers config/field_script_api.json names, declared only to take their addresses. */
#define DECLARE(handler, lua, layout, types, special) extern void handler(void);
SKIES_FIELD_API(DECLARE)
#undef DECLARE

typedef struct ApiRow {
    void (*handler)(void);
    const char *lua;
    const char *layout;
    const char *types;
    int special;
} ApiRow;

static const ApiRow api_rows[] = {
#define ROW(handler, lua, layout, types, special) {handler, lua, layout, types, special},
    SKIES_FIELD_API(ROW)
#undef ROW
};

/* The opcode table from the descriptor table: each opcode's handler looked up among the
 * API's rows. A handler without a row (none on the USA disc) leaves its opcode unnamed:
 * a script that uses it does not decode. */
static void build_table(FsTable *table) {
    memset(table, 0, sizeof(*table));
    for (unsigned op = 0; op < FS_OPCODES; op++) {
        for (size_t i = 0; i < sizeof(api_rows) / sizeof(api_rows[0]); i++) {
            if (api_rows[i].handler == script_opcode_table[op].handler) {
                table->op[op].name = api_rows[i].lua;
                table->op[op].layout = api_rows[i].layout;
                table->op[op].types = api_rows[i].types;
                table->op[op].special = api_rows[i].special;
                break;
            }
        }
    }
}

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

/* "field/ME017A.sct" -> "me017a"; 0 when it is not a script file's name. */
static int script_name(const char *path, char *out, size_t size) {
    const char *base = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    size_t n = strlen(base);
    if (n < 5 || n - 4 >= size) {
        return 0;
    }
    for (size_t i = 0; i < 4; i++) {
        if (tolower((unsigned char)base[n - 4 + i]) != ".sct"[i]) {
            return 0;
        }
    }
    for (size_t i = 0; i < n - 4; i++) {
        out[i] = (char)tolower((unsigned char)base[i]);
    }
    out[n - 4] = 0;
    return 1;
}

static char *read_text(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    long n = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *text = malloc((size_t)(n > 0 ? n : 0) + 1);
    if (text == NULL || (n > 0 && fread(text, 1, (size_t)n, file) != (size_t)n)) {
        fclose(file);
        free(text);
        return NULL;
    }
    fclose(file);
    text[n > 0 ? n : 0] = 0;
    *length = (size_t)(n > 0 ? n : 0);
    return text;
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

/* Compiles <root>/events/<name>.lua with <root>/text/<name>.lua into `out`. Returns 1, 0
 * with `error` set, or -1 when the script has no Lua. */
static int compile_script(lua_State *L, const FsTable *table, FsStrings *strings, const char *root, const char *name,
                          FsBuffer *out, char *error, size_t size) {
    char path[1200], text_path[1200], chunk[96];
    size_t length, text_length;
    snprintf(path, sizeof(path), "%s/events/%s.lua", root, name);
    char *source = read_text(path, &length);
    if (source == NULL) {
        return -1;
    }
    snprintf(text_path, sizeof(text_path), "%s/text/%s.lua", root, name);
    char *text = read_text(text_path, &text_length);
    FsMessages messages = {0};
    int ok = 1;
    if (text != NULL) {
        snprintf(chunk, sizeof(chunk), "text/%s.lua", name);
        ok = skies_field_texts_load(L, text, text_length, chunk, &messages, error, size);
        free(text);
    }
    if (ok) {
        ok = fs_compile(table, strings, &messages, source, length, name, out, error, size);
    }
    fs_messages_free(&messages);
    free(source);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* The disc's scripts */

typedef void (*ScriptVisitor)(void *context, const char *name, const uint8_t *data, size_t length);

/* Every .sct in /field, decompressed, in the disc's order. */
static void walk_scripts(ScriptVisitor visit, void *context) {
    DVDDir dir;
    DVDDirEntry entry;
    if (!DVDOpenDir("/field", &dir)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the disc has no /field folder");
        return;
    }
    while (DVDReadDir(&dir, &entry)) {
        char name[64];
        if (entry.isDir || !script_name(entry.name, name, sizeof(name))) {
            continue;
        }
        size_t length;
        unsigned char *data = skies_disc_read_whole(entry.entryNum, &length);
        if (data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read /field/%s", entry.name);
            continue;
        }
        visit(context, name, data, length);
        free(data);
    }
    DVDCloseDir(&dir);
}

typedef struct Pass {
    const char *root;
    FsTable table;
    FsStrings strings;
    lua_State *L;
    int scripts, converted, same, identical, failed, missing;
    unsigned long raw, unstructured;
} Pass;

/* The compiled bytes against the disc's script: 1 when the normal forms are equal. */
static int same_script(Pass *pass, const char *name, const FsScript *disc, const FsBuffer *compiled,
                       const uint8_t *data, size_t length) {
    FsScript again;
    char error[700];
    int same = 0;
    if (!fs_decode(&again, &pass->table, (const uint8_t *)compiled->data, (uint32_t)compiled->length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua compiles to a script that does not decode: %s",
                  name, again.problem);
    } else if (!fs_compare(disc, &again, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua does something else: %s", name, error);
    } else {
        same = 1;
        pass->identical += compiled->length == length && memcmp(compiled->data, data, length) == 0;
    }
    fs_free(&again);
    return same;
}

static void extract_one(void *context, const char *name, const uint8_t *data, size_t length) {
    Pass *pass = context;
    FsScript disc;
    FsDecompiled lua;
    char error[700], path[1200];
    pass->scripts++;
    if (!fs_decode(&disc, &pass->table, data, (uint32_t)length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct does not decode: %s", name, disc.problem);
        pass->failed++;
        fs_free(&disc);
        return;
    }
    if (!fs_decompile(&disc, name, &pass->strings, &lua, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct does not convert: %s", name, error);
        pass->failed++;
        fs_decompiled_free(&lua);
        fs_free(&disc);
        return;
    }
    pass->converted++;
    pass->raw += lua.raw;
    pass->unstructured += lua.unstructured;
    FsBuffer text = {0};
    fs_messages_write(&lua.messages, name, &text);
    snprintf(path, sizeof(path), "%s/events/%s.lua", pass->root, name);
    write_text(path, lua.lua.data, lua.lua.length);
    snprintf(path, sizeof(path), "%s/text/%s.lua", pass->root, name);
    write_text(path, text.data, text.length);
    FsBuffer compiled = {0};
    if (!fs_compile(&pass->table, &pass->strings, &lua.messages, lua.lua.data, lua.lua.length, name, &compiled, error,
                    sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua does not compile: %s", name, error);
        pass->failed++;
    } else if (same_script(pass, name, &disc, &compiled, data, length)) {
        pass->same++;
    } else {
        pass->failed++;
    }
    fs_buffer_free(&compiled);
    fs_buffer_free(&text);
    fs_decompiled_free(&lua);
    fs_free(&disc);
}

static void verify_one(void *context, const char *name, const uint8_t *data, size_t length) {
    Pass *pass = context;
    FsScript disc;
    char error[700];
    pass->scripts++;
    if (!fs_decode(&disc, &pass->table, data, (uint32_t)length)) {
        fs_free(&disc);
        pass->failed++;
        return;
    }
    FsBuffer compiled = {0};
    int result = compile_script(pass->L, &pass->table, &pass->strings, pass->root, name, &compiled, error,
                                sizeof(error));
    if (result < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct has no script (events/%s.lua)", name, name);
        pass->missing++;
    } else if (result == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "events/%s.lua does not compile: %s", name, error);
        pass->failed++;
    } else if (same_script(pass, name, &disc, &compiled, data, length)) {
        pass->same++;
    } else {
        pass->failed++;
    }
    fs_buffer_free(&compiled);
    fs_free(&disc);
}

/* names/files.lua into `strings`; 0 when it is missing or does not load. */
static int load_strings(lua_State *L, const char *root, FsStrings *strings) {
    char path[1200], error[600];
    size_t length;
    snprintf(path, sizeof(path), "%s/names/files.lua", root);
    char *source = read_text(path, &length);
    if (source == NULL) {
        return 0;
    }
    int ok = skies_field_strings_load(L, source, length, "names/files.lua", strings, error, sizeof(error));
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s", error);
    }
    free(source);
    return ok;
}

int skies_field_scripts_extract(const char *root) {
    static Pass pass;
    char path[1200];
    memset(&pass, 0, sizeof(pass));
    pass.root = root;
    build_table(&pass.table);
    skies_script_set_reporter(report);
    snprintf(path, sizeof(path), "%s/events", root);
    int made = skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/text", root);
    made = made && skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/names", root);
    if (!made || !skies_script_make_folders(path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make the folders under %s", root);
        return 0;
    }
    walk_scripts(extract_one, &pass);
    FsBuffer names = {0};
    skies_field_strings_write(&pass.strings, &names);
    snprintf(path, sizeof(path), "%s/names/files.lua", root);
    int wrote = write_text(path, names.data, names.length);
    fs_buffer_free(&names);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d field scripts: %d converted, %d compile back to the same script (%d byte for "
              "byte), %d failed; %lu expressions left as rpn{...}, %lu jumps as if-goto; %zu file names",
              pass.scripts, pass.converted, pass.same, pass.identical, pass.failed, pass.raw, pass.unstructured,
              pass.strings.count);
    fs_strings_free(&pass.strings);
    return wrote && pass.scripts > 0 && pass.failed == 0;
}

int skies_field_scripts_verify(const char *root) {
    static Pass pass;
    memset(&pass, 0, sizeof(pass));
    pass.root = root;
    build_table(&pass.table);
    skies_script_set_reporter(report);
    pass.L = skies_script_open(NULL);
    if (pass.L == NULL) {
        return 0;
    }
    if (!load_strings(pass.L, root, &pass.strings)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-scripts: no field scripts in %s (names/files.lua)", root);
        skies_script_close(pass.L);
        return 0;
    }
    walk_scripts(verify_one, &pass);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d field scripts: %d compile to the disc's script, %d differ or do not compile, %d "
              "have no Lua",
              pass.scripts, pass.same, pass.failed, pass.missing);
    skies_script_close(pass.L);
    fs_strings_free(&pass.strings);
    return pass.scripts > 0 && pass.failed == 0 && pass.missing == 0;
}

/* --------------------------------------------------------------------------- */
/* The hook (--scripts) */

static struct {
    int open;
    char root[1100];
    FsTable table;
    FsStrings strings;
    lua_State *L;
    unsigned long compiled;
} hook;

int skies_field_scripts_open(const char *root) {
    char path[1200];
    snprintf(hook.root, sizeof(hook.root), "%s", root);
    build_table(&hook.table);
    hook.L = skies_script_open(NULL);
    if (hook.L == NULL) {
        return 0;
    }
    if (!load_strings(hook.L, root, &hook.strings)) {
        snprintf(path, sizeof(path), "%s/names/files.lua", root);
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "no field scripts (%s is missing; run --extract-scripts again): the disc's field scripts play", path);
        skies_script_close(hook.L);
        hook.L = NULL;
        return 1;
    }
    hook.open = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "field scripts load from %s/events", root);
    return 1;
}

void *skies_field_script_compiled(const char *path, unsigned int *length) {
    static FsBuffer out;
    char name[64], error[700];
    if (!hook.open || path == NULL || !script_name(path, name, sizeof(name))) {
        return NULL;
    }
    fs_buffer_free(&out);
    int result = compile_script(hook.L, &hook.table, &hook.strings, hook.root, name, &out, error, sizeof(error));
    lua_settop(hook.L, 0);
    if (result <= 0) {
        if (result == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "events/%s.lua does not compile, so the disc's script plays: %s", name,
                      error);
        }
        return NULL;
    }
    if (hook.compiled++ < 3 || hook.compiled % 50 == 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "field script %s from events/%s.lua (%zu bytes)", path, name, out.length);
    }
    *length = (unsigned int)out.length;
    return out.data; /* ours until the next call */
}

/* --------------------------------------------------------------------------- */
/* Built-in changes (--quick-moonfish) */

/*
 * --quick-moonfish (docs/quick-move.md, moonfish.c): Doc's feeding scene, whatever bytes
 * are about to load (the disc's, or --scripts' own), decompiled, changed and compiled
 * again. NULL, and the bytes load as they are, when the option is off, the script is
 * another one, or the change cannot be made (logged once a scene).
 */
void *skies_field_script_patched(const char *path, const void *data, unsigned int *length) {
    static FsBuffer out;
    static FsTable table;
    static int table_built;
    char name[64], error[700];
    if (path == NULL || data == NULL || !skies_quick_moonfish() || !script_name(path, name, sizeof(name)) ||
        strcmp(name, SKIES_MOONFISH_SCRIPT) != 0) {
        return NULL;
    }
    if (!table_built) {
        build_table(&table);
        table_built = 1;
    }
    FsScript script;
    FsStrings strings = {0};
    FsDecompiled lua = {0};
    FsBuffer patched = {0};
    int ok = 0;
    fs_buffer_free(&out);
    if (!fs_decode(&script, &table, data, *length)) {
        snprintf(error, sizeof(error), "it does not decode: %s", script.problem);
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error)) &&
               skies_moonfish_patch(lua.lua.data, lua.lua.length, &lua.messages, &patched, error, sizeof(error)) &&
               fs_compile(&table, &strings, &lua.messages, patched.data, patched.length, name, &out, error,
                          sizeof(error))) {
        FsScript check;
        ok = fs_decode(&check, &table, (const uint8_t *)out.data, (uint32_t)out.length);
        if (!ok) {
            snprintf(error, sizeof(error), "the changed script does not decode: %s", check.problem);
        }
        fs_free(&check);
    }
    fs_buffer_free(&patched);
    fs_decompiled_free(&lua);
    fs_strings_free(&strings);
    fs_free(&script);
    if (!ok) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--quick-moonfish: %s plays as it is: %s", path, error);
        fs_buffer_free(&out);
        return NULL;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "--quick-moonfish: %s feeds several Moonfish a round (%zu bytes)", path,
              out.length);
    *length = (unsigned int)out.length;
    return out.data; /* ours until the next call */
}
