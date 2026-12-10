/*
 * The texture system's disc data in host byte order, and its one host-side slot
 * (src/formats/texture_data.c).
 *
 * Two disc formats feed the texture registration module (texture_cache_register_list .. texture_cache_release_all_but_capture)
 * and the renderer's texture cache (texture_list_load_all .. material_bind_list_texture), which read their
 * headers and tables natively: on a little-endian host those fields must be in host
 * order first. Plan section 5.3 ("Byte order of disc data"): one swap point per
 * format, in place.
 *
 * - The texture archive at the tail of every model file (.mld): the table at the
 *   header's +0x10 offset. Every model loader (model_file_load_and_relocate, model_load_register_textures, model_load_from_aram_cache,
 *   model_load_with_textures, model_load_background_task) registers it through texture_cache_register_archive_texture, starting at entry 0,
 *   before anything else reads it; the override of texture_cache_register_archive_texture converts it there.
 * - The GVR texture image (a "GCIX" index chunk, then the "GVRT" header and the
 *   texels): every image reaches the cache through texture_cache_register_gvr (archive entries,
 *   loose .gvr files, the capture texture), whose override converts it, or through
 *   the type-0 handler texture_list_load_gvr, which converts the header it reads.
 *
 * Chunk tags stay as the bytes they are on the disc: three units compare them byte by
 * byte, and the units that read them as words (render_texture_walk_to_header, texture_list_load_from_memory,
 * texture_list_load_gvr) read them big-endian in their overrides. Texels and palettes are GX
 * payloads and stay big-endian.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime (with aurora's).
 */

#ifndef SKIES_OVERRIDE_TEXTURE_DATA_H
#define SKIES_OVERRIDE_TEXTURE_DATA_H

/*
 * Puts the texture table of the model file `archive` into host byte order, in place:
 * the table offset at +0x10, the entry count and each entry's size. `length` bounds
 * the file (its block's size; 0 when unknown, which skips the bounds checks). An
 * archive already converted (the same block with the same converted words) is left
 * alone. A table that does not fit stops the game with a message. Game thread only.
 */
void skies_texture_archive_to_host(void *archive, unsigned int length);

/*
 * Puts the headers of the GVR texture image starting at `image` (its first chunk,
 * "GCIX", "GBIX", "GVRT" or "PVRT") into host byte order, in place: each index chunk's
 * length and index and the texture header's format word, width and height. Tags,
 * texels and palettes are left as they are. An image already converted (the same
 * address with the same converted header) is left alone; an unknown first tag is
 * logged and left alone. Game thread only.
 */
void skies_texture_image_to_host(void *image);

/*
 * Reads a big-endian tag (or any u32) at `p`, which need not be aligned: what the
 * console's native load of those bytes gives.
 */
unsigned int skies_texture_load_be32(const void *p);

/*
 * The current texture list (NJS_TEXLIST *) that render_texture_select_list selects, as a host
 * pointer. Retail keeps it in the render state's 4-byte word render_state_current + 0x44;
 * callers build lists on the stack (texture_slot_draw_model_with_motion, route_object_draw_animated, effect_object_draw_offset), which
 * have no guest address, so the host keeps the pointer here instead and the units
 * that read the word read this (render_texture_copy_image_out, render_texture_upload_texels, render_texture_upload_part, render_texture_invalidate_entry,
 * render_texture_bind_current_list, material_bind_list_texture). render_reset_state clears it.
 */
extern void *skies_texture_list;

#endif
