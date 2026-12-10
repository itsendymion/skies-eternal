/*
 * tpl: TPL texture files (the memory card's banner and icon).
 *
 * tpl_get_image is the SDK's TEXGet, an image entry of a TPL file, and tpl_release_palette
 * its TEXReleasePalette, which releases a loaded file.
 */

#include "guest.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed int s32;

typedef struct EightByteEntry {
    GuestPtr first;
    GuestPtr second;
} EightByteEntry;

typedef struct EntryTable {
    u32 version;
    u32 entry_count;
    GuestPtr entries;
} EntryTable;

extern u8 tpl_file_cache[];
extern volatile s32 heap_current_index;
extern u8 display_cache_initialized;

extern void heap_free(s32 heap, void *block);
extern void fn_802530E4(u8 *table, void *value);

EightByteEntry *tpl_get_image(EntryTable *table, u32 index);
void tpl_release_palette(void **palette);

/* --- 0x80252E4C: TEXGet: a TPL file's image entry --- */

/*
 * Departure from the decomp: the file
 * keeps its retail layout (save_menu_relocate_tpl), {version, count, table} in 32-bit words with
 * the table a guest address, where the decomp's view read an 8-byte owner pointer and
 * took the table from host +0x10. Each entry is 8 bytes, two guest addresses (the image
 * and palette records).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 (guest addresses) and Decision 0016 (memory card saves).
 *
 * Returns the address of entry `index`. Its only caller is the save writer memory_card_write_save.
 */

/*
 * tpl_get_image: TEXGet: the image table entry of a TPL texture file.
 *
 * Game: gives the save writer the banner and icon images (and their palettes) it copies into a
 *   save file's header, which the GameCube's memory card screen shows.
 * In: table, the TPL file (retail layout, save_menu_relocate_tpl: version, count, table as a guest
 *   address); index, the image.
 * Out: the address of the 8-byte entry (image and palette records, guest addresses).
 * Side effects: none.
 * Confirmed: the first save-menu runs stopped on its trap (the SDK's TEXGet, which nothing
 *   provided) with SIGABRT; the TEX helpers are now compiled from decomp source and the TPL
 *   offsets kept as guest addresses (PR #46; docs/lessons-learned.md "A run that dies without
 *   a log line left a crash report"; docs/decisions/0016-memory-card-saves.md).
 */
EightByteEntry *tpl_get_image(EntryTable *table, u32 index) {
    return (EightByteEntry *)HOST(table->entries) + index;
}

/* --- 0x80252E5C: TEXReleasePalette: release a loaded TPL file, the memory card's banner or icon, save_menu_teardown --- */

/*
 * Departure from the decomp: the slot it clears holds a host
 * pointer (memory_card_banner_tpl and memory_card_icon_tpl are laid out as pointers,
 * config/retail_data.json), where the decomp's view took it as a u32 and passed the
 * truncated value to the heap. The SDK's TEX helpers are not in aurora, so the port
 * compiles this one and tpl_get_image (TEXGet) from decomp source
 * (config/platform_symbols.json).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0016 (memory card saves).
 *
 * With the display cache on (display_cache_initialized) it releases the cache's reference
 * (fn_802530E4); otherwise it frees the file to the current heap (heap_current_index) and
 * clears the slot.
 */

void tpl_release_palette(void **palette) {
    if (display_cache_initialized != 0) {
        fn_802530E4(tpl_file_cache, *palette);
    } else {
        heap_free(heap_current_index, *palette);
        *palette = 0;
    }
}
