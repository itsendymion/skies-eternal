/*
 * shadow_volume: draw an object tree's models as shadow volumes. Each model's
 * triangles are drawn twice in a flat dark colour, once subtracting with the front
 * faces culled and once adding with the back faces culled, so only where the volume
 * cuts the scene is left darker.
 *
 * The functions are in retail address order (0x802AC2F4 to 0x802AC5E8) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source (docs/override-changes.md).
 */

#include "guest.h"
#include "njobject.h"

typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;

typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;

typedef void (*ModelDrawer)(NjChunkModel *model);

extern GXColor shadow_volume_material_colour;
extern u32 chunk_draw_flags;
extern u32 frame_vertex_count;
extern u32 frame_loaded_vertex_count;
extern u32 frame_cpu_vertex_count;
extern u32 shadow_model_vertex_format;          /* the model's last vertex format */
extern const void *shadow_model_positions;  /* the model's positions */

extern void fn_8024DD6C(u32 value);
extern void fn_8024E478(u8 primitive, u8 format, u16 count);
extern void fn_8024E6DC(s32 mode);
extern void fn_8024F9A8(int channel, GXColor color);
extern void fn_80251A58(u32 type, u32 src, u32 dst, u32 op);
extern s32 cull_test_bounding_sphere(NjChunkModel *model);
extern void chunk_cpu_walk_tree_without_motion(NjObject *object, ModelDrawer drawer);
extern void tev_setup_untextured(s32 flag);
extern void vertex_desc_set_position(s32 mode);
extern void view_load_projection_lit(void);
extern void material_set_unlit_channels(s32 code, u32 kind, s32 mode);
extern void display_list_note_drawn(s32 value);
extern void skies_gx_set_host_array(s32 attribute, const void *base, u8 stride);

s32 shadow_volume_draw_model(NjChunkModel *model);
void shadow_volume_submit_triangles(s16 *vertices, const void *base, u32 count);

/* --- 0x802AC2F4: draw an object tree's models as shadow volumes --- */

void shadow_volume_draw_tree(NjObject *object) {
    chunk_cpu_walk_tree_without_motion(object, (ModelDrawer)shadow_volume_draw_model);
}

/* --- 0x802AC31C: draw a chunk model as a shadow volume --- */

/*
 * Override for src/matching/fn_802AC31C.c (draw a chunk model as a shadow volume): the
 * model (NJS_CNK_MODEL, model file data) keeps its retail 0x18-byte layout, so its
 * vertex and polygon list words are guest addresses (the POF0 relocation model_chunk_apply_pof0
 * stores them so), read through HOST(); the decomp's pointers moved the radius.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008.
 *
 * Sets the shadow colour (0x33, 0, 0, 0xFF); with clipping on (chunk_draw_flags 0x100) and
 * a positive radius, returns -1 when cull_test_bounding_sphere culls the model. Walks the vertex
 * chunks (counting vertices, remembering the positions of chunk 0x22 and the last
 * format), then draws the polygon list's 0x38 records twice: subtractive blend with
 * front culling, then additive with back culling; restores culling and returns 0.
 */

/* Shadow-volume draw: parse the vertex chunk list (counting vertices, remembering the
   position payload of chunk 0x22 and the last vertex format), then draw the s16 polygon
   list twice (subtractive blend / cull front, then additive blend / cull back) submitting
   every 0x38 record as GX_COLOR0A0-lit triangles, and finally restore cull mode 0. */

/* Vertex chunk walk: each chunk is a word of type (low byte), flags and size in words
   (high halfword) followed by a word of index offset / vertex count. The chunk head is
   the low halfword of the first word; its low byte is the chunk type. */
static inline void ParseCommands(u32 *list)
{
    u32 header;
    u32 *cursor;
    u32 arg;
    u32 count;
    u32 words;
    u32 format;
    s16 head;

    cursor = list;
    while (((header = *cursor) & 0xFF) != 0xFF) {
        words = header >> 16;
        arg = cursor[1];
        cursor += 2;
        count = arg >> 16;
        frame_loaded_vertex_count += count;
        format = header & 0x7FFF;
        frame_cpu_vertex_count += count;
        head = header;
        switch (head & 0xFF) {
        case 0x22:
            shadow_model_positions = cursor;
            break;
        }
        cursor += words - 1;
    }
    shadow_model_vertex_format = format;
}

