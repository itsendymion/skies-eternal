/*
 * The field scripts' data files as Lua (decision 0024, docs/modding/field-scripts.md): a
 * script's text table (text/<script>.lua) and the string constants (names/files.lua),
 * read in the scripting sandbox into the structures field_script.h compiles from, and
 * written back. Needs only Lua: the units-only preset builds it with its tests.
 */

#ifndef SKIES_FIELD_FILES_H
#define SKIES_FIELD_FILES_H

#include "field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/*
 * Runs a text table's source in the sandbox and reads it: `return { key = { [[text]],
 * speaker = "Name", name = "entry", inline = true, frame = { words } }, ... }`. The
 * messages come out sorted by key. Returns 1, or 0 with `error` set.
 */
int skies_field_texts_load(lua_State *L, const char *source, size_t length, const char *name, FsMessages *out,
                           char *error, size_t size);

/* names/files.lua: `return { ident = "string", ... }`, sorted by name. */
int skies_field_strings_load(lua_State *L, const char *source, size_t length, const char *name, FsStrings *out,
                             char *error, size_t size);
void skies_field_strings_write(const FsStrings *strings, FsBuffer *out);

#ifdef __cplusplus
}
#endif

#endif
