/*
 * The game's font file FontData.US in host byte order (src/formats/font_data.c),
 * for the font relocation (override font_relocate).
 *
 * The font loader (font_loader_open) reads the file whole into the 0x13020-byte heap block
 * font_file, and font_loader_step_finish hands it to font_relocate, which relocates its offsets
 * in place. The relocation and the glyph lookup text_find_glyph read the file's tables
 * natively: on a little-endian host they must be in host order first. Plan section
 * 5.3 ("Byte order of disc data"): one swap point per disc format, at the load
 * boundary, in place. Glyph bitmaps (I4 textures and their byte-coded run-length
 * form) stay as they are on the disc.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime (with aurora's).
 */

#ifndef SKIES_OVERRIDE_FONT_DATA_H
#define SKIES_OVERRIDE_FONT_DATA_H

/*
 * Puts the tables of the "AFNT" font `file`, read into a block of `length` bytes, into
 * host byte order, in place, leaving its offsets as offsets. Call it once per load,
 * before the relocation; a second call would swap the tables back. A file whose
 * tables do not fit in `length`, overlap or are misaligned cannot be relocated, so it
 * stops the game with a message naming the field. Game thread only.
 */
void skies_font_data_to_host(void *file, unsigned int length);

#endif
