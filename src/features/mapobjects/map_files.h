/*
 * A folder of map files (docs/map-objects.md, decision 0026): every .lua under it read
 * with skies_map_objects_from_lua and kept by the fingerprint of the disc section it came
 * from, for --verify-maps and the in-game loader (--map-objects).
 *
 * Needs Lua, not the game: the units-only preset builds it with its tests.
 */

#ifndef SKIES_MAP_FILES_H
#define SKIES_MAP_FILES_H

#include "map_objects.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

typedef struct SkiesMapFile {
    char *relative; /* its path under the folder, '/' separated */
    uint64_t source;
    SkiesMapObjects objects;
    int used;       /* a disc section matched it */
} SkiesMapFile;

typedef struct SkiesMapFolder {
    int count;
    SkiesMapFile *files;
    int errors; /* files that did not read; each is reported */
} SkiesMapFolder;

/* The same validated replacement the field will play, or NULL for the disc list. */
SkiesMapFile *skies_map_objects_edit(uint64_t source, const SkiesMapObjects *disc, int report);

/*
 * Reads every .lua under `root` (sorted, so every machine reads them in one order) in `L`,
 * a state with skies_map_lua_install's constants. A file that does not read is reported
 * through skies_script_report and counted in `errors`. Returns the number of files read.
 */
int skies_map_folder_load(lua_State *L, const char *root, SkiesMapFolder *out);

/*
 * The file to play for a disc section with fingerprint `source` whose objects are `disc`:
 * of the files made from that section (copies of one map can sit in several folders of
 * the disc), the first that differs from the disc, else the first. NULL when none came
 * from it. Sets `*edited` when the file differs from `disc`, and `*others` to the number
 * of other files from the same section that differ too (they are not played).
 */
SkiesMapFile *skies_map_folder_pick(SkiesMapFolder *folder, uint64_t source, const SkiesMapObjects *disc, int *edited,
                                    int *others);

void skies_map_folder_free(SkiesMapFolder *folder);

#ifdef __cplusplus
}
#endif

#endif
