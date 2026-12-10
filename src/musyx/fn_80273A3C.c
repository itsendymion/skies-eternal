/*
 * Override for src/matching/fn_80273A3C.c (MusyX dataGetLayer): searches the layer
 * table as host entries and returns the layer as a pointer. Retail searches
 * lbl_8032E830 with a 0xC-byte stride for a key whose id is at +4 and returns the
 * entry's first word as a u32; the table has the host layout of its entries (data
 * pointer, id at +8, entry count at +0xA, 16 bytes), the comparator fn_80273A2C reads
 * the ids there, and every caller takes the result as a pointer. The search key is a
 * local of the host entry type instead of the 0xC-byte retail object lbl_80338650,
 * which nothing else reads.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Binary-searches the `lbl_80347D0C` sorted layer entries for id `arg0`
 * (fn_80283374), remembers the entry found (lbl_80347CD0), stores its entry count in
 * `*arg1` and returns its layer data, or NULL.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;

/* A layer table entry (the comparator fn_80273A2C declares the same). */
typedef struct LayerTableEntry {
    void *data;
    u16 id;
    u16 entry_count;
    u16 reference_count;
    u16 reserved;
} LayerTableEntry;

typedef s32 (*SearchCompare)(LayerTableEntry *, LayerTableEntry *);

extern LayerTableEntry *lbl_80347CD0;
extern u16 lbl_80347D0C;
extern LayerTableEntry lbl_8032E830[];

extern s32 fn_80273A2C(LayerTableEntry *arg0, LayerTableEntry *arg1);
extern LayerTableEntry *fn_80283374(
    LayerTableEntry *key,
    LayerTableEntry *base,
    u16 count,
    u32 size,
    SearchCompare compare);

void *fn_80273A3C(int arg0_wide, u16 *arg1) {
    u16 arg0 = (u16)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    LayerTableEntry *base = lbl_8032E830;
    SearchCompare compare = fn_80273A2C;
    LayerTableEntry search_key;
    LayerTableEntry *key = &search_key;
    LayerTableEntry *result;

    key->id = arg0;
    result = fn_80283374(key, base, lbl_80347D0C, sizeof(LayerTableEntry), compare);
    lbl_80347CD0 = result;

    if (result != 0) {
        *arg1 = result->entry_count;
        return lbl_80347CD0->data;
    }

    return 0;
}
