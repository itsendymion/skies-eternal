/*
 * A menu window's animation record (0x6C bytes, retail layout: floats, flags and
 * counters, no addresses). Every menu node keeps one at payload +0x08 (MenuPayload,
 * menu_payload.h); the save, shop and level-up screens allocate their own (0x6C).
 *
 * The window sits at (x, y) and slides to (target_x, target_y) by (step_x, step_y) a
 * frame for slide_frames frames (panel_record_start_two_axis sets them up,
 * panel_record_step moves it). It opens by growing half_width/half_height to 12/4 and
 * closes by shrinking them to 0 (panel_record_step_size), brightening from 0.7 to 1.0 or
 * dimming back as it does when dims is set (panel_record_step_size_and_brightness); visible
 * follows. The brightness is the colour scale the node's sprites are drawn with
 * (menu_node_draw_sprite_layers passes it as sprite_group_draw_quads_default's rgb).
 * panel_record_update_corners derives the right-hand corners from the centre and half
 * size. Each frame waits out delay, then runs state (panel_record_step's switch: 5-8
 * grow, slide and shrink; 10-13 shrink, slide and grow; 15-16 slide; 20-26 size only), playing
 * slide_sound (an index into the menu sound table, -1 for none) when a slide starts.
 * Evidence: panel_records.c and the decomp for panel_record_finish_animation ..
 * panel_record_step_size_and_brightness. The fields named unknown_* are
 * not understood yet.
 */

#ifndef SKIES_PANEL_RECORD_H
#define SKIES_PANEL_RECORD_H

typedef struct PanelRecord {
    int unknown_00;
    float x;                        /* +0x04: the centre */
    float y;                        /* +0x08 */
    float target_x;                 /* +0x0C: where the slide ends */
    float target_y;                 /* +0x10 */
    float step_x;                   /* +0x14: added each frame of the slide */
    float step_y;                   /* +0x18 */
    float half_width;               /* +0x1C: 0 closed, 12 open */
    float half_height;              /* +0x20: 0 closed, 4 open */
    float top_right_x;              /* +0x24: x + half_width */
    float top_right_y;              /* +0x28: y - half_height */
    float bottom_right_x;           /* +0x2C: x + half_width */
    float bottom_right_y;           /* +0x30: y + half_height */
    float brightness;               /* +0x34: 0.7 closed, 1.0 open, when dims is set */
    float unknown_38;
    int unknown_3C;
    unsigned char dims;             /* +0x40: opening and closing change the brightness */
    unsigned char visible;          /* +0x41 */
    unsigned short slide_frames;    /* +0x42: frames of the slide left */
    unsigned short delay;           /* +0x44: frames to wait before the state runs */
    unsigned short state;           /* +0x46 */
    short slide_sound;              /* +0x48 */
    unsigned char unknown_4A[0x6C - 0x4A];
} PanelRecord;

_Static_assert(__builtin_offsetof(PanelRecord, brightness) == 0x34, "the brightness is +0x34");
_Static_assert(__builtin_offsetof(PanelRecord, dims) == 0x40, "the dimming flag is +0x40");
_Static_assert(__builtin_offsetof(PanelRecord, slide_sound) == 0x48, "the slide sound is +0x48");
_Static_assert(sizeof(PanelRecord) == 0x6C, "a panel record is 0x6C bytes");

#endif
