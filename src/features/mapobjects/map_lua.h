/*
 * Map object lists as Lua data (docs/map-objects.md, decision 0026).
 *
 * --extract-maps writes each map file's object list (map_objects.h) as one Lua file that
 * returns a table: the fingerprint of the disc's section it came from, and the objects in
 * record order, each with its kind (kinds.<name>, from config/map_objects.json), id, key,
 * placement, parameters (by name where one is known, p<index> otherwise), its lists and
 * its texture names. Reading the file back gives the same SkiesMapObjects, word for word:
 * an integer is a word as it is, a float is written so that it reads back to the same
 * f32, and a parameter's place in the list comes from its name.
 *
 * Needs Lua and the sandbox (scripting.h), not the game: the units-only preset builds it
 * with its tests.
 */

#ifndef SKIES_MAP_LUA_H
#define SKIES_MAP_LUA_H

#include "map_objects.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/* Bump when what the writer writes changes, so players know to extract again. */
#define SKIES_MAP_CONVERTER_VERSION 1

/* Adds the strict constant table `kinds` to a state made by skies_script_open. */
void skies_map_lua_install(lua_State *L);

/*
 * The objects as a Lua file's text, with a comment naming `disc_path`. Returns a block the
 * caller frees, or NULL with the reason in `error` (a kind or word the writer cannot
 * write so that it reads back the same).
 */
char *skies_map_objects_to_lua(const SkiesMapObjects *objects, uint64_t source, const char *disc_path, char *error,
                               size_t error_size);

/*
 * Runs a map file (`source` text, named `name` in messages) in `L` and reads the table it
 * returns into `out`, and its source fingerprint into `*source`. Returns 1, or 0 with the
 * reason in `error`. Free `out` with skies_map_objects_free.
 */
int skies_map_objects_from_lua(lua_State *L, const char *text, size_t length, const char *name, SkiesMapObjects *out,
                               uint64_t *source, char *error, size_t error_size);

/* The record name of the kind constant `value`, or NULL. */
const char *skies_map_kind_name(long long value);

#ifdef __cplusplus
}
#endif

#endif
