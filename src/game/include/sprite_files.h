/*
 * Sprite files in host byte order (src/formats/sprite_files.c; plan section 5.3, "Byte
 * order of disc data": one swap point per disc format, at the load boundary, in place).
 *
 * A sprite file is a packed {count, offsets[count], data} file of sprite groups
 * (sprite.h): the battle's HrsBinCW.bin and HrsBinPCWin.bin (ARAM cache entries 1 and 2),
 * the field's HRS_BEND.BIN and HRSBin.bin, and the .bin members of the field's .mll
 * archives. The units that index one (sprite_file_index, sprite_file_index_from_aram, sprite_file_load_by_path) convert it
 * here, right before they relocate it; sprite_files.c documents every field with the
 * units it was taken from.
 *
 * The converter recognises the big-endian form first, so a file already in host order
 * is left as it is; it returns 1 when it converted the file and 0 otherwise (with a
 * warning when the file looks converted already, an error when it is not a sprite
 * file). `length` is the file's length in bytes, or 0 when the caller does not know it
 * (the file's own counts and offsets then bound the walk); nothing at or past a
 * non-zero `length` is read or written. Game thread only.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime.
 */

#ifndef SKIES_OVERRIDE_SPRITE_FILES_H
#define SKIES_OVERRIDE_SPRITE_FILES_H

int skies_sprite_file_to_host(void *file, unsigned int length);

#endif
