/* Synthetic field and room records only. */
#include "treasure.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #condition); ++failures; \
} } while (0)

static void maps(void) {
    CHECK(treasure_file("a001b.mld", "a001b"));
    CHECK(treasure_file("a001bz.mld", "a001b"));
    CHECK(!treasure_file("a001c.mld", "a001b"));
    CHECK(!treasure_file("a001bb1.mld", "a001b"));
    CHECK(!treasure_file("a001b.ect", "a001b"));
    CHECK(!treasure_file("a001b", "a001b"));

    TreasureField field = {0};
    uint32_t flags[0x800 / 32 + 4] = {0};
    SkiesMapObject record = {0};
    SkiesMapObjects objects = {1, &record};
    uint32_t words[9] = {0};
    SkiesMapList *params = &record.lists[SKIES_MAP_PARAMS];
    *params = (SkiesMapList){1, 9, words};
    memcpy(record.name, "door", sizeof("door"));
    CHECK(treasure_add(&field, &objects));
    CHECK(field.total == 0);
    memcpy(record.name, "treasure", sizeof("treasure"));
    uint32_t slots[] = {0, 31, 32, 64, 118, 31};
    for (unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        words[8] = slots[i];
        CHECK(treasure_add(&field, &objects));
    }
    CHECK(field.total == 5);
    CHECK(treasure_opened(&field, flags) == 0);
    flags[64] = 0x80000003u; /* two here, one elsewhere */
    CHECK(treasure_opened(&field, flags) == 2);
    memset(flags, 0xff, sizeof(flags));
    CHECK(treasure_opened(&field, flags) == 5);
    memset(flags, 0, sizeof(flags)); /* an earlier save */
    CHECK(treasure_opened(&field, flags) == 0);

    words[8] = 119;
    CHECK(!treasure_add(&field, &objects));
    words[8] = UINT32_MAX;
    CHECK(!treasure_add(&field, &objects));
    words[8] = 0;
    params->count = 8;
    CHECK(!treasure_add(&field, &objects));
    params->count = 9;
    params->items = NULL;
    CHECK(!treasure_add(&field, &objects));
}

static void display(void) {
    TreasureMode mode = TREASURE_ALWAYS;
    TreasureNotice n = {0};
    CHECK(treasure_mode(NULL, &mode) && mode == TREASURE_OFF);
    CHECK(!treasure_mode("invalid", &mode) && mode == TREASURE_OFF);
    CHECK(!treasure_mode("", &mode));
    CHECK(treasure_opacity(&n, mode, TREASURE_PAUSED, 1, 1, 2, 0) == 0);
    CHECK(treasure_mode("menu", &mode) && mode == TREASURE_MENU);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 1, 1, 2, 1) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_PAUSED, 1, 1, 2, 2) == 1);
    CHECK(treasure_mode("always", &mode) && mode == TREASURE_ALWAYS);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 1, 2, 2, 3) == 1);
    CHECK(treasure_opacity(&n, mode, TREASURE_HIDDEN, 1, 2, 2, 4) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_PAUSED, 2, 0, 0, 5) == 0);
    CHECK(treasure_mode("brief", &mode) && mode == TREASURE_BRIEF);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 100) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 200) == 0.5f);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 300) == 1);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 3950) == 0.5f);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 4100) == 0);
    /* A full inventory leaves the flag clear. Closing the message shouldn't announce a pickup. */
    CHECK(treasure_opacity(&n, mode, TREASURE_HIDDEN, 3, 0, 1, 4200) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 0, 1, 5000) == 0);
    CHECK(!n.pending && n.until == 4100);
    CHECK(treasure_opacity(&n, mode, TREASURE_HIDDEN, 3, 1, 1, 5100) == 0);
    CHECK(n.pending);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 1, 1, 12000) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 1, 1, 12300) == 1);
    CHECK(treasure_opacity(&n, mode, TREASURE_WALKING, 3, 1, 1, 16000) == 0);
    CHECK(treasure_opacity(&n, mode, TREASURE_PAUSED, 3, 1, 1, 16100) == 1);
    CHECK(treasure_opacity(&n, mode, TREASURE_HIDDEN, 4, 1, 1, 17000) == 0 && n.pending);
}

int main(void) {
    maps();
    display();
    printf("Treasure tracker: %d failed\n", failures);
    return failures != 0;
}
