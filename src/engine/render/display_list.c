/*
 * display_list: recording a model's draw into a display list and playing it back.
 *
 * A recording is a block of memory the caller gives: a file header ("NGDL") with the
 * offsets of up to two display lists (one for the opaque passes, one for the
 * translucent ones), then a list block ("NGGD") holding the list's address and
 * length, then the hardware display list itself, 32-byte aligned. display_list_open_recording or
 * display_list_open_first_recording opens a recording for a pass (draw_pass, which the model drawers
 * read to pick their strips), the model is drawn as usual, and display_list_close_recording closes it:
 * it pads the list and stores its offset in the header. display_list_play_block plays a recorded
 * block back.
 *
 * The functions are in retail address order (0x802A8ADC to 0x802A8F40) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source (docs/override-changes.md).
 */

#include "guest.h"
#include "render_state.h"

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;

/* A recording's header. */
typedef struct DisplayListFile {
    u32 tag;        /* "NGDL" */
    u32 field_04;
    u32 first_08;   /* the offset of the list block of passes 1 and 2, or 0xFFFFFFFF */
    u32 second_0C;  /* of passes 3 to 6 */
} DisplayListFile;

/* A list block: where its display list is. */
typedef struct DisplayListBlock {
    u32 tag;        /* "NGGD" */
    u32 count_04;
    u32 field_08;
    u32 field_0C;
    GuestPtr list_10;
    u32 length_14;
} DisplayListBlock;

/* The address and length words of a list block (+0x10). */
typedef struct DisplayListSpan {
    GuestPtr base_00;
    u32 length_04;
} DisplayListSpan;

extern s32 draw_pass;             /* the pass: 1 and 2 opaque, 3 to 6 translucent */
extern s32 loaded_projection;
extern s32 loaded_position_matrix;
extern u8 *display_list_memory;             /* the recording's memory, or null when none is open */
extern s32 display_list_memory_size;             /* and its size */
extern u8 *display_list_open_block;             /* the open list block */
extern DisplayListSpan *display_list_open_span; /* its address and length words */
extern DisplayListFile *display_list_header; /* the recording's header */
extern s32 display_list_drawn;             /* nonzero once something was drawn into the recording */

extern void DCFlushRange(void *start, u32 length);
extern void DCInvalidateRange(void *start, u32 length);
extern void fn_80251D80(u8 *start, s32 length);
extern u32 fn_80251E48(void);
extern void fn_80251F1C(const void *list, u32 length);
extern void view_load_projection_lit(void);
extern void block_fill_bytes(void *dst, int value, int count);

/* --- 0x802A8ADC: which pass a draw is in --- */

int display_list_current_pass(void) {
    return draw_pass;
}

/* --- 0x802A8AE4: play a recorded NGDL display list block --- */

/*
 * Override for src/matching/fn_802A8AE4.c (play a recorded NGDL display list block).
 * A recorded display list is an NGDL block in the render arena: an NGDG group whose
 * table at +0x10 holds the list's address and, once recording ends, its length, as
 * two 4-byte words (the same layout disc models use, which display_list_play_block also plays).
 * GXCallDisplayList (fn_80251F1C) gets the list as a host pointer from that guest
 * address; retail passes the word itself.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see docs/override-changes.md).
 */

void display_list_play_block(DisplayListFile *header) {
    DisplayListBlock *chunk;

    if (header->tag == 0x4E47444C) {
        view_load_projection_lit();

        if (header->first_08 != 0xFFFFFFFF) {
            chunk = (DisplayListBlock *)((char *)header + header->first_08);
            if (chunk->tag != 0x4E474744) {
                return;
            }
            fn_80251F1C(HOST(chunk->list_10), chunk->length_14);
        }

        if (header->second_0C != 0xFFFFFFFF) {
            chunk = (DisplayListBlock *)((char *)header + header->second_0C);
            if (chunk->tag != 0x4E474744) {
                return;
            }
            fn_80251F1C(HOST(chunk->list_10), chunk->length_14);
        }

        loaded_projection = 2;
        loaded_position_matrix = 5;
        render_state_current.current_48 = -1;
        render_state_current.palette_4C = -1;
    }
}

/* --- 0x802A8BA4: close a display list recording --- */

s32 display_list_close_recording(void)
{
    u32 count;
    u8 *cursor;
    u32 n;
    u8 *end;

    if (display_list_memory == 0) {
        draw_pass = 1;
        return 0;
    }
    display_list_open_span->length_04 = fn_80251E48();
    if (display_list_drawn == 0) {
        draw_pass = 1;
        return 0;
    }
    switch (draw_pass) {
    case 1:
    case 2:
        display_list_header->first_08 = display_list_open_block - display_list_memory;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        display_list_header->second_0C = display_list_open_block - display_list_memory;
        break;
    }

    count = 0x40 - (display_list_open_span->length_04 & 0x3F);
    cursor = ((u8 *)skies_host_address(display_list_open_span->base_00)) + display_list_open_span->length_04;
    for (n = 0; n < count; n++) {
        *cursor++ = 0;
    }
    DCFlushRange(((u8 *)skies_host_address(display_list_open_span->base_00)), display_list_open_span->length_04 + count);
    end = ((u8 *)skies_host_address(display_list_open_span->base_00)) + display_list_open_span->length_04 + count;
    draw_pass = 1;
    loaded_projection = 2;
    loaded_position_matrix = 5;
    render_state_current.palette_4C = render_state_current.current_48 = -1;
    return end - display_list_memory;
}

