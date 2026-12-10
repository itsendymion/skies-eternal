/*
 * The ship-battle enemy scripts' Lua API and registry (ship_api.h).
 */

#include "ship_api.h"

#include "script_api_generated.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <string.h>

#define REGISTRY_SHIPS "skies.ships"
#define REGISTRY_FILE "skies.current_file"
#define REGISTRY_OVERRIDE "skies.override" /* true while a mod's files load: they replace */
#define REGISTRY_OBJECTS "skies.ship_objects"
#define PLAY_TYPE "skies.play"
#define RULE_TYPE "skies.rule"

/* The backend answering the running script's questions; NULL outside a decision. */
static const SkiesShipBackend *current;
static char stopped_marker;

static int has_type(lua_State *L, int index, const char *type) {
    int same = 0;
    if (lua_getmetatable(L, index)) {
        luaL_getmetatable(L, type);
        same = lua_rawequal(L, -1, -2);
        lua_pop(L, 2);
    }
    return same;
}

static short checked_short(lua_State *L, int index, const char *what) {
    lua_Integer value;
    if (!lua_isinteger(L, index)) {
        luaL_error(L, "%s must be a whole number, not %s", what, luaL_typename(L, index));
    }
    value = lua_tointeger(L, index);
    if (value < -32768 || value > 32767) {
        luaL_error(L, "%s %d does not fit the rule file (-32768 to 32767)", what, (int)value);
    }
    return (short)value;
}

/* --------------------------------------------------------------------------- */
/* Plays */

static void push_play(lua_State *L, const short play[4]) {
    lua_createtable(L, 4, 0);
    for (int k = 0; k < 4; k++) {
        lua_pushinteger(L, play[k]);
        lua_rawseti(L, -2, k + 1);
    }
    luaL_setmetatable(L, PLAY_TYPE);
}

