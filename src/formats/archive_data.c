/*
 * Packed archives in host byte order (src/game/include/archive_data.h; plan section 5.3,
 * "Byte order of disc data").
 *
 * The container of the .mll archives (the nine in /field, /ending/sr.mll and
 * srok.mll) and of the world map's encounter containers (a099a.ect, a099a_ep.enp).
 * Each is converted in place, once, where it arrives: by the override of archive_load_whole
 * (the synchronous .mll load, for discovery_archive_load, route_archive_load, worldmap_screen_task, ship_gauge_group_load_resources,
 * mural_screen_load_archive, wanted_list_load_archive, menu_resource_root_load and ending_task_step), by field_menu_load_archive's
 * (HrsBin_Status.mll, which field_menu_opener_task queues through archive_queue_read) and by
 * battle_data.c (the encounter containers, which encounter_files_load loads). Offsets count
 * from the start of the archive.
 *
 * Header, 8 bytes:
 *   +0x0 s16 0               never read; 0 in every archive (swapped, an identity)
 *   +0x2 s16 -1              never read; -1 in every archive
 *   +0x4 s16 count           archive_total_size (its loop, and 8 + 0x20 * count for the
 *                            directory); battle_data.c's container walk
 *   +0x6 s16 -1              never read; -1 in every archive
 * Directory, count records of 0x20 bytes from +0x8 (archive_total_size's ArchiveEntry):
 *   +0x00 char name[0x14]    the member's file name, NUL-padded; read by no unit.
 *                            Names of 16 to 19 characters run past +0x10
 *                            ("HrsBin_Hakken1.bin", "HrsBin_sbp_hrs2.bin"), so the
 *                            word at +0x10 is name bytes, not a zero word, and stays
 *                            as it is
 *   +0x14 u32 offset         the member's data; archive_member_data (archive + offset),
 *                            encounter_pick_entry (+0x1C + 0x20 * n), battle_data.c
 *   +0x18 u32 size           archive_member_size, archive_total_size (summed), battle_data.c
 *   +0x1C s32 -1             never read; -1 in every record (swapped, an identity)
 * Members, at their offsets. Each stays as it is here; its consumer converts it:
 *   - .bin sprite files: sprite_file_index (skies_sprite_file_to_host), in place in the
 *     archive; the loaders index every sprite member once
 *   - .mld model files: the loaders copy them out (archive_member_size, archive_member_data,
 *     words_copy_block) and model_load_register_textures converts the copy (texture_cache_register_archive_texture its texture table,
 *     model_load_relocate_mld the model)
 *   - .ect and .enp blocks: battle_data.c
 *
 * On the disc (11 .mll archives and the 2 encounter containers, decompressed) the
 * counts are 2 to 0x87, the first member starts at the directory's end, and +0x10
 * holds name bytes in 6 records. In the .mll archives the members follow each other
 * back to back and the last ends the file, so archive_total_size's sum is the file's length;
 * a099a_ep.enp aligns its blocks to 8 bytes and ends with 4 bytes of 0xFF.
 *
 * The big-endian form is recognised by its directory: an order describes an archive
 * when its count is not negative, the directory fits in `length`, and every member
 * lies between the directory's end and `length`. On the disc the first member starts
 * at the directory's end, 8 + 0x20 * count, whose low byte is never 0, so read in the
 * other order its offset is at least 0x08000000, past any file: the two readings
 * never both fit, and an archive converted already is left as it is.
 */

#include "platform.h"
#include "../game/include/archive_data.h"
#include "disc_layout.h"

#include <stdint.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "archive_data.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::archive"

#define HEADER_SIZE 8u
#define RECORD_SIZE 0x20u
#define OFFSET_AT 0x14u
#define SIZE_AT 0x18u

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

static uint32_t be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint16_t native16(const uint8_t *p)
{
    uint16_t v;
    memcpy(&v, p, 2);
    return v;
}

static uint32_t native32(const uint8_t *p)
{
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

/* The header's four halfwords, then `count` directory records: the name's 0x14 bytes
 * (the word at +0x10 can be name bytes) and the offset, size and -1 words. */
static const SkiesLayoutTable archive_layout[] = {
    {"header", "4h", SKIES_LAYOUT_CONSTANT, 0, SKIES_LAYOUT_CONSTANT, 1, 0, NULL, 0},
    {"directory", "20b3w", SKIES_LAYOUT_CONSTANT, HEADER_SIZE, SKIES_LAYOUT_HALF, 4, RECORD_SIZE, NULL, 0},
};

/*
 * Whether the archive reads as one in this byte order (`big`): a count that is not
 * negative, a directory inside `length`, and every member between the directory's end
 * and `length`. Sets *bad to the offset of the first word that fails.
 */
static int describes(const uint8_t *file, uint32_t length, int big, uint32_t *bad)
{
    int16_t count = (int16_t)(big ? be16(file + 4) : native16(file + 4));
    uint64_t directory;
    int i;

    *bad = 4;
    if (count < 0) {
        return 0;
    }
    directory = HEADER_SIZE + (uint64_t)count * RECORD_SIZE;
    if (directory > length) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *record = file + HEADER_SIZE + (uint32_t)i * RECORD_SIZE;
        uint32_t offset = big ? be32(record + OFFSET_AT) : native32(record + OFFSET_AT);
        uint32_t size = big ? be32(record + SIZE_AT) : native32(record + SIZE_AT);

        if (offset < directory || offset > length || size > length - offset) {
            *bad = HEADER_SIZE + (uint32_t)i * RECORD_SIZE + OFFSET_AT;
            return 0;
        }
    }
    return 1;
}

int skies_archive_to_host(void *file, unsigned int length, const char *name)
{
    uint8_t *bytes = file;
    uint32_t bad;
    int count;

    if (name == NULL) {
        name = "archive";
    }
    if (bytes == NULL || length < HEADER_SIZE) {
        skies_log(SKIES_LOG_FATAL, MODULE, "%s %p of 0x%X bytes: no archive header; nothing can read it", name, file,
                  length);
        skies_exit(1);
    }
    /* +0, +2 and +6 read the same in both orders. */
    if (native16(bytes) != 0 || native16(bytes + 2) != 0xFFFF || native16(bytes + 6) != 0xFFFF) {
        skies_log(SKIES_LOG_FATAL, MODULE, "%s %p: header %02X%02X %02X%02X %02X%02X %02X%02X is not an archive's",
                  name, file, bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7]);
        skies_exit(1);
    }
    if (!describes(bytes, length, 1, &bad)) {
        uint32_t big_bad = bad;

        if (describes(bytes, length, 0, &bad)) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s %p is already in host order; left as it is", name, file);
            return 0;
        }
        skies_log(SKIES_LOG_FATAL, MODULE,
                  "%s %p: count 0x%X, word +0x%X (0x%08X) outside its 0x%X bytes; nothing can read it", name, file,
                  be16(bytes + 4), big_bad, big_bad + 4 <= length ? be32(bytes + big_bad) : 0, length);
        skies_exit(1);
    }

    count = (int16_t)be16(bytes + 4);
    if (!skies_layout_apply(bytes, length, archive_layout, sizeof(archive_layout) / sizeof(archive_layout[0]),
                            NULL)) {
        skies_log(SKIES_LOG_FATAL, MODULE, "%s %p: its directory does not fit its 0x%X bytes", name, file, length);
        skies_exit(1);
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s %p: %d members in host order", name, file, count);
    return 1;
}
