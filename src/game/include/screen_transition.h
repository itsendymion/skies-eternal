/*
 * The screen-transition module's render state screen_transition_render (0x98 retail bytes, .bss)
 * and the capture texture it registers (overrides of screen_transition_create_capture and screen_transition_swirl).
 * screen_transition_create_capture allocates the 1 MiB texel buffer (+0x34), creates the texture (id +0x38,
 * descriptor +0x50, 12-byte name record +0x3C) and loads its one-entry texture list
 * (+0x48); screen_transition_swirl selects the list and copies the frame into the cached texture's
 * texels; screen_transition_release releases it.
 *
 * The block's host layout is the generated one (config/retail_data.json, from
 * screen_transition_release's view, which the plain units screen_transition_release, screen_transition_start_wave, screen_transition_task and
 * screen_transition_grid_draw share): the texel buffer is a host pointer at host +0x38, so the id is
 * at host +0x40 and the retail bytes from +0x3C on sit 8 bytes later (host +0x44 ..
 * +0xA0). The name record, the list and the descriptor inside them keep their retail
 * shape: the texture cache reads lists as {entries, count} with 12-byte name records
 * (texture_list_load_all, render_texture_select_list, render_texture_invalidate_entry), the descriptor as render_texture_fill_descriptor fills it,
 * and the name record's +0x08 word as the 0x18-byte cache record (render_texture_bind_record_to_entry), whose
 * +0x0C word is its 0x48-byte slot: the key, then the retail 0x40-byte texture
 * (render_texture_init_gx_object). So those pointer words hold guest addresses (guest.h); the decomp's
 * views gave them 8-byte pointers, which put the list at host +0x58 in one unit and
 * +0x50 in the other, and ran the descriptor past the 0xA0-byte block.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Plain C types only.
 */

#ifndef SKIES_OVERRIDE_SCREEN_TRANSITION_H
#define SKIES_OVERRIDE_SCREEN_TRANSITION_H

#include "guest.h"

/* A texture list, retail layout: the name records' guest address and their count. */
typedef struct ScreenTransitionList {
    GuestPtr entries_00;
    unsigned int count_04;
} ScreenTransitionList;

/* A texture name record (render_texture_fill_name), retail layout. */
typedef struct ScreenTransitionName {
    GuestPtr descriptor_00;
    unsigned int flags_04;
    GuestPtr record_08;            /* the cache record once loaded (render_texture_bind_record_to_entry) */
} ScreenTransitionName;

/* A texture cache record, retail layout (render_texture_bind_by_key, render_texture_bind_record_to_entry). */
typedef struct ScreenTransitionCacheRecord {
    unsigned char pad_00[0x0C];
    GuestPtr slot_0C;
    unsigned char pad_10[0x08];
} ScreenTransitionCacheRecord;

/* A cache slot, retail layout: the key, then the 0x40-byte texture (render_texture_init_gx_object). */
typedef struct ScreenTransitionSlot {
    unsigned int key_00;
    unsigned int format_04;
    unsigned char pad_08[0x08];
    unsigned int width_10;
    unsigned int height_14;
    unsigned char pad_18[0x08];
    GuestPtr pixels_20;
    unsigned char object_24[0x24];
} ScreenTransitionSlot;

/* screen_transition_render at its host layout (config/retail_data.json). */
typedef struct ScreenTransitionRender {
    unsigned int flags_00;
    unsigned char state_04[0x28];  /* render context (draw_context_push) */
    int error_2C;
    unsigned char pad_30[4];
    void *resource_34;             /* texels: a host pointer, as screen_transition_release frees it */
    int id_38;                     /* texture id (texture_cache_next_serial) */
    ScreenTransitionName registration_3C;
    ScreenTransitionList list_48;
    unsigned char descriptor_50[0x48]; /* texture descriptor (render_texture_fill_descriptor) */
} ScreenTransitionRender;

_Static_assert(sizeof(ScreenTransitionList) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(ScreenTransitionName) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(ScreenTransitionCacheRecord) == 0x18, "cache records are 0x18 bytes");
_Static_assert(sizeof(ScreenTransitionSlot) == 0x48, "cache slots are 0x48 bytes");
_Static_assert(__builtin_offsetof(ScreenTransitionSlot, pixels_20) == 0x20, "texels at slot +0x20 (texture +0x1C)");
_Static_assert(__builtin_offsetof(ScreenTransitionRender, resource_34) == 0x38, "texels at host +0x38 (retail_data.json)");
_Static_assert(__builtin_offsetof(ScreenTransitionRender, id_38) == 0x40, "texture id at host +0x40");
_Static_assert(__builtin_offsetof(ScreenTransitionRender, registration_3C) == 0x44, "retail +0x3C at host +0x44");
_Static_assert(__builtin_offsetof(ScreenTransitionRender, list_48) == 0x50, "retail +0x48 at host +0x50");
_Static_assert(__builtin_offsetof(ScreenTransitionRender, descriptor_50) == 0x58, "retail +0x50 at host +0x58");
_Static_assert(sizeof(ScreenTransitionRender) == 0xA0, "screen_transition_render's host size (retail_data.json)");

extern ScreenTransitionRender screen_transition_render;

#endif