static void read_play(lua_State *L, int index, short play[4]) {
    index = lua_absindex(L, index);
    for (int k = 0; k < 4; k++) {
        lua_rawgeti(L, index, k + 1);
        play[k] = (short)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
}

/* cannon(unit [, extras]), magic(spell [, extras]), focus([extras]), guard([extras]),
 * nothing([extras]); upvalue 1 is the entry of skies_ship_plays. */
static int make_play(lua_State *L) {
    const SkiesShipPlay *entry = &skies_ship_plays[lua_tointeger(L, lua_upvalueindex(1))];
    short play[4] = {entry->kind, entry->unit, entry->skill, entry->lands_in};
    int extras = 1;

    if (entry->first > 0) {
        luaL_argcheck(L, !lua_isnoneornil(L, 1), 1, entry->first == 1 ? "a weapon unit" : "a spell");
        play[entry->first] = checked_short(L, 1, entry->first == 1 ? "the weapon unit" : "the spell");
        extras = 2;
    }
    if (lua_gettop(L) > extras) {
        return luaL_error(L, "%s takes %s", entry->name,
                          entry->first > 0 ? "its first field and a table of the others" : "a table of its fields");
    }
    if (!lua_isnoneornil(L, extras)) {
        static const char *const fields[] = {"kind", "unit", "skill", "lands_in"};
        luaL_checktype(L, extras, LUA_TTABLE);
        lua_pushnil(L);
        while (lua_next(L, extras) != 0) {
            int field = -1;
            if (lua_type(L, -2) == LUA_TSTRING) {
                for (int k = 0; k < 4; k++) {
                    if (strcmp(lua_tostring(L, -2), fields[k]) == 0) {
                        field = k;
                    }
                }
            }
            if (field < 0 || field == entry->first || (field == 0 && entry->kind != -1)) {
                return luaL_error(L, "%s: no field '%s' here (it takes %s)", entry->name,
                                  lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "?",
                                  entry->kind == -1 ? "kind, unit, skill and lands_in"
                                  : entry->first == 1 ? "skill and lands_in"
                                  : entry->first == 2 ? "unit and lands_in"
                                                      : "unit, skill and lands_in");
            }
            play[field] = checked_short(L, -1, fields[field]);
            lua_pop(L, 1);
        }
    }
    if (entry->kind == -1 && play[0] >= 0 && play[0] <= 3) {
        return luaL_error(L, "nothing({ kind = %d }) is a play the API names; write it as that play", play[0]);
    }
    push_play(L, play);
    return 1;
}

static int play_tostring(lua_State *L) {
    lua_pushfstring(L, "play {%d, %d, %d, %d}", (int)(lua_rawgeti(L, 1, 1), lua_tointeger(L, -1)),
                    (int)(lua_rawgeti(L, 1, 2), lua_tointeger(L, -1)), (int)(lua_rawgeti(L, 1, 3), lua_tointeger(L, -1)),
                    (int)(lua_rawgeti(L, 1, 4), lua_tointeger(L, -1)));
    return 1;
}

/* rule(test, value, pass, fail): a disc rule as it is. */
static int make_rule(lua_State *L) {
    short test = checked_short(L, 1, "the test");
    short value = checked_short(L, 2, "the value");
    if (!has_type(L, 3, PLAY_TYPE) || !has_type(L, 4, PLAY_TYPE)) {
        return luaL_error(L, "rule(test, value, pass, fail): pass and fail are plays");
    }
    if (test == -2) {
        return luaL_error(L, "rule: test -2 is the file's end marker");
    }
    lua_createtable(L, 0, 4);
    lua_pushinteger(L, test);
    lua_setfield(L, -2, "test");
    lua_pushinteger(L, value);
    lua_setfield(L, -2, "value");
    lua_pushvalue(L, 3);
    lua_setfield(L, -2, "pass");
    lua_pushvalue(L, 4);
    lua_setfield(L, -2, "fail");
    luaL_setmetatable(L, RULE_TYPE);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Questions */

static int ask_backend(lua_State *L, int test, int value) {
    int answer;
    if (current == NULL) {
        return luaL_error(L, "a question can only be asked while the enemy ship plays (inside a round's function)");
    }
    answer = current->ask(current->context, test, value);
    if (answer < 0) {
        lua_pushlightuserdata(L, &stopped_marker);
        return lua_error(L);
    }
    return answer;
}

/* upvalue 1: the entry of skies_ship_tests */
static int question(lua_State *L) {
    const SkiesShipTest *entry = &skies_ship_tests[lua_tointeger(L, lua_upvalueindex(1))];
    int value = 0;
    if (entry->arg == SKIES_SHIP_ARG_NONE) {
        if (lua_gettop(L) != 0) {
            return luaL_error(L, "%s takes no argument", entry->lua);
        }
    } else {
        if (lua_gettop(L) != 1) {
            return luaL_error(L, "%s takes one argument", entry->lua);
        }
        value = checked_short(L, 1, entry->arg == SKIES_SHIP_ARG_KIND ? "the play kind" : "the value");
    }
    lua_pushboolean(L, ask_backend(L, entry->test, value));
    return 1;
}

static const char *const object_names[] = {"", "self", "party", "battle"};

static void push_object(lua_State *L, int object) {
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_OBJECTS);
    if (lua_rawgeti(L, -1, object) == LUA_TNIL) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, object);
    }
    lua_remove(L, -2);
}

/* --------------------------------------------------------------------------- */
/* ship_ai { source = { program = F }, turns = { ... } } */

static int entry_ok(lua_State *L, int index) {
    return has_type(L, index, PLAY_TYPE) || has_type(L, index, RULE_TYPE) || lua_isfunction(L, index);
}

