/*
 * Tests of the game tables' Lua codec (decision 0025, docs/game-tables.md) on made-up
 * records only: every table filled with seeded random bytes (texts with quotes, escapes
 * and bytes past their end; floats that are NaN, infinite, negative zero and tiny),
 * extracted, verified byte for byte, and patched. tools/checks.sh builds and runs them
 * under the units-only preset:
 *
 *     cmake --build --preset units-only --target tables_tests
 *     build/units-only/tables_tests [-v]
 */

#include "tables.h"
#include "scripting.h"

#include "lua.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char last_error[4096];

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static void capture(int level, const char *message) {
    if (level == SKIES_SCRIPT_ERROR) {
        snprintf(last_error, sizeof(last_error), "%s", message);
    }
    if (verbose) {
        printf("  [report] %s\n", message);
    }
}

/* --------------------------------------------------------------------------- */
/* A made-up disc */

static unsigned char *records[64];
static char titles[64][128][32]; /* what each made-up pointer points at, by table and record */

static uint32_t seed = 0x12345678u;
static uint32_t next_random(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static const SkiesTableField *field_named(const SkiesTableDef *table, const char *name) {
    for (int i = 0; i < table->field_count; i++) {
        if (strcmp(table->fields[i].name, name) == 0) {
            return &table->fields[i];
        }
    }
    return NULL;
}

static void put_be32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v >> 24), p[1] = (unsigned char)(v >> 16), p[2] = (unsigned char)(v >> 8), p[3] = (unsigned char)v;
}

static void make_disc(void) {
    for (int t = 0; t < skies_tables_count(); t++) {
        const SkiesTableDef *table = skies_tables_def(t);
        size_t size = (size_t)table->record_size * table->count;
        records[t] = malloc(size);
        for (size_t b = 0; b < size; b++) {
            records[t][b] = (unsigned char)next_random();
        }
        if (table->names != NULL) {
            const SkiesTableField *f = field_named(table, table->name_field);
            for (unsigned r = 0; r < table->count; r++) {
                unsigned char *p = records[t] + (size_t)r * table->record_size + f->offset;
                char text[64];
                if (strcmp(table->name, "crew") == 0 && (r == 3 || r == 5)) {
                    snprintf(text, sizeof(text), "Twin");
                } else if (strcmp(table->names, "items") == 0) {
                    snprintf(text, sizeof(text), "Item %03u", (unsigned)(table->first_id + r));
                } else {
                    snprintf(text, sizeof(text), "%.3s %u", table->name, r);
                }
                if (f->type == SKIES_TABLE_TEXT) {
                    memset(p, 0, (size_t)f->text_size);
                    memcpy(p, text, strlen(text));
                } else {
                    put_be32(p, 0x80400000u + ((uint32_t)t << 12) + r * 0x20u);
                    snprintf(titles[t][r], sizeof(titles[t][r]), "%s", text);
                }
            }
        }
    }
    {
        /* Awkward texts: a quote, a backslash and Shift-JIS; bytes past the end. */
        const SkiesTableDef *weapons = skies_tables_find("weapons");
        unsigned char *name = records[0] + 1 * weapons->record_size;
        memcpy(name, "Q\"\\\x83\x7B", 6);
        memset(name + 6, 0, 11);
        name = records[0] + 2 * weapons->record_size;
        memcpy(name, "Item 002\0\x12\x34", 11);
        memset(name + 11, 0, 6);
    }
    {
        /* Floats the decimal form cannot carry. */
        const SkiesTableDef *characters = skies_tables_find("characters");
        const SkiesTableField *rates = field_named(characters, "rates");
        int t = (int)(characters - skies_tables_def(0));
        unsigned char *p = records[t] + rates->offset;
        put_be32(p, 0x80000000u);      /* -0.0 */
        put_be32(p + 4, 0x7F800000u);  /* infinity */
        put_be32(p + 8, 0x7FC01234u);  /* a NaN with a payload */
        put_be32(p + 12, 0x00000001u); /* the smallest subnormal */
        put_be32(p + 16, 0x3F800000u); /* 1.0 */
    }
}

