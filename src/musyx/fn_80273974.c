/*
 * Override for src/matching/fn_80273974.c (MusyX dataGetCurve): searches the curve
 * table as host entries and returns the curve as a pointer. Retail searches
 * lbl_8032F430 with an 8-byte stride for a key whose id is at +4 and returns the
 * entry's first word as a u32; the table has the host layout of its entries (data
 * pointer, id at +8, 16 bytes), the comparator fn_80273964 reads the ids there, and
 * every caller takes the result as a pointer. The search key is a local of the host
 * entry type instead of the 8-byte retail object lbl_80347CE4, which nothing else
 * reads.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Binary-searches the `lbl_80347D10` sorted curve entries for id `arg0` (fn_80283374),
 * remembers the entry found (lbl_80347CE0) and returns its curve data, or NULL.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;

/* A curve table entry (the comparator fn_80273964 declares the same). */
typedef struct DataTableEntry {
    void *data;
    u16 id;
    u16 reference_count;
} DataTableEntry;

typedef s32 (*SearchCompare)(DataTableEntry *, DataTableEntry *);

extern DataTableEntry *lbl_80347CE0;
extern u16 lbl_80347D10;
extern DataTableEntry lbl_8032F430[];

extern s32 fn_80273964(DataTableEntry *arg0, DataTableEntry *arg1);
extern DataTableEntry *fn_80283374(
    DataTableEntry *key,
    DataTableEntry *base,
    u16 count,
    u32 size,
    SearchCompare compare);

void *fn_80273974(int arg0_wide) {
    u16 arg0 = (u16)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    DataTableEntry *base = lbl_8032F430;
    SearchCompare compare = fn_80273964;
    DataTableEntry search_key;
    DataTableEntry *key = &search_key;
    DataTableEntry *result;

    key->id = arg0;
    result = fn_80283374(key, base, lbl_80347D10, sizeof(DataTableEntry), compare);
    lbl_80347CE0 = result;

    if (result != 0) {
        return result->data;
    }

    return 0;
}