/* --- 0x802A8D64: open a display list recording --- */

/*
 * Override for src/matching/fn_802A8D64.c (open a display list recording).
 * A recorded display list is an NGDL block in the render arena: an NGDG group whose
 * table at +0x10 holds the list's address and, once recording ends, its length, as
 * two 4-byte words (the same layout disc models use, which display_list_play_block also plays).
 * The list's address goes into that word as a guest address; retail stores the
 * pointer, which on a 64-bit host fills both words.
 * The recorder is given the room left after the header, not retail's length, which
 * runs 0x20 bytes past it (harmless while console lists stay short of the end).
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see docs/override-changes.md).
 */

void display_list_open_recording(DisplayListFile *header, s32 size, s32 mode)
{
    u8 *table;
    DisplayListBlock *group;
    u32 slack;
    u8 *origin;
    u8 *base;
    u8 *buffer;
    u8 *aligned;

    loaded_projection = 2;
    loaded_position_matrix = 5;
    render_state_current.current_48 = -1;
    display_list_memory = (u8 *)header;
    display_list_memory_size = size;
    draw_pass = mode;
    if (header != 0 && size != 0) {
        display_list_header = header;
        header->tag = 0x4E47444C;
        header->second_0C = header->first_08 = -1;
        base = (u8 *)header;
        group = (DisplayListBlock *)(base + 0x10);
        display_list_open_block = (u8 *)group;
        group->tag = 0x4E474744;
        group->count_04 = 0;
        origin = (u8 *)group;
        table = (u8 *)group + 0x10;
        display_list_open_span = (DisplayListSpan *)table;
        buffer = table + 0x10;
        slack = (u32)(__UINTPTR_TYPE__)buffer & 0x1F;
        block_fill_bytes(buffer, 0, slack);
        aligned = buffer + slack;
        display_list_open_span->base_00 = GUEST(aligned);
        /* Retail passes size - (base - origin) - (aligned - origin), which reaches 0x20
         * bytes past the space the header was given; aurora's longer host lists can
         * reach that end, so the recorder gets the space that remains. */
        fn_80251D80(aligned, size - (s32)(aligned - base));
        render_state_current.current_48 = -1;
        display_list_drawn = 0;
    }
}

/* --- 0x802A8E50: open the first display list recording since the arena reset --- */

/*
 * Override for src/matching/fn_802A8E50.c (open the first display list recording since the arena reset).
 * A recorded display list is an NGDL block in the render arena: an NGDG group whose
 * table at +0x10 holds the list's address and, once recording ends, its length, as
 * two 4-byte words (the same layout disc models use, which display_list_play_block also plays).
 * The list's address goes into that word as a guest address; retail stores the
 * pointer, which on a 64-bit host fills both words.
 * The recorder is given the room left after the header, not retail's length, which
 * runs 0x20 bytes past it (harmless while console lists stay short of the end).
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see docs/override-changes.md).
 */

void display_list_open_first_recording(DisplayListFile *header, s32 size, s32 mode)
{
    u8 *table;
    DisplayListBlock *group;
    u32 slack;
    u8 *origin;
    u8 *base;
    u8 *buffer;
    u8 *aligned;

    loaded_projection = 2;
    loaded_position_matrix = 5;
    render_state_current.current_48 = -1;
    display_list_memory = (u8 *)header;
    display_list_memory_size = size;
    draw_pass = mode;
    if (header != 0 && size != 0) {
        DCInvalidateRange(header, size);
        display_list_header = header;
        header->tag = 0x4E47444C;
        header->second_0C = header->first_08 = -1;
        base = (u8 *)header;
        group = (DisplayListBlock *)(base + 0x10);
        display_list_open_block = (u8 *)group;
        group->tag = 0x4E474744;
        group->count_04 = 0;
        origin = (u8 *)group;
        table = (u8 *)group + 0x10;
        display_list_open_span = (DisplayListSpan *)table;
        buffer = table + 0x10;
        slack = (u32)(__UINTPTR_TYPE__)buffer & 0x1F;
        block_fill_bytes(buffer, 0, slack);
        aligned = buffer + slack;
        display_list_open_span->base_00 = GUEST(aligned);
        /* Retail passes size - (base - origin) - (aligned - origin), which reaches 0x20
         * bytes past the space the header was given; aurora's longer host lists can
         * reach that end, so the recorder gets the space that remains. */
        fn_80251D80(aligned, size - (s32)(aligned - base));
        render_state_current.current_48 = -1;
        display_list_drawn = 0;
    }
}

/* --- 0x802A8F40: note that something was drawn into the recording --- */

void display_list_note_drawn(int value) {
    display_list_drawn = value;
}
