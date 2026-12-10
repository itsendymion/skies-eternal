/*
 * The "Eff_ScreenFX1" render record (overrides of screen_effect_snapshot_params, screen_fx1_overlay_step,
 * screen_fx1_draw_capture and screen_fx1_capture). screen_fx1_handler allocates it at retail's 0x90 bytes for
 * the actor (+0x25C) and hands it to the overlay task (slot 0); screen_effect_snapshot_params fills it
 * from the field record, screen_fx1_draw_capture builds the capture texture in it and draws it,
 * screen_fx1_capture captures the frame into its texels and screen_fx1_overlay_step releases it.
 *
 * It keeps its retail layout: the decomp's views gave it 8-byte pointers, which on
 * the host moved every field after +0x24 past the 0x90-byte block, and the texture
 * list at +0x3C goes to the texture cache (render_texture_select_list, render_texture_invalidate_entry, render_texture_upload_texels,
 * render_texture_release_list), which reads lists in retail layout: {entries, count} with the 12-byte
 * name record's guest address. So the two texel buffers and the list's entries word
 * hold guest addresses (guest.h), and the name record's +0x08 word holds the cache
 * record's guest address (texture_cache_create_empty).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 */
#ifndef SKIES_OVERRIDE_SCREEN_FX_H
#define SKIES_OVERRIDE_SCREEN_FX_H

#include "guest.h"

/* A texture list, retail layout: the entries' guest address and the count. */
typedef struct ScreenFxList {
    GuestPtr entries_00;
    unsigned int count_04;
} ScreenFxList;

typedef struct ScreenFxRecord {
    unsigned int flags_00;        /* 1 blend with the previous frame, 2 render context,
                                     4 blend mode, 8 grey */
    unsigned int status_04;       /* 1 once the texture is built */
    unsigned int frame_08;        /* screen_fx1_overlay_step's state test */
    short width_0C;
    short height_0E;
    unsigned int count_10;
    float scale_14;               /* screen_fx1_overlay_step's quad depth */
    float scale_18;               /* screen_fx1_draw_capture's quad depth */
    short value_1C;
    short value_1E;
    unsigned int color_20;
    GuestPtr buffer_24;           /* texels, width * height RGB5A3 */
    GuestPtr previous_28;         /* the previous frame's texels (flag 1) */
    int resource_2C;              /* texture id (texture_cache_next_serial) */
    unsigned int registration_30[3]; /* the list's name record (render_texture_fill_name) */
    ScreenFxList list_3C;
    unsigned char descriptor_44[0x44]; /* texture descriptor (render_texture_fill_descriptor) */
    unsigned int mode_88;         /* draw mode (primitive_textured_strip_2d) */
    float value_8C;
} ScreenFxRecord;

_Static_assert(__builtin_offsetof(ScreenFxRecord, buffer_24) == 0x24, "texels at retail +0x24");
_Static_assert(__builtin_offsetof(ScreenFxRecord, list_3C) == 0x3C, "texture list at retail +0x3C");
_Static_assert(__builtin_offsetof(ScreenFxRecord, mode_88) == 0x88, "draw mode at retail +0x88");
_Static_assert(sizeof(ScreenFxRecord) == 0x90, "screen_fx1_handler allocates the record at 0x90 bytes");

#endif
