/*
 * The model file (.mld) in host byte order (src/formats/model_data.c), for the model
 * relocation model_load_relocate_mld and the relocation helpers it calls (model_file_resolve_chunk,
 * model_chunk_apply_pof0, model_file_relocate_block_tree, model_file_relocate_linked_tree, model_file_relocate_packed_tables).
 *
 * Every model loader (model_file_load_and_relocate, model_load_register_textures, model_load_from_aram_cache, model_load_with_textures,
 * model_load_background_task) reads the file whole into a tracked-arena block, registers its
 * textures (texture_cache_register_archive_texture, which puts the texture table at +0x10 into host order) and
 * hands it to model_load_relocate_mld, which relocates the file's offsets in place, once. The
 * relocation and every unit after it read the file's headers, records, lists and
 * Ninja chunk models natively: on a little-endian host they must be in host order
 * first. Plan section 5.3 ("Byte order of disc data"): one swap point per disc
 * format, at the load boundary, in place. The relocation then turns the offsets
 * into guest addresses (decision 0008), since the file keeps its retail layout.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime (with aurora's).
 */

#ifndef SKIES_OVERRIDE_MODEL_DATA_H
#define SKIES_OVERRIDE_MODEL_DATA_H

/*
 * Puts everything model_load_relocate_mld and its helpers relocate or read in the model file
 * `file` into host byte order, in place, leaving its offsets as offsets: the header,
 * the 0x68-byte records and their lists, the chunks the lists name, the Ninja
 * chunk models and texture lists in those chunks (the words each chunk's POF0 stream
 * relocates, and the object trees, models, vertex and polygon lists), and the
 * ground collision bodies of the "GOBJ" and "GRND" chunks (node trees, meshes,
 * grids and the triangles the collision queries read). The record's
 * texture list (+0x20) and the texture table (+0x10) are left to model_file_relocate_texture_list and
 * texture_cache_register_archive_texture. `length` is the file's block size (0 when unknown); the model part
 * ends at the texture table. Returns 1 when the file was converted and must now be
 * relocated; 0, with a warning, when it is a file this process already relocated
 * (retail would relocate it twice), which the caller must then leave alone.
 * Anything that does not fit in the model part, a collision reference out of range,
 * or a word read both as 16 and 32 bits, stops the game with a message. Game thread only.
 */
int skies_model_file_to_host(void *file, unsigned int length);

/*
 * Records that model_load_relocate_mld has relocated `file`, so that a second call for the same
 * file, unchanged since, is recognised by skies_model_file_to_host.
 */
void skies_model_file_relocated(void *file);

/*
 * A 32-bit word of a polygon list's material chunk (kinds 0x10..0x3F: chunk_edit_material_words_count_save_restore,
 * chunk_edit_write_material_words, chunk_edit_write_material_list). The polygon list is host-order 16-bit units, so retail's
 * word load (high half the first unit) is the two units composed, and a word store
 * splits it the same way; a native u32 access would swap the halves, and material_apply_material_chunk
 * reads the units as (first, second) pairs.
 */
static inline unsigned int skies_material_word(const void *at)
{
    const unsigned short *units = (const unsigned short *)at;

    return ((unsigned int)units[0] << 16) | units[1];
}

static inline void skies_set_material_word(void *at, unsigned int value)
{
    unsigned short *units = (unsigned short *)at;

    units[0] = (unsigned short)(value >> 16);
    units[1] = (unsigned short)value;
}

#endif