static const unsigned char *fake_records(void *context, const SkiesTableDef *table) {
    (void)context;
    return records[table - skies_tables_def(0)];
}

static const char *fake_text(void *context, unsigned int address) {
    (void)context;
    uint32_t t = (address - 0x80400000u) >> 12, r = ((address - 0x80400000u) & 0xFFFu) / 0x20u;
    if (address >= 0x80400000u && address % 0x20u == 0 && t < 64 && r < 128) {
        return titles[t][r];
    }
    return NULL;
}

static const SkiesTablesSource source = {fake_records, fake_text, NULL};

static char root[1024];

static void write_patch(const char *text) {
    char path[1200];
    FILE *file;
    snprintf(path, sizeof(path), "%s/tables/zz_patch.lua", root);
    file = fopen(path, "wb");
    fputs(text, file);
    fclose(file);
}

static void remove_patch(void) {
    char path[1200];
    snprintf(path, sizeof(path), "%s/tables/zz_patch.lua", root);
    remove(path);
}

static char *read_file(const char *relative) {
    char path[1200];
    FILE *file;
    long size;
    char *text;
    snprintf(path, sizeof(path), "%s/%s", root, relative);
    file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = calloc(1, (size_t)size + 1);
    fread(text, 1, (size_t)size, file);
    fclose(file);
    return text;
}

static int index_of(const char *name) { return (int)(skies_tables_find(name) - skies_tables_def(0)); }

/* --------------------------------------------------------------------------- */

static void test_round_trip(void) {
    SkiesTables *tables;
    char *text;

    remove_patch();
    CHECK(skies_tables_extract(&source, root), "extract and verify: %s", last_error);
    CHECK(skies_tables_verify(&source, root), "verify: %s", last_error);
    tables = skies_tables_load(&source, root);
    CHECK(tables != NULL, "load: %s", last_error);
    for (int t = 0; tables != NULL && t < skies_tables_count(); t++) {
        int changed = 1;
        skies_tables_records(tables, t, &changed);
        CHECK(!changed, "%s changed with nothing edited", skies_tables_def(t)->name);
    }
    skies_tables_free(tables);

    text = read_file("tables/weapons.lua");
    CHECK(text != NULL, "no weapons.lua");
    if (text != NULL) {
        if (verbose) {
            printf("%.1500s\n", text);
        }
        CHECK(strstr(text, "  [items.item_003] = {\n    name = \"Item 003\",\n") != NULL, "weapon 3's key and name");
        CHECK(strstr(text, "name = \"Q\\\"\\\\\\x83{\",") != NULL, "escaped name");
        CHECK(strstr(text, "name = \"Item 002\\x00\\x124\",") != NULL, "bytes past the end");
        CHECK(strstr(text, "member = member.") != NULL || strstr(text, "member = ") != NULL, "member field");
        free(text);
    }
    text = read_file("tables/characters.lua");
    CHECK(text != NULL && strstr(text, "rates = { -0.0, { bits = 0x7F800000 }, { bits = 0x7FC01234 }, 1e-45, 1 },") !=
                              NULL,
          "special floats");
    free(text);
    text = read_file("names/crew.lua");
    CHECK(text != NULL && strstr(text, "  twin_3 = 3,\n") != NULL && strstr(text, "  twin_5 = 5,\n") != NULL,
          "shared names are numbered");
    free(text);
    text = read_file("names/shops.lua");
    CHECK(text != NULL && strstr(text, "  sho_7 = 7,\n") != NULL, "names through a pointer");
    free(text);
}

static SkiesTables *load_patch(const char *text) {
    SkiesTables *tables;
    write_patch(text);
    last_error[0] = 0;
    tables = skies_tables_load(&source, root);
    remove_patch();
    return tables;
}

