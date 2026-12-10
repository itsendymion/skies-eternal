/*
 * The game's file loader record on the host (overrides loader_open_stepped, loader_open_sync,
 * loader_step_aklz, aklz_decode_slice, loader_start_stepped, loader_step_all, loader_cancel, loader_release,
 * loader_load_sync, aklz_decode_file_sync, aklz_next_byte_sync, stepped_loader_set_result, file_load_whole).
 *
 * Retail allocates the record as 0xA0 bytes, and each of these units describes it
 * with its own struct. Five fields hold pointers: the output buffer (+0x48), the
 * caller's result slot (+0x4C), the compressed chunk (+0x70), the 0x1000-byte
 * header and window buffer (+0x78) and the active-list link (+0x84). On a 64-bit
 * host the units' structs no longer agree past the first pointer, and two of them
 * keep pointers in s32 fields. This is the one host layout they all use.
 *
 * Everything up to +0x60 stays at its retail offset, the output buffer included,
 * because units outside this set read the record in place: the load length at
 * +0x54 (texture_cache_register_list, battle_shared_buffers_load, save_menu_load_resident_files, field_script_load), the count at +0x44
 * (texture_cache_register_list) and the buffer at +0x48 (file_load_into_buffer_waiting). The other pointers move
 * past the retail fields, and the record grows to SKIES_LOADER_SIZE.
 *
 * The AKLZ header the loaders read from the disc is big-endian.
 */

#ifndef SKIES_LOADER_H
#define SKIES_LOADER_H

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct SkiesLoader {
    s32 state;              /* 0x00: 0 failed, 1 opened (sync), 2 opened, 3 busy, 4 done */
    u8 file[0x3C];          /* 0x04: the GameCube DVDFileInfo (src/sdk/dvd.c) */
    s32 compressed;         /* 0x40: AKLZ */
    s32 mode;               /* 0x44: 1 cancels */
    void *buffer;           /* 0x48: output */
    s32 owned;              /* 0x50: output allocated by the loader */
    u32 aligned;            /* 0x54: output length, rounded to 32 bytes */
    s32 offset;             /* 0x58: next file offset to read */
    u8 step;                /* 0x5C */
    u8 decoder_step;        /* 0x5D */
    u8 pad_5E[2];
    s32 total;              /* 0x60: file length */
    s32 position;           /* 0x64: compressed bytes consumed (retail +0x64) */
    s32 count;              /* 0x68: bytes written to the output (retail +0x68) */
    u32 index;              /* 0x6C: index into the chunk (retail +0x6C) */
    u32 fill;               /* 0x70: window write position (retail +0x74) */
    u8 low;                 /* 0x74: decoder bytes (retail +0x7C..+0x7E) */
    u8 high;
    u8 value;
    u8 pad_77;
    u32 flags;              /* 0x78: decoder flag bits (retail +0x80) */
    s32 priority;           /* 0x7C: request queue (retail +0x88) */
    s32 base_priority;      /* 0x80: request queue (retail +0x8C) */
    void *chunk;            /* compressed chunk (retail +0x70) */
    u8 *window;             /* header and window buffer (retail +0x78) */
    void **result;          /* caller's result slot (retail +0x4C) */
    struct SkiesLoader *next; /* active list loader_list (retail +0x84) */
} SkiesLoader;

#define SKIES_LOADER_SIZE ((u32)sizeof(SkiesLoader))

/* The DVD file info's length, mirrored at its retail offset (+0x34 in the file info). */
#define SKIES_LOADER_FILE_LENGTH(loader) (*(s32 *)((loader)->file + 0x34))

/* The AKLZ header at the start of a compressed file. */
#define SKIES_AKLZ_MAGIC 0x7E3F5164u

static inline u32 skies_loader_be32(const u8 *bytes)
{
    return (u32)bytes[0] << 24 | (u32)bytes[1] << 16 | (u32)bytes[2] << 8 | bytes[3];
}

/* Whether the 0x20 bytes at `header` start an AKLZ file this game reads; sets
 * `size` to its decompressed size. */
static inline s32 skies_aklz_header(const u8 *header, s32 *size)
{
    union {
        u32 bits;
        f32 value;
    } version;

    if (skies_loader_be32(header + 4) != SKIES_AKLZ_MAGIC) {
        return 0;
    }
    if (header[0] != 'A' || header[1] != 'K' || header[2] != 'L' || header[3] != 'Z') {
        return 0;
    }
    version.bits = skies_loader_be32(header + 8);
    if (0.1f != version.value) {
        return 0;
    }
    *size = (s32)skies_loader_be32(header + 0xC);
    return 1;
}

/* The active list loader_step_all steps every frame. */
extern SkiesLoader *loader_list;

#endif
