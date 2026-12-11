/*
 * model_draw: the plain model draw, and coloured screen rectangles.
 *
 * model_draw_with_staged_command draws a model with a staged renderer command; the actor and route
 * object drawers (actor_draw.c) end in it when a model has no motion. screen_rect_draw_gradient
 * and screen_rect_draw_flat draw untextured screen rectangles (fades, backdrops).
 */

#include "guest.h"

typedef float f32;

typedef signed short s16;
typedef unsigned int u32;

typedef struct RectangleCorner {
    f32 x;
    f32 y;
} RectangleCorner;

typedef struct RectanglePacket {
    RectangleCorner *points;
    u32 *colors;
    int flags;
    int count;
} RectanglePacket;

extern f32 texture_lod_bias_levels[];
extern char deferred_model_script_vector[];
extern int model_lod_control_args[];
extern int actor_draw_state_latched;
extern int model_draw_current_handle;

extern void sprite_draw_polygon(RectanglePacket *packet, int count, int flags, f32 arg3);
extern void frame_callbacks_run_2_and_5(void *arg0);
extern void frame_callbacks_run_0_and_3(void *arg0);
extern int model_chunk_skip_ninja_header(GuestPtr *handle);
extern void render_command_run_00000080(void *arg0, int arg1);
extern void render_command_run_00000040(void *arg0, int arg1);
extern void render_command_run_00000020(void *arg0, int arg1);
extern void render_command_run_00000010(void *arg0, int arg1);
extern void deferred_record_model(int handle, void *vector);
extern f32 screen_depth_map_range(f32 depth);
extern void render_set_lod_controls(f32 arg0, int arg1, int arg2, int arg3);
extern void material_set_lod_hook(void (*callback)(int));

void model_draw_pass_level_to_renderer(int index);
void model_draw_install_default_config(void);
void model_draw_with_staged_command(int arg0, int arg1);
void screen_rect_draw_gradient(u32 *arg0, int arg1_wide, int arg2_wide, int arg3_wide, int arg4_wide, f32 arg5);
void screen_rect_draw_flat(u32 arg0, int arg1_wide, int arg2_wide, int arg3_wide, int arg4_wide, f32 arg5);
int colour_is_translucent(u32 value);

/* --- 0x801E4C2C: pass a level of texture_lod_bias_levels and the configured three words to the renderer --- */

void model_draw_pass_level_to_renderer(int index) {
    int *args = model_lod_control_args;
    f32 value = texture_lod_bias_levels[index];

    render_set_lod_controls(
        value,
        args[0],
        args[1],
        args[2]
    );
}

/* --- 0x801E4C70: install the default configuration of model_draw_pass_level_to_renderer and register it --- */

/*
 * Installs the default {1, 1, 0} configuration for model_draw_pass_level_to_renderer and
 * registers that callback through material_set_lod_hook.
 */
void model_draw_install_default_config(void) {
    model_lod_control_args[0] = 1;
    model_lod_control_args[1] = 1;
    model_lod_control_args[2] = 0;
    material_set_lod_hook(model_draw_pass_level_to_renderer);
}

/* --- 0x801E4CB0: draw a model with a staged renderer command --- */

/*
 * Departure from the decomp: the handle is the actor's +0xE4 word, a guest address (decision 0009);
 * model_chunk_skip_ninja_header steps it in place as one, and the registry hooks (frame_callbacks_run_0_and_3,
 * frame_callbacks_run_2_and_5) and the renderer stages (render_command_run_00000020 .. render_command_run_00000040, whose overrides
 * take `void *`) get the host pointer. deferred_record_model takes the guest address too.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Records the handle in model_draw_current_handle, steps it over a Ninja chunk header, shifts kinds
 * 5 and up down by 5 unless actor_draw_state_latched is -1, runs the leave hooks, then kind 0..3
 * through its renderer command (0x20, 0x10, 0x80, 0x40) or kinds 5..8 as a recorded
 * display list (deferred_record_model with deferred_model_script_vector), and runs the enter hooks.
 */

/*
 * Runs the model render command selected by kind for a handle, between the
 * registry hooks 0/3 and 2/5. Kinds 5..8 use the deferred_model_script_vector vector.
 */
