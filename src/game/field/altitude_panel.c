/*
 * altitude_panel: the altitude panel's sprite groups..
 */

#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct AltitudePanelDrawSprite {
    u8 pad_00[8];
    f32 base_08;
    u8 pad_0C[4];
    f32 y_10;
} AltitudePanelDrawSprite;

typedef struct AltitudePanelDrawItem {
    u8 pad_00[4];
    GuestPtr sprite_04;
    u8 pad_08[0x0C];
    f32 x_14;
    f32 y_18;
} AltitudePanelDrawItem;

typedef struct AltitudePanelDrawArg {
    AltitudePanelDrawItem *list;
    f32 x;
    f32 y;
    u32 flags;
    u32 mode;
    f32 scale_x;
    f32 scale_y;
} AltitudePanelDrawArg;

typedef struct AltitudePanelDrawRecord {
    s8 visible_00;
    u8 pad_01[3];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x18];
    f32 height_24;
    f32 span_28;
    u8 pad_2C[4];
    f32 offset_30;
} AltitudePanelDrawRecord;

typedef struct AltitudePanelDrawOwner {
    u8 pad_00[0x24];
    AltitudePanelDrawRecord *record_24;
    AltitudePanelDrawItem **items_28;
} AltitudePanelDrawOwner;

_Static_assert(__builtin_offsetof(AltitudePanelDrawItem, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(sizeof(AltitudePanelDrawItem) == 0x1C, "a sprite group is 0x1C bytes (sprite.h)");
_Static_assert(__builtin_offsetof(AltitudePanelDrawOwner, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(AltitudePanelDrawOwner, items_28) == 0x30, "task slot 1 is at host +0x30 (task.h)");

extern AltitudePanelDrawOwner *altitude_panel_node;

extern void sprite_group_draw_slot3(AltitudePanelDrawArg *arg);
extern void sprite_group_draw_slot2(AltitudePanelDrawArg *arg);
extern void sprite_group_draw_slot1(AltitudePanelDrawArg *arg);
extern void sprite_group_draw_slot0(AltitudePanelDrawArg *arg);
extern int sailing_panel_slide_step(unsigned char *state);
extern void altitude_panel_sprite_groups(void);

void altitude_panel_draw(void);
void altitude_panel_task_step(unsigned char *state);

/* --- 0x8016B1E4: draw the altitude panel's three sprite groups --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the groups are the sky HUD's retail data (SpriteGroup, sprite.h; curated as
 * words in config/data_layouts.json), so a group's entries word (+0x04) is a guest
 * address (guest.h), read through HOST(); the decomp's 8-byte pointer there moved the
 * origin it moves to host +0x1C. The task's record and group array stay where the decomp's
 * own declaration puts them (host +0x28 and +0x30, panel_task.h).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (task header).
 *
 * For each group shifts its origin by the record's position for the draw: group 1
 * also by the gauge's offset over its span, group 2 resizes its first entry's height
 * by the span, then draws it by the record's variant (sprite_group_draw_slot0, sprite_group_draw_slot1,
 * sprite_group_draw_slot2, sprite_group_draw_slot3) and restores the origin.
 */

/* A sprite group (SpriteGroup, sprite.h) in the sky HUD data: retail layout, its
 * entries word (+0x04) a guest address. */

/* The panel task (panel_task.h): host header, record and group array in slots 0 and 1. */

/*
 * altitude_panel_draw: draw the altitude panel.
 * Game: the altitude gauge at the left of the screen while sailing the world map: its
 *   frame, the ship marker that rises and falls with the ship's height, and the bar.
 * In: none (the panel task altitude_panel_node).
 * Out: nothing.
 * Side effects: draws the three sprite groups as described above. With --widescreen
 *   they are drawn at the wide frame's left side (skies_widescreen_pin; port only, off
 *   by default).
 * Confirmed: the opening replay's first sail (frames 34318-34999) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning".
 */
void altitude_panel_draw(void)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    AltitudePanelDrawArg arg;
    AltitudePanelDrawOwner *owner;
    AltitudePanelDrawRecord *record;
    AltitudePanelDrawSprite *sprite;
    f32 saved_x;
    f32 saved_y;
    f32 scaled;
    f32 amount;
    s32 i;

    for (i = 0; i < 3; i++) {
        owner = altitude_panel_node;
        arg.list = owner->items_28[i];
        saved_x = arg.list->x_14;
        saved_y = arg.list->y_18;
        arg.list->x_14 = owner->record_24->x_04 + saved_x;
        if (i == 1) {
            record = altitude_panel_node->record_24;
            arg.list->y_18 = (record->y_08 + altitude_panel_node->items_28[i]->y_18) -
                             record->height_24 * (record->offset_30 / record->span_28) -
                             record->height_24;
        } else if (i == 2) {
            sprite = (AltitudePanelDrawSprite *)HOST(arg.list->sprite_04);
            record = altitude_panel_node->record_24;
            scaled = 2.0f * record->span_28;
            amount = scaled * ((record->offset_30 + record->span_28) / scaled) / 2.0f;
            sprite->y_10 = sprite->base_08 - (1.0f + amount);
        } else {
            arg.list->y_18 = altitude_panel_node->record_24->y_08 + altitude_panel_node->items_28[i]->y_18;
        }
        arg.x = 0.001f * (f32)i + (-1.3f);
        arg.y = 1.0f;
        arg.flags = 0;
        arg.mode = 0;
        arg.scale_x = 1.0f;
        arg.scale_y = 1.0f;
        switch (altitude_panel_node->record_24->visible_00) {
        case 0:
            sprite_group_draw_slot0(&arg);
            break;
        case 1:
            sprite_group_draw_slot1(&arg);
            break;
        case 2:
            sprite_group_draw_slot2(&arg);
            break;
        case 3:
            sprite_group_draw_slot3(&arg);
            break;
        }
        arg.list->x_14 = saved_x;
        arg.list->y_18 = saved_y;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016B434: step the altitude panel's task --- */

/*
 * altitude_panel_task_step: step the altitude panel's task.
 *
 * Game: by the state byte (+0x19): 0 or 0xFE builds the sprite groups, 1 runs the slide
 *   (sailing_panel_slide_step) until it ends, 2 moves on, 0xFF marks the task finished (flag 0x40) and clears
 *   the panel pointer altitude_panel_node.
 * In: the task record.
 * Out: none.
 * Side effects: writes the task record and altitude_panel_node.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void altitude_panel_task_step(unsigned char *state) {
    switch (state[0x19]) {
    case 0:
    case 0xFE:
        altitude_panel_sprite_groups();
        state[0x19] = 1;
        *(float *)(state + 0x20) = -1.3f;
        break;
    case 1:
        if (sailing_panel_slide_step(state) == 0) {
            state[0x19] = 2;
        }
        break;
    case 2:
        state[0x19] = 0xFF;
        break;
    case 0xFF:
        state[0x18] |= 0x40;
        if ((*(unsigned char * *)&altitude_panel_node) != 0) {
            (*(unsigned char * *)&altitude_panel_node) = 0;
        }
        break;
    default:
        break;
    }
}
