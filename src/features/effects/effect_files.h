/*
 * One battle effect file from the disc to Lua and back, checked (decision 0028,
 * docs/design/effect-scripts.md): what --extract-scripts and --verify-scripts do with each
 * .std and .sst, and what tests/effects/effect_disc_check runs without the game.
 *
 * A disc file bchara/MA0010.STD is the scripts file effects/bchara/ma0010_std.lua, named
 * by files.bchara.ma0010_std. Converting it reads the disc's bytes (effect_script.h),
 * builds them back and checks that the build holds every byte the game reads of the
 * disc's, writes the Lua (effect_lua.h), runs it, builds what it returns and checks
 * that build is the same, byte for byte. Only a file that passes every step is written.
 *
 * Needs Lua, not the game: the units-only preset builds it with its tests.
 */

#ifndef SKIES_EFFECT_FILES_H
#define SKIES_EFFECT_FILES_H

#include "effect_script.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/* A sandboxed state with the effect constructors (skies_script_open and skies_effect_lua_install). */
lua_State *skies_effect_open(void);

/*
 * The scripts path of a disc file, without "effects/" and ".lua" ("/bchara/MA0010.STD"
 * -> "bchara/ma0010_std"): a folder and a name that are constant names. Returns 0 when the
 * file is not a .std or .sst or its name cannot be a constant.
 */
int skies_effect_script_path(const char *disc_path, char *out, size_t size);

/* What a conversion found, for the extraction report. */
typedef struct SkiesEffectCounts {
    int format;
    int commands; /* commands, records or stage commands */
    int scenes;   /* scenes, or stage entries */
} SkiesEffectCounts;

/*
 * Converts the disc file `disc_path` (its bytes as read, packed or not) to Lua and checks
 * it as the top of this file says, in `L` (a state from skies_effect_open). Returns the
 * Lua text (the caller frees it), or NULL with the step that failed in `error`; NULL with
 * an empty `error` when the file is not an effect file.
 */
char *skies_effect_convert(lua_State *L, const char *disc_path, const uint8_t *data, size_t length,
                           SkiesEffectCounts *counts, char *error, size_t error_size);

/* How a scripts file compares with its disc file. */
enum {
    SKIES_EFFECT_SAME = 1,   /* builds to what the game reads of the disc's file */
    SKIES_EFFECT_EDITED,     /* runs and builds, but to something else */
    SKIES_EFFECT_BROKEN      /* does not run or build, or the disc file does not read */
};

/*
 * Runs the scripts file (`text`, named `name` in messages) in `L` and compares what it
 * builds with the disc file (`data` as read). Returns SKIES_EFFECT_SAME, _EDITED or
 * _BROKEN, with the first difference or the error in `detail`, and in `*from_this_disc`
 * whether the fingerprint the file names is this disc file's.
 */
int skies_effect_compare(lua_State *L, const char *name, const char *text, size_t text_length, const char *disc_path,
                         const uint8_t *data, size_t length, int *from_this_disc, char *detail, size_t detail_size);

#ifdef __cplusplus
}
#endif

#endif
