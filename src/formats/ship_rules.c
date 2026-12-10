/*
 * The ship-battle rules as Lua (ship_rules.h; decision 0023).
 */

#include "ship_rules.h"

#include "../features/scripting/script_api_generated.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int skies_ship_rules_count(const short *rules, int max) {
    for (int i = 0; i < max; i++) {
        if (rules[i * SKIES_SHIP_RULE_VALUES] == -2) {
            return rules[i * SKIES_SHIP_RULE_VALUES + 1] == -2 ? i : -1;
        }
    }
    return -1;
}

static uint64_t fnv_halfword(uint64_t hash, short value) {
    unsigned short v = (unsigned short)value;
    hash = (hash ^ (v >> 8)) * 0x100000001B3ull;
    hash = (hash ^ (v & 0xFF)) * 0x100000001B3ull;
    return hash;
}

uint64_t skies_ship_rules_fingerprint(const SkiesShipRule *rules, int count) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (int i = 0; i < count; i++) {
        const SkiesShipRule *r = &rules[i];
        hash = fnv_halfword(hash, r->test);
        hash = fnv_halfword(hash, r->value);
        for (int k = 0; k < 4; k++) {
            hash = fnv_halfword(hash, r->pass[k]);
        }
        for (int k = 0; k < 4; k++) {
            hash = fnv_halfword(hash, r->fail[k]);
        }
    }
    hash = fnv_halfword(hash, -2);
    return fnv_halfword(hash, -2);
}

/* --------------------------------------------------------------------------- */
/* Text */

typedef struct Text {
    char *data;
    size_t length, capacity;
} Text;

static void put(Text *text, const char *format, ...) {
    va_list args;
    for (;;) {
        size_t room = text->capacity - text->length;
        int needed;
        va_start(args, format);
        needed = vsnprintf(text->data + text->length, room, format, args);
        va_end(args);
        if (needed < 0) {
            return;
        }
        if ((size_t)needed < room) {
            text->length += (size_t)needed;
            return;
        }
        text->capacity = text->capacity * 2 + (size_t)needed + 64;
        text->data = realloc(text->data, text->capacity);
    }
}

static const SkiesShipPlay *play_entry(int kind) {
    for (int i = 0; i < SKIES_SHIP_PLAY_COUNT; i++) {
        if (skies_ship_plays[i].kind == kind) {
            return &skies_ship_plays[i];
        }
    }
    return &skies_ship_plays[SKIES_SHIP_PLAY_COUNT - 1]; /* nothing(): any other kind */
}

void skies_ship_play_to_lua(const short play[4], SkiesProgramNames names, void *context, char *out, size_t size) {
    const SkiesShipPlay *entry = play_entry(play[0]);
    char first[96] = "", extras[160] = "";
    size_t n = 0;
    int is_nothing = entry->kind == -1;

    if (entry->first == 1) {
        snprintf(first, sizeof(first), "%d", play[1]);
    } else if (entry->first == 2) {
        if (names == NULL || !names(context, 1, play[2], first, sizeof(first))) {
            snprintf(first, sizeof(first), "%d", play[2]);
        }
    }
#define EXTRA(label, value) \
    n += (size_t)snprintf(extras + n, sizeof(extras) - n, "%s%s = %d", n ? ", " : "", label, (int)(value))
    if (is_nothing && play[0] != -1) {
        EXTRA("kind", play[0]);
    }
    if (entry->first != 1 && play[1] != entry->unit) {
        EXTRA("unit", play[1]);
    }
    if (entry->first != 2 && play[2] != entry->skill) {
        EXTRA("skill", play[2]);
    }
    if (play[3] != entry->lands_in) {
        EXTRA("lands_in", play[3]);
    }
#undef EXTRA
    if (extras[0] == 0) {
        snprintf(out, size, "%s(%s)", entry->name, first);
    } else if (first[0] == 0) {
        snprintf(out, size, "%s({ %s })", entry->name, extras);
    } else {
        snprintf(out, size, "%s(%s, { %s })", entry->name, first, extras);
    }
}

static int same_play(const short a[4], const short b[4]) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

static const SkiesShipTest *test_entry(int test) {
    for (int i = 0; i < SKIES_SHIP_TEST_COUNT; i++) {
        if (skies_ship_tests[i].test == test) {
            return &skies_ship_tests[i];
        }
    }
    return NULL;
}

static const char *const object_names[] = {"", "self.", "party.", "battle."};
static const char *const kind_names[] = {"plays.cannon", "plays.magic", "plays.focus", "plays.guard"};

/* The rule as one Lua entry. */
static void rule_to_lua(Text *text, const SkiesShipRule *rule, SkiesProgramNames names, void *context) {
    const SkiesShipTest *test = test_entry(rule->test);
    char pass[256], fail[256];

    skies_ship_play_to_lua(rule->pass, names, context, pass, sizeof(pass));
    skies_ship_play_to_lua(rule->fail, names, context, fail, sizeof(fail));
    if (rule->test == -1 && rule->value == 0 && same_play(rule->pass, rule->fail)) {
        put(text, "%s", pass);
        return;
    }
    if (test != NULL && (test->arg != SKIES_SHIP_ARG_NONE || rule->value == 0)) {
        char argument[32] = "";
        if (test->arg == SKIES_SHIP_ARG_VALUE) {
            snprintf(argument, sizeof(argument), "%d", rule->value);
        } else if (test->arg == SKIES_SHIP_ARG_KIND) {
            if (rule->value >= 0 && rule->value <= 3) {
                snprintf(argument, sizeof(argument), "%s", kind_names[rule->value]);
            } else {
                snprintf(argument, sizeof(argument), "%d", rule->value);
            }
        }
        put(text, "function(self, party, battle) if %s%s(%s) then return %s end return %s end",
            object_names[test->object], test->method, argument, pass, fail);
        return;
    }
    put(text, "rule(%d, %d, %s, %s)", rule->test, rule->value, pass, fail);
}

char *skies_ship_rules_to_lua(const SkiesShipRule *rules, int count, SkiesProgramNames names, void *context,
                              int indent, char *reason, size_t reason_size) {
    Text text = {NULL, 0, 0};

    if (count <= 0) {
        snprintf(reason, reason_size, "no rules before the end marker");
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        if (rules[i].test == -2) {
            snprintf(reason, reason_size, "rule %d is an end marker before the end", i);
            return NULL;
        }
    }
    text.capacity = 4096;
    text.data = malloc(text.capacity);
    text.data[0] = 0;
    put(&text, "{\n");
    for (int i = 0; i < count; i += SKIES_SHIP_ROUNDS) {
        put(&text, "%*s-- turn %d\n%*s{\n", indent + 2, "", i / SKIES_SHIP_ROUNDS + 1, indent + 2, "");
        for (int r = i; r < count && r < i + SKIES_SHIP_ROUNDS; r++) {
            put(&text, "%*s", indent + 4, "");
            rule_to_lua(&text, &rules[r], names, context);
            put(&text, ",\n");
        }
        put(&text, "%*s},\n", indent + 2, "");
    }
    put(&text, "%*s}", indent, "");
    return text.data;
}