static int ship_ai(lua_State *L) {
    lua_Integer program;
    lua_Integer turns;
    int exists, overriding;

    luaL_checktype(L, 1, LUA_TTABLE);
    if (lua_getfield(L, 1, "source") != LUA_TTABLE) {
        return luaL_error(L, "ship_ai: needs source = { program = <fingerprint> }");
    }
    lua_getfield(L, -1, "program");
    if (!lua_isinteger(L, -1)) {
        return luaL_error(L, "ship_ai: source.program is the rule file's fingerprint, an integer");
    }
    program = lua_tointeger(L, -1);
    lua_pop(L, 2);
    if (lua_getfield(L, 1, "turns") != LUA_TTABLE) {
        return luaL_error(L, "ship_ai: needs turns = { { round 1, round 2, round 3, round 4 }, ... }");
    }
    turns = luaL_len(L, -1);
    for (lua_Integer t = 1; t <= turns; t++) {
        lua_Integer rounds;
        if (lua_rawgeti(L, -1, t) != LUA_TTABLE) {
            return luaL_error(L, "ship_ai: turn %d is not a table of rounds", (int)t);
        }
        rounds = luaL_len(L, -1);
        if (rounds < 1 || rounds > SKIES_SHIP_ROUNDS) {
            return luaL_error(L, "ship_ai: turn %d has %d rounds (1 to 4)", (int)t, (int)rounds);
        }
        for (lua_Integer r = 1; r <= rounds; r++) {
            lua_rawgeti(L, -1, r);
            if (!entry_ok(L, -1)) {
                return luaL_error(L, "ship_ai: turn %d, round %d is %s, not a play, a rule or a function", (int)t,
                                  (int)r, luaL_typename(L, -1));
            }
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    exists = lua_rawgeti(L, -1, program) != LUA_TNIL;
    lua_pop(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE);
    overriding = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (exists && !overriding) {
        /* Another file with the same rules registered first; the first one stands (a
         * mod's replaces it). */
        lua_pop(L, 2);
        return 0;
    }
    lua_createtable(L, 0, 2);
    lua_pushvalue(L, -3);
    lua_setfield(L, -2, "turns");
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    lua_setfield(L, -2, "name");
    lua_rawseti(L, -2, program);
    lua_pop(L, 2);
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Installing and loading */

void skies_ship_api_install(lua_State *L) {
    static const SkiesScriptConstant plays[] = {{"cannon", 0}, {"magic", 1}, {"focus", 2}, {"guard", 3}};

    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_OBJECTS);
    luaL_newmetatable(L, PLAY_TYPE);
    lua_pushcfunction(L, play_tostring);
    lua_setfield(L, -2, "__tostring");
    lua_pop(L, 1);
    luaL_newmetatable(L, RULE_TYPE);
    lua_pop(L, 1);
    skies_script_set_constants(L, "plays", plays, 4);

    for (int i = 0; i < SKIES_SHIP_PLAY_COUNT; i++) {
        lua_pushinteger(L, i);
        lua_pushcclosure(L, make_play, 1);
        lua_setglobal(L, skies_ship_plays[i].name);
    }
    for (int i = 0; i < SKIES_SHIP_TEST_COUNT; i++) {
        const SkiesShipTest *entry = &skies_ship_tests[i];
        if (entry->object == SKIES_SHIP_GLOBAL) {
            lua_pushglobaltable(L);
        } else {
            push_object(L, entry->object);
        }
        lua_pushinteger(L, i);
        lua_pushcclosure(L, question, 1);
        lua_setfield(L, -2, entry->method);
        lua_pop(L, 1);
    }
    lua_pushcfunction(L, make_rule);
    lua_setglobal(L, "rule");
    lua_pushcfunction(L, ship_ai);
    lua_setglobal(L, "ship_ai");
}

typedef struct LoadContext {
    lua_State *L;
    int files;
    int providers;      /* stack index of { relative path = mod number } (with mods), or 0 */
    int mod;            /* the mod being loaded (from 1), or 0 for retail */
    const char *prefix; /* "mods/<name>/" for messages, or "" */
} LoadContext;

static void load_one(void *context, const char *path, const char *relative) {
    LoadContext *load = context;
    char name[700];
    if (load->providers != 0) {
        /* A retail file that mods also have: the last mod's copy loads, and only it. A
         * mod's file no retail file shares a path with always loads. */
        lua_getfield(load->L, load->providers, relative);
        int provider = lua_isinteger(load->L, -1) ? (int)lua_tointeger(load->L, -1) : -1;
        lua_pop(load->L, 1);
        if (provider >= 0 && provider != load->mod) {
            return;
        }
    }
    snprintf(name, sizeof(name), "%sships/%s", load->prefix, relative);
    lua_pushstring(load->L, name);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    lua_pushboolean(load->L, load->mod != 0);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE);
    if (skies_script_run_file(load->L, path, name)) {
        load->files++;
    }
    lua_pushboolean(load->L, 0);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE);
}