void model_draw_with_staged_command(int arg0, int arg1) {
    GuestPtr local = arg1;

    model_draw_current_handle = arg1;
    model_chunk_skip_ninja_header(&local);
    /* Shift kinds >= 5 down unless the actor_draw_state_latched sentinel is -1. */
    if ((arg0 & 0x7F) >= 5 && actor_draw_state_latched != -1) {
        arg0 -= 5;
    }
    frame_callbacks_run_0_and_3(HOST(local));

    switch (arg0 & 0x7F) {
    /* Commands 0x20, 0x10, 0x80 and 0x40 through scene_render_layered_pass. */
    case 0:
        render_command_run_00000020(HOST(local), arg0);
        break;
    case 1:
        render_command_run_00000010(HOST(local), arg0);
        break;
    case 2:
        render_command_run_00000080(HOST(local), arg0);
        break;
    case 3:
        render_command_run_00000040(HOST(local), arg0);
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        deferred_record_model(local, deferred_model_script_vector);
        break;
    }

    frame_callbacks_run_2_and_5(HOST(local));
}

/* --- 0x801E4DA0: draw a screen rectangle with four corner colours --- */

/*
 * Draws a screen rectangle with four corner colours (TL, TR, BL, BR) as an
 * untextured polygon at a depth mapped by screen_depth_map_range.
 */
void screen_rect_draw_gradient(u32 *arg0, int arg1_wide, int arg2_wide, int arg3_wide, int arg4_wide, f32 arg5) { s16 arg1 = (s16)arg1_wide; s16 arg2 = (s16)arg2_wide; s16 arg3 = (s16)arg3_wide; s16 arg4 = (s16)arg4_wide; /* skies: narrowed on entry, as on PowerPC */
    RectanglePacket packet;
    u32 colors[4];
    RectangleCorner points[4];

    if (arg1 < 0) {
        arg1 = 0;
    } else if (arg1 > 640) {
        arg1 = 640;
    }

    /* Retail bug: this clamp writes arg1 and never clamps arg3. */
    if (arg3 < 0) {
        arg1 = 0;
    } else if (arg3 > 640) {
        arg1 = 640;
    }

    if (arg2 < 0) {
        arg2 = 0;
    } else if (arg2 > 480) {
        arg2 = 480;
    }

    if (arg4 < 0) {
        arg4 = 0;
    } else if (arg4 > 480) {
        arg4 = 480;
    }

    packet.points = points;
    packet.colors = colors;
    packet.flags = 0;
    packet.count = 4;

    packet.points[0].x = arg1;
    packet.points[0].y = arg2;
    packet.colors[0] = arg0[0];

    packet.points[1].x = arg3;
    packet.points[1].y = arg2;
    packet.colors[1] = arg0[1];

    packet.points[2].x = arg3;
    packet.points[2].y = arg4;
    packet.colors[2] = arg0[3];

    packet.points[3].x = arg1;
    packet.points[3].y = arg4;
    packet.colors[3] = arg0[2];

    sprite_draw_polygon(&packet, 4, 0, screen_depth_map_range(arg5));
}

/* --- 0x801E4F88: draw a single-colour rectangle --- */

/* Draws a single-colour rectangle through screen_rect_draw_gradient. */
void screen_rect_draw_flat(u32 arg0, int arg1_wide, int arg2_wide, int arg3_wide, int arg4_wide, f32 arg5) { s16 arg1 = (s16)arg1_wide; s16 arg2 = (s16)arg2_wide; s16 arg3 = (s16)arg3_wide; s16 arg4 = (s16)arg4_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 colors[4];

    colors[3] = arg0;
    colors[2] = arg0;
    colors[1] = arg0;
    colors[0] = arg0;

    screen_rect_draw_gradient(colors, arg1, arg2, arg3, arg4, arg5);
}

/* --- 0x801E4FBC: whether a colour is translucent --- */

/* Returns 1 when the colour's top byte is not 0xFF (translucent), else 0. */
int colour_is_translucent(u32 value) {
    u32 high = value >> 24;

    return ((0xFF - high) | (high - 0xFF)) >> 31;
}
