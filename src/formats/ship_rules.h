/*
 * The ship-battle enemy rules as Lua (docs/enemy-scripts.md, decision 0023).
 *
 * A route's rule file (field/r%03d%c.tec, loaded by ship_route_file_load as
 * ship_ai_rules) is a list of 0x14-byte rules, all big-endian halfwords, ending in
 * {-2, -2}: {test, value, pass play[4], fail play[4]}, four rules (rounds) to a row
 * (turn). ship_ai_evaluate_rule (0x80145844) takes rule [turn][round], runs its test
 * and gives the pass or the fail play: {kind (0 cannon, 1 magic, 2 focus, 3 guard,
 * anything else no card), weapon unit, skill, rounds ahead}.
 *
 * The converter writes the rules as the `turns` table of a ship_ai script: one entry per
 * rule, a play written bare for an always rule whose unused fields are the defaults,
 * `function(self, party, battle) if <question> then return <play> end return <play> end`
 * for a test the API names (config/script_api.json, ship_tests), and `rule(test, value,
 * pass, fail)` for anything else, so that every file converts and converts back to the
 * same bytes (ship_api.h, skies_ship_rules_from_lua). No game or Lua needed.
 */

#ifndef SKIES_SHIP_RULES_H
#define SKIES_SHIP_RULES_H

#include "enemy_program.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_SHIP_ROUNDS 4                /* rules to a row: the rounds of a turn */
#define SKIES_SHIP_RULE_VALUES 10          /* halfwords in a rule */
#define SKIES_SHIP_RULES_MAX 1024          /* more than any file holds (the disc's largest: 19 rows) */

typedef struct SkiesShipRule {
    short test;
    short value;
    short pass[4]; /* {kind, unit, skill, rounds ahead} */
    short fail[4];
} SkiesShipRule;

/*
 * The number of rules before the {-2, -2} marker in a rule list in host order (as
 * ship_route_file_load leaves it), looking at most `max` rules; -1 when there is no
 * marker within them.
 */
int skies_ship_rules_count(const short *rules, int max);

/* FNV-1a 64 of the rules and the marker as big-endian halfwords: the file's bytes, whatever
 * the host's byte order. A ship script is looked up by it. */
uint64_t skies_ship_rules_fingerprint(const SkiesShipRule *rules, int count);

/* A play as Lua ("cannon(2, { lands_in = 2 })") into `out`. Spells are named through
 * `names` (is_spell 1) when it has a name. */
void skies_ship_play_to_lua(const short play[4], SkiesProgramNames names, void *context, char *out, size_t size);

/*
 * The rules as a Lua table expression, one row per turn ("{\n  { cannon(3), ... },\n
 * ...}"), its lines after the first indented by `indent` spaces. Returns a block the
 * caller frees, or NULL with the reason when the list cannot be written: no rules, or
 * a {-2, -2} marker before the end (which the game would read as the end).
 */
char *skies_ship_rules_to_lua(const SkiesShipRule *rules, int count, SkiesProgramNames names, void *context,
                              int indent, char *reason, size_t reason_size);

#ifdef __cplusplus
}
#endif

#endif