typedef struct ProviderContext {
    lua_State *L;
    int providers, mod;
} ProviderContext;

static void note_provider(void *context, const char *path, const char *relative) {
    ProviderContext *note = context;
    (void)path;
    /* Only paths a retail file has (seeded 0 by seed_retail). */
    if (lua_getfield(note->L, note->providers, relative) == LUA_TNUMBER) {
        lua_pushinteger(note->L, note->mod);
        lua_setfield(note->L, note->providers, relative);
    }
    lua_pop(note->L, 1);
}

static void seed_retail(void *context, const char *path, const char *relative) {
    ProviderContext *note = context;
    (void)path;
    lua_pushinteger(note->L, 0);
    lua_setfield(note->L, note->providers, relative);
}

int skies_ship_scripts_load_with_mods(lua_State *L, const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    char retail[1100], folder[1200], prefix[96];
    int count = skies_script_mods(dir, mods, SKIES_SCRIPT_MODS_MAX), base = lua_gettop(L), ships = 0;
    LoadContext load = {L, 0, 0, 0, ""};

    snprintf(retail, sizeof(retail), "%s/retail", dir);
    snprintf(folder, sizeof(folder), "%s/names/spells.lua", retail);
    FILE *probe = fopen(folder, "rb");
    if (probe != NULL) {
        fclose(probe);
        skies_script_load_constants(L, "spells", folder, "names/spells.lua");
    }
    lua_newtable(L);
    load.providers = lua_gettop(L);
    {
        ProviderContext seed = {L, load.providers, 0};
        snprintf(folder, sizeof(folder), "%s/ships", retail);
        skies_script_list_files(folder, ".lua", seed_retail, &seed);
    }
    for (int m = 0; m < count; m++) {
        ProviderContext note = {L, load.providers, m + 1};
        snprintf(folder, sizeof(folder), "%s/mods/%s/ships", dir, mods[m]);
        skies_script_list_files(folder, ".lua", note_provider, &note);
    }
    snprintf(folder, sizeof(folder), "%s/ships", retail);
    skies_script_list_files(folder, ".lua", load_one, &load);
    for (int m = 0; m < count; m++) {
        snprintf(folder, sizeof(folder), "%s/mods/%s/ships", dir, mods[m]);
        snprintf(prefix, sizeof(prefix), "mods/%s/", mods[m]);
        load.mod = m + 1;
        load.prefix = prefix;
        skies_script_list_files(folder, ".lua", load_one, &load);
    }
    lua_settop(L, base);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        lua_pop(L, 1);
        ships++;
    }
    lua_pop(L, 1);
    skies_script_report(SKIES_SCRIPT_INFO, "%d ship script files from %s%s: %d rule files", load.files, retail,
                        count ? " and its mods" : "", ships);
    return ships;
}

int skies_ship_scripts_load(lua_State *L, const char *root) {
    LoadContext load = {L, 0, 0, 0, ""};
    char path[1200];
    int ships = 0;
    FILE *probe;

    snprintf(path, sizeof(path), "%s/names/spells.lua", root);
    probe = fopen(path, "rb");
    if (probe != NULL) {
        fclose(probe);
        skies_script_load_constants(L, "spells", path, "names/spells.lua");
    }
    snprintf(path, sizeof(path), "%s/ships", root);
    if (!skies_script_list_files(path, ".lua", load_one, &load)) {
        return 0;
    }
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        lua_pop(L, 1);
        ships++;
    }
    lua_pop(L, 1);
    skies_script_report(SKIES_SCRIPT_INFO, "%d ship script files from %s: %d rule files", load.files, path, ships);
    return ships;
}