/* Draw record header: the second halfword is the unsigned record length. */
static inline u32 RecordLength(const s16 *record)
{
    return ((const u16 *)record)[1];
}

static inline void DrawList(s16 *walker, u32 format, const void *positions)
{
    s16 count;
    s32 code;
    s16 skip;
    s16 word;
    u32 length;

    while ((word = *walker) != 0xFF) {
        code = word & 0xFF;
        if (code < 0x10) {
            walker += 2;
        } else if ((s16)code < 0x38) {
            skip = walker[1];
            walker += 2;
            walker += skip;
        } else {
            count = walker[2];
            length = RecordLength(walker);
            walker += 3;
            display_list_note_drawn(1);
            if ((s16)code == 0x38) {
                fn_8024DD6C(0);
                material_set_unlit_channels(code, format, 0);
                tev_setup_untextured(0);
                fn_8024F9A8(4, shadow_volume_material_colour);
                shadow_volume_submit_triangles(walker, positions, count);
            }
            walker += length - 1;
        }
    }
}

s32 shadow_volume_draw_model(NjChunkModel *model)
{
    u32 *list;
    s16 *entries;

    shadow_volume_material_colour.r = 0x33;
    shadow_volume_material_colour.g = 0;
    shadow_volume_material_colour.b = 0;
    shadow_volume_material_colour.a = 0xFF;

    if ((chunk_draw_flags & 0x100) && model->radius > 0.0f) {
        if (cull_test_bounding_sphere(model) != 0) {
            return -1;
        }
    }

    list = (u32 *)HOST(model->vlist);
    if (list != 0) {
        ParseCommands(list);
    }

    fn_80251A58(3, 1, 1, 0);
    fn_8024E6DC(1);
    entries = (s16 *)HOST(model->plist);
    if (entries != 0) {
        view_load_projection_lit();
        DrawList(entries, shadow_model_vertex_format, shadow_model_positions);
    }

    fn_80251A58(1, 1, 1, 0);
    fn_8024E6DC(2);
    entries = (s16 *)HOST(model->plist);
    if (entries != 0) {
        view_load_projection_lit();
        DrawList(entries, shadow_model_vertex_format, shadow_model_positions);
    }

    fn_8024E6DC(0);
    return 0;
}

/* --- 0x802AC5E8: submit a shadow volume's triangles --- */

/*
 * Override for src/matching/fn_802AC5E8.c (submit a shadow volume's triangles): the
 * position array is a model vertex chunk that the model converter put in host byte
 * order (src/formats/model_data.c), so it goes to GX through the bridge's host-order
 * entry point (skies_gx_set_host_array) rather than fn_8024DA00, which takes disc data
 * as big-endian. The indices go through the write-gather pipe as the wgpipe transform
 * would write them (skies_fifo_u16).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Sets the vertex descriptor for indexed positions (vertex_desc_set_position(3)), points GX_VA_POS
 * at the 12-byte positions, and submits `count` (14 bits) triangles' worth of three
 * s16 position indices each as one GX_TRIANGLES primitive; adds the index count to
 * frame_vertex_count.
 */

void shadow_volume_submit_triangles(s16 *vertices, const void *base, u32 count)
{
    u32 total;

    vertex_desc_set_position(3);
    skies_gx_set_host_array(9, base, 12);
    count &= 0x3FFFu;
    total = count * 3;
    fn_8024E478(0x90, 0, count * 3);
    do {
        skies_fifo_u16((short)(vertices[0]));
        skies_fifo_u16((short)(vertices[1]));
        skies_fifo_u16((short)(vertices[2]));
        vertices += 3;
    } while (--count != 0);
    frame_vertex_count += total;
}
