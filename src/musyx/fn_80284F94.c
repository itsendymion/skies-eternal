/*
 * Override for src/matching/fn_80284F94.c (MusyX aramGetStreamBufferAddress): indexes
 * the stream buffer table as host records. Retail views lbl_80342780 as 16-byte
 * entries with the ARAM address at +0x4 and the length at +0x8; each entry starts
 * with a `next` pointer (fn_80284DC8, fn_80284E8C), so on the host the entries are
 * 0x18 bytes and those words sit at +0x8 and +0xC.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns stream buffer `index`'s ARAM address and, when `value_out` is not NULL,
 * stores its length there.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

typedef unsigned int u32;
typedef unsigned char u8;

/* The stream buffer record fn_80284E8C declares. */
typedef struct StreamBuffer {
    struct StreamBuffer *next;
    u32 audio_address;
    u32 length;
    u32 allocated_length;
} StreamBuffer;

extern StreamBuffer lbl_80342780[];

u32 fn_80284F94(int index_wide, u32 *value_out) {
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (value_out != 0) {
        *value_out = lbl_80342780[index].length;
    }
    return lbl_80342780[index].audio_address;
}