static void test_patches(void) {
    SkiesTables *tables = load_patch(
        "return {\n"
        "  weapons = { [items.item_003] = { attack = 1234 } },\n"
        "  armor = { [items.item_080] = { bonuses = {} }, [items.item_081] = { who = who.vyse | who.fina } },\n"
        "  shops = { [shops.sho_0] = { stock = { items.item_005 } } },\n"
        "  crew = { [crew.twin_5] = { power = 7 } },\n"
        "  characters = { [member.aika] = { rates = { [2] = 1.5 } } },\n"
        "  levels = { [member.gilder] = { levels = { [99] = { 3, -4 } } } },\n"
        "}\n");
    CHECK(tables != NULL, "patch: %s", last_error);
    if (tables != NULL) {
        int changed;
        const unsigned char *w = skies_tables_records(tables, index_of("weapons"), &changed);
        const SkiesTableDef *weapons = skies_tables_find("weapons");
        size_t size = (size_t)weapons->record_size * weapons->count;
        CHECK(changed, "weapons changed");
        for (size_t b = 0; b < size; b++) {
            unsigned char want = records[0][b];
            if (b == 3 * 32 + 24) {
                want = 0x04;
            } else if (b == 3 * 32 + 25) {
                want = 0xD2;
            }
            CHECK(w[b] == want, "weapons byte %u", (unsigned)b);
        }
        {
            const unsigned char *a = skies_tables_records(tables, index_of("armor"), NULL);
            static const unsigned char empty[16] = {0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0};
            CHECK(memcmp(a + 24, empty, 16) == 0, "armor 80's bonuses emptied");
            CHECK(a[40 + 17] == 40, "armor 81's who: %d", a[40 + 17]);
            CHECK(memcmp(a + 40, records[index_of("armor")] + 40, 17) == 0 &&
                      memcmp(a + 58, records[index_of("armor")] + 58, 22) == 0,
                  "the rest of armor 81 kept");
        }
        {
            const unsigned char *s = skies_tables_records(tables, index_of("shops"), NULL);
            CHECK(s[8] == 0 && s[9] == 5, "shop 0 sells item 5");
            for (int i = 1; i < 48; i++) {
                CHECK(s[8 + 2 * i] == 0xFF && s[9 + 2 * i] == 0xFF, "shop 0's stock %d is -1", i);
            }
        }
        {
            const unsigned char *c = skies_tables_records(tables, index_of("crew"), NULL);
            CHECK(c[5 * 36 + 28] == 0 && c[5 * 36 + 29] == 7, "crew 5's power");
        }
        {
            const unsigned char *c = skies_tables_records(tables, index_of("characters"), NULL);
            const unsigned char *disc = records[index_of("characters")];
            static const unsigned char one_and_a_half[4] = {0x3F, 0xC0, 0, 0};
            CHECK(memcmp(c + 152 + 108 + 4, one_and_a_half, 4) == 0, "Aika's second rate");
            CHECK(memcmp(c + 152 + 108, disc + 152 + 108, 4) == 0 && memcmp(c + 152 + 116, disc + 152 + 116, 12) == 0,
                  "Aika's other rates kept");
        }
        {
            const unsigned char *l = skies_tables_records(tables, index_of("levels"), NULL);
            CHECK(l[5 * 198 + 196] == 3 && l[5 * 198 + 197] == 0xFC, "Gilder's level 99 pair");
        }
        skies_tables_free(tables);
    }
}

