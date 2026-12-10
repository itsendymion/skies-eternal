/*
 * Packed archives in host byte order (src/formats/archive_data.c; plan section 5.3,
 * "Byte order of disc data": one swap point per disc format, at the load boundary, in
 * place).
 *
 * One container format holds the field's and the ending's .mll archives and the world
 * map's encounter containers (a099a.ect, a099a_ep.enp): an 8-byte header with the
 * member count, a directory of 0x20-byte records naming each member's offset and size,
 * then the members. The archive module (archive_total_size, archive_member_size, archive_member_data) and
 * encounter_pick_entry read the header and directory natively, so they are put into host order
 * once, where the archive arrives: archive_load_whole (the .mll loads), field_menu_load_archive (the
 * status screen's queued load of HrsBin_Status.mll) and battle_data.c (the encounter
 * containers, for encounter_files_load). archive_data.c documents every field with its readers.
 *
 * The members are left as they are; each is converted by the unit that consumes it:
 * sprite files by sprite_file_index (sprite_files.h), model files by model_load_register_textures's
 * texture_cache_register_archive_texture and model_load_relocate_mld on the copy the loader makes (texture_data.h,
 * model_data.h), encounter blocks by battle_data.c.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime.
 */

#ifndef SKIES_OVERRIDE_ARCHIVE_DATA_H
#define SKIES_OVERRIDE_ARCHIVE_DATA_H

#include "guest.h"

/*
 * Puts the header and directory of the archive `file` into host byte order, in place.
 * `length` is the bytes it may span (the file's, or its block's); `name` names it in
 * messages (its path, or what it is). The big-endian form is recognised first, so an
 * archive already in host order is left as it is: returns 1 when it converted the
 * archive, 0 with a warning when it was in host order already. A null file, or one
 * that neither byte order describes as an archive whose directory and members lie
 * inside `length`, stops the game with a message: every reader would read past it.
 * Game thread only.
 */
int skies_archive_to_host(void *file, unsigned int length, const char *name);

/*
 * The size of the tracked-arena block `block` (arena_allocate_tracked's and file_request_take_result's
 * results), from the 0x20-byte header the arena keeps before it: its guest address at
 * -0x20 and its size, rounded up to 32 bytes, at -0x1C. 0 when the header does not
 * describe `block`.
 */
static inline unsigned int skies_archive_block_length(const void *block)
{
    const unsigned int *header = (const unsigned int *)((const unsigned char *)block - 0x20);

    return block != 0 && header[0] == GUEST(block) ? header[1] : 0;
}

#endif
