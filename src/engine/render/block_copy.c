/*
 * block_copy: the Ninja library's memory copies and fill.
 *
 * The functions are in retail address order (0x802AC694 to 0x802AC730) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source (docs/override-changes.md).
 */

typedef signed int s32;
typedef unsigned int u32;

extern void *fn_8025C768(void *dst, const void *src, u32 count);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *dst, int value, u32 count);

/* --- 0x802AC694: copy 32-byte blocks --- */

/*
 * Override for src/matching/fn_802AC694.c (32-byte cache-block copy), whole-function
 * asm, written from its C reference and replacement boundary in
 * the decompiled source.
 * porting rules: "Assembly-owned replacement boundaries" (see docs/override-changes.md).
 *
 * Copies `blocks` 32-byte blocks from `source` to `destination`, unless the count is
 * not positive as a signed value (retail tests it signed, though callers pass a u32)
 * or the two are the same address. Retail zeroes each destination block with dcbz
 * and prefetches the next source block before copying it through four doubles; the
 * copy overwrites the zeroed block in full, so the host copies the bytes. Overlap
 * other than exact equality is not handled, as in retail. The caller is the heap
 * reallocation arena_resize_tracked, which copies the old payload into a fresh 32-byte-aligned
 * block.
 */

void block_copy_32_byte_blocks(void *destination, const void *source, u32 blocks)
{
    if ((s32)blocks <= 0 || destination == source) {
        return;
    }
    memcpy(destination, source, blocks * 32);
}

/* --- 0x802AC6EC: copy words --- */

void *block_copy_words(void *dst, const void *src, u32 count) {
    return fn_8025C768(dst, src, count * 4);
}

/* --- 0x802AC710: copy bytes --- */

void *block_copy_bytes(void *dst, const void *src, u32 count) {
    return fn_8025C768(dst, src, count);
}

/* --- 0x802AC730: fill bytes --- */

void block_fill_bytes(void *dst, int value, int count) {
    if (count > 0) {
        memset(dst, (unsigned char)value, count);
    }
}