int skies_ship_ai_has(lua_State *L, uint64_t fingerprint) {
    int found;
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    found = lua_rawgeti(L, -1, (lua_Integer)fingerprint) != LUA_TNIL;
    lua_pop(L, 2);
    return found;
}

/* --------------------------------------------------------------------------- */
/* Deciding */

/* Pushes the entry for (turn, round) and its file's name; returns 0 (nothing pushed) when
 * there is none. */
static int push_entry(lua_State *L, uint64_t fingerprint, int turn, int round, const char **name) {
    int top = lua_gettop(L);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    if (lua_rawgeti(L, -1, (lua_Integer)fingerprint) != LUA_TTABLE) {
        lua_settop(L, top);
        return 0;
    }
    lua_getfield(L, -1, "name");
    *name = lua_tostring(L, -1) ? lua_tostring(L, -1) : "a ship script"; /* the registry keeps it alive */
    lua_pop(L, 1);
    lua_getfield(L, -1, "turns");
    if (lua_rawgeti(L, -1, turn + 1) != LUA_TTABLE || lua_rawgeti(L, -1, round + 1) == LUA_TNIL) {
        lua_settop(L, top);
        return 0;
    }
    lua_replace(L, top + 1);
    lua_settop(L, top + 1);
    return 1;
}

/* Runs the entry on top (popped) with `backend`; DECIDED with the play, or FAILED. */
static int run_entry(lua_State *L, const SkiesShipBackend *backend, const char *name, int turn, int round,
                     short play[4], char *error, size_t error_size) {
    int top = lua_gettop(L) - 1;
    int answer;

    if (has_type(L, -1, PLAY_TYPE)) {
        read_play(L, -1, play);
        lua_settop(L, top);
        return SKIES_SHIP_DECIDED;
    }
    if (has_type(L, -1, RULE_TYPE)) {
        lua_getfield(L, -1, "test");
        lua_getfield(L, -2, "value");
        int test = (int)lua_tointeger(L, -2), value = (int)lua_tointeger(L, -1);
        lua_pop(L, 2);
        answer = test == -1 ? 1 : backend->ask(backend->context, test, value);
        if (answer < 0) {
            snprintf(error, error_size, "%s, turn %d, round %d: stopped", name, turn + 1, round + 1);
            lua_settop(L, top);
            return SKIES_SHIP_FAILED;
        }
        lua_getfield(L, -1, answer ? "pass" : "fail");
        read_play(L, -1, play);
        lua_settop(L, top);
        return SKIES_SHIP_DECIDED;
    }
    for (int object = SKIES_SHIP_SELF; object <= SKIES_SHIP_BATTLE; object++) {
        push_object(L, object);
    }
    current = backend;
    if (!skies_script_call(L, 3, 1)) {
        current = NULL;
        if (lua_touserdata(L, -1) == &stopped_marker) {
            snprintf(error, error_size, "%s, turn %d, round %d: stopped", name, turn + 1, round + 1);
        } else {
            snprintf(error, error_size, "%s, turn %d, round %d: %s", name, turn + 1, round + 1,
                     lua_tostring(L, -1) ? lua_tostring(L, -1) : "an error");
        }
        lua_settop(L, top);
        return SKIES_SHIP_FAILED;
    }
    current = NULL;
    if (!has_type(L, -1, PLAY_TYPE)) {
        snprintf(error, error_size,
                 "%s, turn %d, round %d: the function returned %s, not a play (cannon, magic, focus, guard or nothing)",
                 name, turn + 1, round + 1, luaL_typename(L, -1));
        lua_settop(L, top);
        return SKIES_SHIP_FAILED;
    }
    read_play(L, -1, play);
    lua_settop(L, top);
    return SKIES_SHIP_DECIDED;
}

