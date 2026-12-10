/*
 * The ship-battle enemy scripts' Lua API and registry (docs/enemy-scripts.md, decision
 * 0023; the names are config/script_api.json's ship_tests and ship_plays, listed in
 * docs/modding/ship-api.md).
 *
 * A script file (ships/<route>.lua) calls `ship_ai { source = { program = F }, turns =
 * { { round1, round2, round3, round4 }, ... } }`. `program` is the fingerprint of the
 * route's rule file (skies_ship_rules_fingerprint); the battle looks the rules up by it
 * when the enemy ship plays a round (ship_hook.c). A round is a play (cannon(3),
 * magic(spells.x), focus(), guard(), nothing()), a function(self, party, battle) that
 * returns one, or rule(test, value, pass, fail), which asks the rule's test as the disc
 * does. A question (roll_at_most(50), self.hull_at_most(30), ...) calls the backend,
 * which in the game runs the retail rule test.
 *
 * Ship scripts live in a Lua state of their own (skies_script_open, then
 * skies_ship_api_install), because guard() and magic() mean other things on foot.
 * Needs nothing from the game: tests/scripting uses it under units-only.
 */

#ifndef SKIES_SHIP_API_H
#define SKIES_SHIP_API_H

#include "../../formats/ship_rules.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/* Answers a rule test: 1 passes, 0 fails, -1 stops the script (an error). */
typedef struct SkiesShipBackend {
    int (*ask)(void *context, int test, int value);
    void *context;
} SkiesShipBackend;

/* Installs the API (and the strict table `plays`) in a state from skies_script_open. */
void skies_ship_api_install(lua_State *L);

/*
 * Loads the ship scripts of a converted folder: names/spells.lua (the constants), then
 * every .lua under ships/. A file that fails is reported and skipped. Returns the
 * number of rule files registered.
 */
int skies_ship_scripts_load(lua_State *L, const char *root);

/* The same for <dir>/retail and the ships/ folders of <dir>/mods (skies_script_mods): a
 * mod's file at a retail file's path replaces it, and its other files replace what the
 * retail files defined for the same fingerprint. */
int skies_ship_scripts_load_with_mods(lua_State *L, const char *dir);

/* Whether a script is registered for the rule file with this fingerprint. */
int skies_ship_ai_has(lua_State *L, uint64_t fingerprint);

enum {
    SKIES_SHIP_NONE = 0,    /* no script, or none for this turn and round: the disc decides */
    SKIES_SHIP_DECIDED = 1, /* play is set */
    SKIES_SHIP_FAILED = -1  /* an error, a result that is not a play, or a limit; message in `error` */
};

/* The play for round `round` (0-3) of turn `turn` (from 0) of the rules `fingerprint`. */
int skies_ship_ai_decide(lua_State *L, uint64_t fingerprint, int turn, int round, const SkiesShipBackend *backend,
                         short play[4], char *error, size_t error_size);

/*
 * Turns the registered script for `fingerprint` back into rules, the way the disc holds
 * them, into `rules` (at most `max`): a play is an always rule, rule(...) is itself,
 * and a function must ask exactly one question, the same one whatever the answer, and
 * return a play for each answer. Returns the count, or -1 with the reason in `error`.
 * --extract-scripts and --verify-scripts compare the result with the disc's file.
 */
int skies_ship_rules_from_lua(lua_State *L, uint64_t fingerprint, SkiesShipRule *rules, int max, char *error,
                              size_t error_size);

#ifdef __cplusplus
}
#endif

#endif