static void test_errors(void) {
    static const struct {
        const char *lua;
        const char *expect;
    } cases[] = {
        {"return { weapons = { [items.item_003] = { atack = 1 } } }", "no field 'atack' (closest: attack)"},
        {"return { weapons = { [items.item_003] = { attack = 70000 } } }", "70000 does not fit an s16"},
        {"return { weapons = { [items.no_such_item] = { attack = 1 } } }", "no constant named 'no_such_item'"},
        {"return { weapons = { [3] = { name = \"far too long for seventeen\" } } }", "do not fit its 17"},
        {"return { weapon = {} }", "no table 'weapon' (closest: weapons)"},
        {"return { weapons = { [9999] = {} } }", "no record 9999 (they are 0 to 79)"},
        {"return { armor = { [80] = { bonuses = { { stat = stat.attack, value = 1 }, x = 1 } } } }", "no gaps or names"},
        {"return { armor = { [80] = { bonuses = { { stat = stat.attack, valu = 1 } } } } }", "no field 'valu'"},
        {"return { weapons = { [0] = { member = member.nobody } } }", "no constant named 'nobody'"},
        {"return { weapons = { [0] = { price = 1.5 } } }", "1.5 is not a whole number"},
        {"return { weapons = { [0] = { price = \"100\" } } }", "a number, not a string"},
        {"return { armor = { [80] = { bonuses = { {}, {}, {}, {}, {} } } } }", "5 entries, but it holds 4"},
        {"return { experience = { [member.vyse] = { levels = { [100] = 1 } } } }", "entries [1] to [99]"},
        {"return 7", "returns { <table> ="},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        SkiesTables *tables = load_patch(cases[i].lua);
        CHECK(tables == NULL, "%s loaded", cases[i].lua);
        CHECK(strstr(last_error, cases[i].expect) != NULL, "%s: the error was \"%s\"", cases[i].lua, last_error);
        skies_tables_free(tables);
    }
}

/* The record-level calls another loader (the enemy records) uses. */
static void test_records(void) {
    const SkiesTableDef *weapons = skies_tables_layout("weapons");
    SkiesTableNames *names = skies_tables_names_from_folder(root);
    SkiesTableNames *built = skies_tables_names_from_source(&source);
    const unsigned char *disc = records[index_of("weapons")] + 3 * weapons->record_size;
    unsigned char copy[64];
    char *lua = skies_tables_record_to_lua(weapons, disc, names, 2);
    char *again = skies_tables_record_to_lua(weapons, disc, built, 2);
    char chunk[8192], error[512];
    lua_State *L = skies_script_open(NULL);

    CHECK(names != NULL && built != NULL && lua != NULL && again != NULL, "names and Lua");
    CHECK(lua != NULL && strncmp(lua, "  name = \"Item 003\",\n", 21) == 0, "record Lua: %.60s", lua ? lua : "");
    CHECK(lua != NULL && again != NULL && strcmp(lua, again) == 0, "names from the folder and from the disc agree");
    skies_tables_install_constants(L, root);
    snprintf(chunk, sizeof(chunk), "return {\n%s}\n", lua ? lua : "");
    memcpy(copy, disc, weapons->record_size);
    skies_tables_record_scramble(weapons, copy);
    CHECK(memcmp(copy, disc, weapons->record_size) != 0, "scrambled");
    CHECK(skies_script_compile(L, chunk, strlen(chunk), "record") && skies_script_call(L, 0, 1), "record compiles");
    CHECK(skies_tables_record_apply(L, -1, weapons, copy, error, sizeof(error)), "apply: %s", error);
    CHECK(memcmp(copy, disc, weapons->record_size) == 0, "the record comes back byte for byte");
    lua_settop(L, 0);
    snprintf(chunk, sizeof(chunk), "return { attack = 70000 }");
    CHECK(skies_script_compile(L, chunk, strlen(chunk), "bad") && skies_script_call(L, 0, 1), "bad compiles");
    CHECK(!skies_tables_record_apply(L, -1, weapons, copy, error, sizeof(error)), "70000 refused");
    CHECK(strstr(error, "weapons.attack: 70000 does not fit an s16") != NULL, "record error: %s", error);
    lua_settop(L, 0);
    skies_script_close(L);
    free(lua);
    free(again);
    skies_tables_names_free(names);
    skies_tables_names_free(built);
}

int main(int argc, char **argv) {
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    snprintf(root, sizeof(root), "%s", SKIES_TABLES_TEST_OUT);
    make_disc();
    test_round_trip();
    test_patches();
    test_errors();
    test_records();
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("tables tests passed\n");
    return 0;
}
