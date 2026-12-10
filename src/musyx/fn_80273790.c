/*
 * Override for src/matching/fn_80273790.c (MusyX maccmp, the macro table's search
 * comparator): reads the two entries' ids as host macro subtable entries. Retail views
 * each entry as a pad struct with the id at +0x4; the entries are the search key
 * lbl_80347CF8 and the elements of lbl_80334630, which have the host layout of
 * MAC_SUBTAB (data pointer, id at +0x8, 16 bytes; dataGetMacro fn_802737A0 searches them
 * with that stride).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the first entry's macro id minus the second's.
 */

typedef signed int s32;
typedef unsigned short u16;

typedef struct {
    void *data;
    u16 field_4; /* id: retail +0x4, host +0x8 */
    u16 reference_count;
} HalfwordRecord;

_Static_assert(__builtin_offsetof(HalfwordRecord, field_4) == 0x8, "host MAC_SUBTAB.id");
_Static_assert(sizeof(HalfwordRecord) == 0x10, "host MAC_SUBTAB");

s32 fn_80273790(HalfwordRecord *arg0, HalfwordRecord *arg1) {
    u16 right = arg1->field_4;
    u16 left = arg0->field_4;
    return left - right;
}
