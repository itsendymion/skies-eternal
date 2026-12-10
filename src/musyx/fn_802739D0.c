/*
 * Override for src/matching/fn_802739D0.c (MusyX dataGetKeymap): searches the keymap
 * table as host entries and returns the keymap as a pointer. Retail searches
 * lbl_8032E030 with an 8-byte stride for a key whose id is at +4 and returns the
 * entry's first word as a u32; the table has the host layout of its entries (data
 * pointer, id at +8, 16 bytes), the comparator fn_80273964 reads the ids there, and
 * every caller takes the result as a pointer. The search key is a local of the host
 * entry type instead of the 8-byte retail object lbl_80347CD8, which nothing else
 * reads.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Binary-searches the `lbl_80347D0E` sorted keymap entries for id `arg0`
 * (fn_80283374), remembers the entry found (lbl_80347CD4) and returns its keymap
 * data, or NULL.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

/* A keymap table entry (the comparator fn_80273964 declares the same). */
typedef struct DataTableEntry {
    void *data;
    u16 id;
    u16 reference_count;
} DataTableEntry;

typedef s32 (*SearchCompare)(DataTableEntry *, DataTableEntry *);

extern DataTableEntry *lbl_80347CD4;
extern u16 lbl_80347D0E;
extern DataTableEntry lbl_8032E030[];

extern s32 fn_80273964(DataTableEntry *arg0, DataTableEntry *arg1);
extern DataTableEntry *fn_80283374(
    DataTableEntry *key,
    DataTableEntry *base,
    u16 count,
    u32 size,
    SearchCompare compare);

void *fn_802739D0(int arg0_wide) {
    u16 arg0 = (u16)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    DataTableEntry *base = lbl_8032E030;
    SearchCompare compare = fn_80273964;
    DataTableEntry search_key;
    DataTableEntry *key = &search_key;
    DataTableEntry *result;

    key->id = arg0;
    result = fn_80283374(key, base, lbl_80347D0E, sizeof(DataTableEntry), compare);
    lbl_80347CD4 = result;

    if (result != 0) {
        return result->data;
    }

    return 0;
}
