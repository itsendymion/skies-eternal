/*
 * The quad draws sprite_group_draw_quads, sprite_group_draw_quads_state and sprite_group_draw_quads_state2 share (their wrappers
 * sprite_group_draw_quads_default, sprite_group_draw_quads_state_default and sprite_group_draw_quads_state2_default pass the capture texture list default_texture_list).
 * Each draws every entry of a sprite group as one textured quad, straight to GX
 * (primitive_textured_strip_2d), with the texture bound through the list. porting rules: "ABI and data
 * assumptions to preserve now" (see docs/override-changes.md); Decision 0008.
 *
 * - The group is a sprite group in retail layout (sprite.h): its texture records
 *   (+0x00) and entries (+0x04) are guest addresses. The decomp's view declared them
 *   pointers, which on the host read the two words as one address.
 * - The texture list default_texture_list (8 bytes), its name record (12 bytes) and the cache's
 *   0x18-byte record keep their retail layout (config/data_layouts.json; capture_copy_frame,
 *   capture_find_or_setup_texture), so list -> name record (+0x00) -> cache record (+0x08) -> slot (+0x0C)
 *   are guest addresses. The slot's first word is the texture key render_texture_bind_by_key binds
 *   (a u32, as its override takes it).
 *
 * Plain C types from sprite.h only.
 */

#ifndef SKIES_OVERRIDE_SPRITE_QUADS_H
#define SKIES_OVERRIDE_SPRITE_QUADS_H

#include "sprite.h"

typedef struct SpriteQuadVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} SpriteQuadVertex;

/* A texture list: its name records and their count (render_texture_select_list). */
typedef struct SpriteQuadList {
    GuestPtr names_00;
    s32 count_04;
} SpriteQuadList;

typedef struct SpriteQuadName {
    u32 name_00;
    u32 attributes_04;
    GuestPtr record_08;
} SpriteQuadName;

typedef struct SpriteQuadCacheRecord {
    u8 pad_00[0x0C];
    GuestPtr slot_0C;
    u8 pad_10[0x08];
} SpriteQuadCacheRecord;

_Static_assert(sizeof(SpriteQuadVertex) == 0x18, "sprite_vertices's vertices are 0x18 bytes");
_Static_assert(sizeof(SpriteQuadList) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(SpriteQuadName) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(SpriteQuadCacheRecord) == 0x18, "cache records are 0x18 bytes");

extern SpriteQuadVertex sprite_vertices[4];

extern s32 route_transition_is_active(void);
extern s32 render_texture_select_list(void *resource);
extern s32 render_texture_bind_by_key(u32 key);
extern f32 screen_depth_map_range(f32 depth);
extern void packed_colour_scale_bytes(u32 color, u8 *out, f32 rgb, f32 alpha);
extern void primitive_textured_strip_2d(const void *vertices, s32 count, s32 enabled);

/* Binds the list's texture, then draws each entry of `group` at depth
 * screen_depth_map_range(z + step * i), its colour scaled by rgb and alpha (packed_colour_scale_bytes) for the
 * draw and restored after it. */
static inline void sprite_quads_draw(SpriteGroup *group, SpriteQuadList *list, u32 flags, f32 z, f32 step,
                                     f32 rgb, f32 alpha)
{
    SpriteQuadCacheRecord *texture;
    SpriteQuadVertex *out;
    SpriteTexture *source;
    SpriteEntry *model;
    u8 bytes[4];
    u32 color;
    u32 old;
    s32 i;
    f32 depth;

    texture = HOST(((SpriteQuadName *)HOST(list->names_00))->record_08);
    render_texture_select_list(list);
    render_texture_bind_by_key(*(u32 *)HOST(texture->slot_0C));
    out = sprite_vertices;
    for (i = 0; (u32)i < group->count_08; ++i) {
        depth = screen_depth_map_range(z + step * (f32)i);
        model = (SpriteEntry *)HOST(group->entries_04) + i;
        old = model->color_14;
        source = (SpriteTexture *)HOST(group->textures_00) + model->texture_00;
        packed_colour_scale_bytes(old, bytes, rgb, alpha);
        color = ((u32)bytes[0] << 24) + ((u32)bytes[1] << 16) + ((u32)bytes[2] << 8) + bytes[3];
        model->color_14 = color;
        out[0].x = group->origin_x_14 + model->x0_04;
        out[0].y = group->origin_y_18 + model->y0_08;
        out[0].z = depth;
        out[0].u = source->u0_04;
        out[0].v = source->v0_08;
        out[0].color = model->color_14;
        out[2].x = group->origin_x_14 + model->x1_0C;
        out[2].y = out[0].y;
        out[2].z = depth;
        out[2].u = source->u1_0C;
        out[2].v = out[0].v;
        out[2].color = out[0].color;
        out[3].x = out[2].x;
        out[3].y = group->origin_y_18 + model->y1_10;
        out[3].z = depth;
        out[3].u = out[2].u;
        out[3].v = source->v1_10;
        out[3].color = out[0].color;
        out[1].x = out[0].x;
        out[1].y = out[3].y;
        out[1].z = depth;
        out[1].u = out[0].u;
        out[1].v = out[3].v;
        out[1].color = out[0].color;
        primitive_textured_strip_2d(out, 4, (s32)flags);
        model->color_14 = old;
    }
}

#endif