int skies_ship_ai_decide(lua_State *L, uint64_t fingerprint, int turn, int round, const SkiesShipBackend *backend,
                         short play[4], char *error, size_t error_size) {
    const char *name = NULL;
    if (turn < 0 || round < 0 || round >= SKIES_SHIP_ROUNDS || !push_entry(L, fingerprint, turn, round, &name)) {
        return SKIES_SHIP_NONE;
    }
    return run_entry(L, backend, name, turn, round, play, error, error_size);
}

/* --------------------------------------------------------------------------- */
/* Back to rules */

typedef struct Recorder {
    int answer;
    int asked;
    int test, value;
} Recorder;

static int record(void *context, int test, int value) {
    Recorder *recorder = context;
    if (recorder->asked++ > 0) {
        return -1; /* a second question: not a rule */
    }
    recorder->test = test;
    recorder->value = value;
    return recorder->answer;
}

int skies_ship_rules_from_lua(lua_State *L, uint64_t fingerprint, SkiesShipRule *rules, int max, char *error,
                              size_t error_size) {
    int count = 0;
    lua_Integer turns;

    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_SHIPS);
    if (lua_rawgeti(L, -1, (lua_Integer)fingerprint) != LUA_TTABLE) {
        lua_pop(L, 2);
        snprintf(error, error_size, "no ship script for %016llx", (unsigned long long)fingerprint);
        return -1;
    }
    lua_getfield(L, -1, "turns");
    turns = luaL_len(L, -1);
    lua_pop(L, 3);
    for (int t = 0; t < turns; t++) {
        for (int r = 0; r < SKIES_SHIP_ROUNDS; r++) {
            const char *name = NULL;
            SkiesShipRule *rule = &rules[count];
            short play[4];
            if (!push_entry(L, fingerprint, t, r, &name)) {
                if (t + 1 < turns) {
                    snprintf(error, error_size, "turn %d has fewer than four rounds and is not the last", t + 1);
                    return -1;
                }
                break;
            }
            if (count >= max) {
                lua_pop(L, 1);
                snprintf(error, error_size, "more than %d rules", max);
                return -1;
            }
            if (has_type(L, -1, PLAY_TYPE)) {
                read_play(L, -1, play);
                lua_pop(L, 1);
                *rule = (SkiesShipRule){-1, 0, {play[0], play[1], play[2], play[3]}, {play[0], play[1], play[2], play[3]}};
            } else if (has_type(L, -1, RULE_TYPE)) {
                lua_getfield(L, -1, "test");
                lua_getfield(L, -2, "value");
                rule->test = (short)lua_tointeger(L, -2);
                rule->value = (short)lua_tointeger(L, -1);
                lua_pop(L, 2);
                lua_getfield(L, -1, "pass");
                read_play(L, -1, rule->pass);
                lua_pop(L, 1);
                lua_getfield(L, -1, "fail");
                read_play(L, -1, rule->fail);
                lua_pop(L, 2);
            } else {
                Recorder yes = {1, 0, 0, 0}, no = {0, 0, 0, 0};
                SkiesShipBackend backend = {record, &yes};
                lua_pushvalue(L, -1);
                if (run_entry(L, &backend, name, t, r, rule->pass, error, error_size) != SKIES_SHIP_DECIDED ||
                    yes.asked != 1) {
                    lua_pop(L, 1);
                    if (yes.asked != 1) {
                        snprintf(error, error_size, "%s, turn %d, round %d: asks %d questions when the first passes; a rule asks one",
                                 name, t + 1, r + 1, yes.asked);
                    }
                    return -1;
                }
                backend.context = &no;
                if (run_entry(L, &backend, name, t, r, rule->fail, error, error_size) != SKIES_SHIP_DECIDED ||
                    no.asked != 1 || no.test != yes.test || no.value != yes.value) {
                    if (no.asked != 1 || no.test != yes.test || no.value != yes.value) {
                        snprintf(error, error_size,
                                 "%s, turn %d, round %d: asks another question when the first fails; a rule asks one",
                                 name, t + 1, r + 1);
                    }
                    return -1;
                }
                rule->test = (short)yes.test;
                rule->value = (short)yes.value;
            }
            count++;
        }
    }
    return count;
}
