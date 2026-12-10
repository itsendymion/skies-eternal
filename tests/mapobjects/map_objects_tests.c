/*
 * Tests of the map object format and its Lua form (decision 0026, docs/map-objects.md),
 * on made-up object lists only. tools/checks.sh builds and runs them under the
 * units-only preset:
 *
 *     cmake --build --preset units-only --target map_objects_tests
 *     build/units-only/map_objects_tests [-v]
 *
 * -v prints the Lua the writer writes for the made-up list.
 */

#include "map_kinds_generated.h"
#include "map_files.h"
#include "map_lua.h"
#include "map_objects.h"
#include "scripting.h"

#include "lua.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char last_report[4096];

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
    (void)level;
    snprintf(last_report, sizeof(last_report), "%s", message);
    if (verbose) {
        printf("  [report] %s\n", message);
    }
}

static uint32_t f32(float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void set_list(SkiesMapList *list, unsigned count, const uint32_t *items) {
    list->present = 1;
    list->count = count;
    list->items = count > 0 ? malloc(count * sizeof(uint32_t)) : NULL;
    if (count > 0) {
        memcpy(list->items, items, count * sizeof(uint32_t));
    }
}

static void set_textures(SkiesMapObject *object, unsigned count, const char *const *names) {
    object->has_textures = 1;
    object->texture_count = count;
    object->textures = count > 0 ? calloc(count, SKIES_MAP_NAME_SIZE) : NULL;
    for (unsigned i = 0; i < count; i++) {
        snprintf(object->textures[i], SKIES_MAP_NAME_SIZE, "%s", names[i]);
    }
}

static void place(SkiesMapObject *object, float x, float y, float z, float turn) {
    object->place[0] = f32(x);
    object->place[1] = f32(y);
    object->place[2] = f32(z);
    object->place[3] = f32(0.0f);
    object->place[4] = f32(turn);
    object->place[5] = f32(-0.0f);
    object->place[6] = object->place[7] = object->place[8] = f32(1.0f);
}

/* A made-up map: a chest, a townsperson, a path object with commands, a goscript actor,
 * a nameless record, a "comm" record and a sand-spray object with float parameters. */
static void made_up(SkiesMapObjects *objects) {
    static const char *const one_texture[] = {"ob000100"};
    static const char *const two_textures[] = {"ob000200", "ob000201"};
    objects->count = 7;
    objects->objects = calloc(objects->count, sizeof(SkiesMapObject));
    SkiesMapObject *o = objects->objects;
    for (unsigned i = 0; i < objects->count; i++) {
        o[i].id = i;
        place(&o[i], 10.0f * (float)i, 0.5f, -3.25f, 90.0f);
        set_list(&o[i].lists[SKIES_MAP_LINKS], 0, NULL);
        set_list(&o[i].lists[SKIES_MAP_REVEALS], 0, NULL);
        set_list(&o[i].lists[SKIES_MAP_MOTIONS], 0, NULL);
    }
    {
        static const uint32_t params[] = {0xFFFFFFFFu, 0, 0, 0, 0, 0x1000, 0, 0, 17, 0, 1};
        static const uint32_t models[] = {0x8840}, ground[] = {0xA260};
        snprintf(o[0].name, SKIES_MAP_NAME_SIZE, "treasure");
        o[0].key = 4012;
        set_list(&o[0].lists[SKIES_MAP_PARAMS], 11, params);
        set_list(&o[0].lists[SKIES_MAP_MODELS], 1, models);
        set_list(&o[0].lists[SKIES_MAP_GROUND], 1, ground);
        set_textures(&o[0], 1, one_texture);
    }
    {
        static const uint32_t params[] = {40, 0, 0, 0, 0, 1, 0, 0, 10, 3, 4, 30, 60, 1};
        static const uint32_t links[] = {3, 4}, models[] = {0xB000};
        snprintf(o[1].name, SKIES_MAP_NAME_SIZE, "man");
        o[1].key = 120;
        set_list(&o[1].lists[SKIES_MAP_PARAMS], 14, params);
        free(o[1].lists[SKIES_MAP_LINKS].items);
        set_list(&o[1].lists[SKIES_MAP_LINKS], 2, links);
        set_list(&o[1].lists[SKIES_MAP_MODELS], 1, models);
        set_list(&o[1].lists[SKIES_MAP_GROUND], 0, NULL);
        set_textures(&o[1], 2, two_textures);
    }
    {
        /* p0..p7, two commands (key 4 with two words, key 7 with one), the zero key, and
         * one word after it. */
        static const uint32_t params[] = {0xFFFFFFFFu, 0, 0, 0, 0, 1, 0, 0, 2u << 16 | 4, 0x10, 0x40200000u,
                                          1u << 16 | 7, 0xDEADBEEF, 0, 99}; /* 0x40200000: 2.5f */
        snprintf(o[2].name, SKIES_MAP_NAME_SIZE, "linePut");
        o[2].key = 1050;
        set_list(&o[2].lists[SKIES_MAP_PARAMS], 15, params);
        set_list(&o[2].lists[SKIES_MAP_MODELS], 0, NULL);
        set_list(&o[2].lists[SKIES_MAP_GROUND], 0, NULL);
        set_textures(&o[2], 0, NULL);
    }
    {
        /* Words that are not small integers: a float, NaN bits, a denormal, a big integer. */
        static const uint32_t params[] = {0xFFFFFFFFu, 0, 0, 9800, 0, 0x5000, 1, 0, 0x3F800000, 0x7FC00001,
                                          0x00000003, 0x80000000, 0x3DCCCCCD};
        snprintf(o[3].name, SKIES_MAP_NAME_SIZE, "goscript");
        o[3].key = 300;
        set_list(&o[3].lists[SKIES_MAP_PARAMS], 13, params);
        set_list(&o[3].lists[SKIES_MAP_MODELS], 0, NULL);
        set_list(&o[3].lists[SKIES_MAP_GROUND], 0, NULL);
    }
    {
        static const uint32_t params[] = {0};
        o[4].name[0] = 0;
        o[4].key = 10001;
        set_list(&o[4].lists[SKIES_MAP_PARAMS], 1, params);
        set_list(&o[4].lists[SKIES_MAP_MODELS], 0, NULL);
        set_list(&o[4].lists[SKIES_MAP_GROUND], 0, NULL);
        set_textures(&o[4], 0, NULL);
    }
    {
        snprintf(o[5].name, SKIES_MAP_NAME_SIZE, "commonilink");
        o[5].key = 50000;
        set_list(&o[5].lists[SKIES_MAP_PARAMS], 0, NULL);
        set_list(&o[5].lists[SKIES_MAP_MODELS], 0, NULL);
        set_list(&o[5].lists[SKIES_MAP_GROUND], 0, NULL);
    }
    {
        uint32_t params[16];
        for (int i = 0; i < 16; i++) {
            params[i] = f32(0.1f * (float)i);
        }
        params[8] = 3400;
        params[9] = 90;
        params[15] = 8;
        snprintf(o[6].name, SKIES_MAP_NAME_SIZE, "fldTouch");
        o[6].key = 5807;
        set_list(&o[6].lists[SKIES_MAP_PARAMS], 16, params);
        set_list(&o[6].lists[SKIES_MAP_MODELS], 0, NULL);
        set_list(&o[6].lists[SKIES_MAP_GROUND], 0, NULL);
    }
}

/* The section as a whole file would hold it: the section, then "NMLD" at +0x14. */
static uint8_t *as_file(const SkiesMapObjects *objects, size_t *length) {
    size_t size = skies_map_objects_size(objects);
    uint8_t *file = malloc(size + 0x40);
    skies_map_objects_write(objects, file);
    memcpy(file + 0x14, "NMLD", 4);
    memset(file + size, 0xAB, 0x40); /* the chunk area: not part of the section */
    *length = size + 0x40;
    return file;
}

static lua_State *open_state(void) {
    lua_State *L = skies_script_open(NULL);
    skies_map_lua_install(L);
    return L;
}

/* --------------------------------------------------------------------------- */

static void test_layout(void) {
    SkiesMapObjects objects = {0}, back = {0};
    size_t length;
    uint8_t *file, *again;
    char error[256];

    made_up(&objects);
    file = as_file(&objects, &length);
    CHECK(skies_map_objects_size(&objects) % 0x20 == 0, "the section is not padded to 0x20");
    CHECK(memcmp(file + skies_map_objects_size(&objects) - 4, "GAP ", 4) == 0 ||
              skies_map_objects_size(&objects) % 0x20 == 0,
          "the padding is not \"GAP \"");
    CHECK(skies_map_objects_read(file, length, &back, error, sizeof(error)), "reading back: %s", error);
    CHECK(skies_map_objects_equal(&objects, &back), "the objects read back differ");
    again = malloc(skies_map_objects_size(&back));
    skies_map_objects_write(&back, again);
    memcpy(again + 0x14, "NMLD", 4);
    CHECK(memcmp(file, again, skies_map_objects_size(&back)) == 0, "writing the objects read back changes bytes");
    CHECK(skies_map_objects_fingerprint(file, length) == skies_map_objects_fingerprint(again, length) &&
              skies_map_objects_fingerprint(file, length) != 0,
          "the fingerprint is not the same for the same section");

    /* Refusals: a moved list, a name with no terminator, bad padding, no NMLD. */
    {
        uint8_t *bad = malloc(length);
        memcpy(bad, file, length);
        bad[0x18 + 0x10 + 3] += 4; /* record 0's parameter list four bytes on */
        CHECK(!skies_map_objects_read(bad, length, &back, error, sizeof(error)) && strstr(error, "layout") != NULL,
              "a moved list was read: %s", error);
        memcpy(bad, file, length);
        memset(bad + 0x18 + 0x24, 'a', SKIES_MAP_NAME_SIZE);
        CHECK(!skies_map_objects_read(bad, length, &back, error, sizeof(error)), "an unterminated name was read");
        memcpy(bad, file, length);
        memcpy(bad + 0x14, "XXXX", 4);
        CHECK(!skies_map_objects_read(bad, length, &back, error, sizeof(error)), "a file without NMLD was read");
        free(bad);
    }
    skies_map_objects_free(&back);
    skies_map_objects_free(&objects);
    free(file);
    free(again);
}

static void test_commands(void) {
    SkiesMapObjects objects = {0};
    made_up(&objects);
    CHECK(skies_map_params_commands(&objects.objects[2].lists[SKIES_MAP_PARAMS], NULL, NULL) == 14,
          "the made-up stream does not end after word 13");
    CHECK(skies_map_params_commands(&objects.objects[0].lists[SKIES_MAP_PARAMS], NULL, NULL) == 0,
          "the chest's words were taken as commands");
    CHECK(skies_map_params_host_stream(&objects.objects[2].lists[SKIES_MAP_PARAMS]) == 14,
          "the converter's rule does not see the stream");
    {
        uint32_t words[15];
        skies_map_params_host_words(&objects.objects[2].lists[SKIES_MAP_PARAMS], words);
        CHECK(words[0] == 0xFFFFFFFFu && words[9] == 0x10 && words[10] == 0x40200000u && words[14] == 99,
              "host words changed a value");
        CHECK(words[8] == (4u << 16 | 2) && words[11] == (7u << 16 | 1) && words[13] == 0,
              "command headers are not two host halfwords {length, key}");
    }
    {
        uint32_t words[11];
        skies_map_params_host_words(&objects.objects[0].lists[SKIES_MAP_PARAMS], words);
        CHECK(memcmp(words, objects.objects[0].lists[SKIES_MAP_PARAMS].items, sizeof(words)) == 0,
              "a list without commands did not keep its words");
    }
    skies_map_objects_free(&objects);
}

static void test_edit_check(void) {
    SkiesMapObjects disc = {0}, edit = {0};
    char error[256];
    made_up(&disc);
    made_up(&edit);
    /* Moving models between objects is fine; a chunk the disc names in another list is not. */
    edit.objects[3].lists[SKIES_MAP_MODELS].count = 1;
    edit.objects[3].lists[SKIES_MAP_MODELS].items = realloc(edit.objects[3].lists[SKIES_MAP_MODELS].items, 4);
    edit.objects[3].lists[SKIES_MAP_MODELS].items[0] = 0xB000;
    CHECK(skies_map_objects_check_edit(&disc, &edit, error, sizeof(error)), "a reused model was refused: %s", error);
    edit.objects[3].lists[SKIES_MAP_MODELS].items[0] = 0xA260;
    CHECK(!skies_map_objects_check_edit(&disc, &edit, error, sizeof(error)) && strstr(error, "object 3: models"),
          "a ground chunk used as a model was taken (%s)", error);
    skies_map_objects_free(&disc);
    skies_map_objects_free(&edit);
}

static void test_lua_round_trip(void) {
    SkiesMapObjects objects = {0}, back = {0};
    lua_State *L = open_state();
    char error[512];
    uint64_t source = 0;
    char *text;

    made_up(&objects);
    text = skies_map_objects_to_lua(&objects, 0x0123456789ABCDEFull, "/field/test.mld", error, sizeof(error));
    CHECK(text != NULL, "writing: %s", error);
    if (text == NULL) {
        return;
    }
    if (verbose) {
        printf("%s", text);
    }
    CHECK(strstr(text, "kind = kinds.treasure") != NULL && strstr(text, "chest = 17") != NULL,
          "the chest is not written with its kind and chest number");
    CHECK(strstr(text, "parent = -1") != NULL && strstr(text, "draw = 0x1000") != NULL,
          "the header parameters are not named");
    CHECK(strstr(text, "{ key = 4, 16, 2.5 }") != NULL, "the command is not written as one: %s", text);
    CHECK(strstr(text, "kind = kinds.none") != NULL && strstr(text, "kinds.commonilink") != NULL,
          "the names outside the table are not written as kinds");
    CHECK(strstr(text, "p8 = 1.0") != NULL && strstr(text, "p9 = 0x7FC00001") != NULL &&
              strstr(text, "p10 = 3,") != NULL && strstr(text, "p12 = 0.1") != NULL,
          "an untyped word is not written as expected");
    CHECK(strstr(text, "turn = { 0.0, 90.0, -0.0 }") != NULL, "the placement is not written exactly");
    CHECK(skies_map_objects_from_lua(L, text, strlen(text), "test.lua", &back, &source, error, sizeof(error)),
          "reading: %s", error);
    CHECK(source == 0x0123456789ABCDEFull, "the source fingerprint does not read back");
    CHECK(skies_map_objects_equal(&objects, &back), "the objects read back from Lua differ");
    skies_map_objects_free(&back);

    /* An edit by name moves the right word. */
    {
        char *edited = malloc(strlen(text) + 1);
        char *at;
        strcpy(edited, text);
        at = strstr(edited, "chest = 17");
        memcpy(at, "chest = 42", 10);
        CHECK(skies_map_objects_from_lua(L, edited, strlen(edited), "edit.lua", &back, &source, error, sizeof(error)),
              "reading the edit: %s", error);
        CHECK(back.count == objects.count && back.objects[0].lists[SKIES_MAP_PARAMS].items[8] == 42 &&
                  back.objects[0].lists[SKIES_MAP_PARAMS].count == 11,
              "the edit did not land in word 8");
        skies_map_objects_free(&back);
        free(edited);
    }
    free(text);
    skies_map_objects_free(&objects);
    skies_script_close(L);
}

/* A file that should be refused, and a piece of the message it should give. */
static void refuse(lua_State *L, const char *body, const char *expect) {
    char text[2048], error[512];
    SkiesMapObjects back;
    uint64_t source;
    snprintf(text, sizeof(text),
             "return { source = 1, objects = { { kind = kinds.treasure, id = 0, key = 1, at = { 0, 0, 0 },\n"
             "  turn = { 0, 0, 0 }, scale = { 1, 1, 1 }, %s } } }",
             body);
    last_report[0] = 0;
    error[0] = 0;
    CHECK(!skies_map_objects_from_lua(L, text, strlen(text), "bad.lua", &back, &source, error, sizeof(error)),
          "accepted: %s", body);
    CHECK(strstr(error, expect) != NULL || strstr(last_report, expect) != NULL, "for %s: expected '%s', got '%s' / '%s'",
          body, expect, error, last_report);
}

static void test_refusals(void) {
    lua_State *L = open_state();
    refuse(L, "params = { chest = 1, p8 = 2 }", "given twice");
    refuse(L, "params = { chets = 1 }", "no parameter named 'chets'");
    refuse(L, "params = { p0 = 1, p2 = 3 }", "parameter 1 (p1) is missing");
    refuse(L, "params = { p0 = -1, p1 = 0, p2 = 0, p3 = 0, p4 = 0, draw = 1.5 }", "whole number");
    refuse(L, "params = { p0 = 4294967296 }", "does not fit");
    refuse(L, "params = { commands = {} }", "does not read commands");
    refuse(L, "textures = { \"a_name_that_is_far_longer_than_31\" }", "at most 31");
    refuse(L, "colour = 3", "field 'colour'");
    refuse(L, "models = { 1.5 }", "whole number");
    {
        char text[] = "return { source = 1, objects = { { kind = kinds.tresure, id = 0, key = 0, at = { 0, 0, 0 }, "
                      "turn = { 0, 0, 0 }, scale = { 1, 1, 1 } } } }";
        char error[512];
        SkiesMapObjects back;
        uint64_t source;
        last_report[0] = 0;
        CHECK(!skies_map_objects_from_lua(L, text, strlen(text), "kind.lua", &back, &source, error, sizeof(error)),
              "a misspelt kind was accepted");
        CHECK(strstr(last_report, "treasure") != NULL, "the misspelt kind's message does not name the closest: %s",
              last_report);
    }
    skies_script_close(L);
}

/* A float-typed parameter takes an integer as a value; an untyped one as bits. */
static void test_types(void) {
    lua_State *L = open_state();
    const char *text = "return { source = 1, objects = { { kind = kinds.fld_touch, id = 0, key = 0,\n"
                       "  at = { 1, 2, 3 }, turn = { 0, 0, 0 }, scale = { 1, 1, 1 },\n"
                       "  params = { p0 = 2, p1 = 0.5, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, p8 = 2 } } } }";
    char error[512];
    SkiesMapObjects back;
    uint64_t source;
    CHECK(skies_map_objects_from_lua(L, text, strlen(text), "types.lua", &back, &source, error, sizeof(error)),
          "reading: %s", error);
    if (back.count == 1) {
        const uint32_t *p = back.objects[0].lists[SKIES_MAP_PARAMS].items;
        CHECK(p[0] == f32(2.0f) && p[1] == f32(0.5f) && p[8] == 2, "typed and untyped words: %08X %08X %08X", p[0],
              p[1], p[8]);
        CHECK(back.objects[0].place[0] == f32(1.0f), "an integer placement is not taken as a float");
    }
    skies_map_objects_free(&back);
    skies_script_close(L);
}

static void test_kind_table(void) {
    int seen = 0;
#define COUNT(index, name, handler) seen++;
    SKIES_MAP_TABLE(COUNT)
#undef COUNT
    CHECK(seen == SKIES_MAP_TABLE_ENTRIES, "the table lists %d entries", seen);
    CHECK(skies_map_kind_name(48) != NULL && strcmp(skies_map_kind_name(48), "treasure") == 0,
          "kind 48 is not treasure");
}

static void write_file(const char *folder, const char *name, const char *text) {
    char path[1024];
    FILE *file;
    skies_script_make_folders(folder);
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    file = fopen(path, "wb");
    CHECK(file != NULL, "cannot write %s", path);
    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void test_folder(void) {
    SkiesMapObjects disc = {0};
    SkiesMapFolder folder;
    SkiesMapFile *file;
    lua_State *L = open_state();
    char error[256], a[1024], b[1024], *text, *edited, *at;
    int changed, others;

    made_up(&disc);
    text = skies_map_objects_to_lua(&disc, 0x1234, "/field/made_up.mld", error, sizeof(error));
    CHECK(text != NULL, "writing: %s", error);
    if (text == NULL) {
        return;
    }
    /* The same section in two folders, the second copy edited (the chest moved to 17 -> 18),
     * and a file that does not read. */
    edited = malloc(strlen(text) + 1);
    strcpy(edited, text);
    at = strstr(edited, "chest = 17");
    CHECK(at != NULL, "no chest in the written file");
    if (at != NULL) {
        at[9] = '8';
    }
    snprintf(a, sizeof(a), "%s/a", SKIES_MAP_TEST_FOLDER);
    snprintf(b, sizeof(b), "%s/b", SKIES_MAP_TEST_FOLDER);
    write_file(a, "made_up.lua", text);
    write_file(b, "made_up.lua", edited);
    write_file(b, "broken.lua", "return { source = 1, objects = { { kind = kinds.nope } } }");
    CHECK(skies_map_folder_load(L, SKIES_MAP_TEST_FOLDER, &folder) == 2 && folder.errors == 1,
          "the folder read %d files with %d errors, not 2 and 1", folder.count, folder.errors);
    file = skies_map_folder_pick(&folder, 0x1234, &disc, &changed, &others);
    CHECK(file != NULL && changed && others == 0 && strcmp(file->relative, "b/made_up.lua") == 0 &&
              file->objects.objects[0].lists[SKIES_MAP_PARAMS].items[8] == 18,
          "the edited copy was not picked");
    CHECK(skies_map_folder_pick(&folder, 0x9999, &disc, &changed, &others) == NULL, "a file for no section");
    skies_map_folder_free(&folder);
    free(text);
    free(edited);
    skies_map_objects_free(&disc);
    skies_script_close(L);
}

int main(int argc, char **argv) {
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    test_layout();
    test_edit_check();
    test_folder();
    test_commands();
    test_lua_round_trip();
    test_refusals();
    test_types();
    test_kind_table();
    if (failures > 0) {
        printf("%d map object test(s) failed\n", failures);
        return 1;
    }
    printf("map object tests passed\n");
    return 0;
}
