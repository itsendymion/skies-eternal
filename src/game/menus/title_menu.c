/*
 * title_menu: the start-up sequence and the title screen's menu.
 *
 * Both are tasks made with task_set_task whose state is the task's first slot.
 * 0x801D8B2C to 0x801D8D18: the start-up sequence (task lbl_80347654, state
 *   lbl_80347650): startup_sequence_step steps it, startup_sequence_result reads its result.
 * 0x801D8D3C to 0x801D9508: the title menu (task lbl_80347660, state lbl_8034765C):
 *   title_menu_step steps it, title_menu_setup sets it up, title_menu_input reads the pad and
 *   moves the selection over the enabled entries, title_menu_draw_entries advances the fades and
 *   draws the three entries. title_menu_choice gives the choice.
 */

#include "task.h"
#include "pad_record.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef unsigned short u16;
typedef signed char s8;
typedef short s16;

/* The start-up sequence's state: 12 bytes. */
typedef struct StartupState {
    u8 state;
    u8 pad_01[3];
    s32 value;      /* the result startup_sequence_result returns once the task reaches state 7 */
    u8 pad_08[4];
} StartupState;

typedef struct FadeValues {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} FadeValues;

typedef struct Fade {
    u32 flags;
    FadeValues source;
    FadeValues target;
    FadeValues input;
    FadeValues current;
    u32 duration;
    u32 elapsed;
    s32 delay;
} Fade;

typedef struct TitleControls {
    u8 flags_00;
    s8 selector;
    u8 ready_02;
    s8 field_03;
    s8 field_04;
    s8 state;
    s8 enabled[3];
    u8 mode_09;
    u8 mode_0A;
    u8 mode_0B;
    s32 field_0C;
    s16 selector_max;
    u16 selector_state;
} TitleControls;

/* The title menu's state: 0x248 bytes. */
typedef struct TitleMenu {
    TitleControls controls;
    Fade primary;
    Fade records_a[3];
    Fade records_b[3];
    u32 tick;
} TitleMenu;

extern u8 lbl_802F8CF0[];
extern u8 lbl_802F8D40[];
extern u8 lbl_802F8D90[];
extern u8 lbl_802F8E80[];
extern f32 lbl_80311DF0[3];
extern s32 card_menu_result;
extern s32 screen_fading;
extern void* task_layer4;
extern StartupState *lbl_80347650;
extern SkiesTask *lbl_80347654;
extern int lbl_80347658;
extern TitleMenu *lbl_8034765C;
extern SkiesTask *lbl_80347660;
extern char lbl_8034BE48;
extern f32 lbl_8034BE50;

extern void card_menu_open_to_load(void* owner, s32 value);
extern s32 memory_card_service_channel(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern int disc_change_directory(char* path);
extern void disc_change_to_saved_directory(void);
extern void stepped_values_advance_four(void*);
extern void stepped_values_start_four(void *record, u32 duration, s32 delay, f32 start_x, f32 start_y, f32 start_z, f32 start_w, f32 end_x, f32 end_y, f32 end_z, f32 end_w);
extern void stepped_values_start_one(void *record, u32 duration, s32 delay, f32 start, f32 end);
extern void *arena_allocate_tracked(s32 size);
extern int sound_effect_play(int,int,int);
extern SkiesTask *task_set_task(void *owner, void (*callback)(void));
extern void capture_release_texture(void);
extern void capture_find_or_setup_texture(s32 value);
extern f32 title_submit_sprite(void*, f32, f32, f32, f32, s32, s32);
extern void* memset(void* dest, s32 value, u32 size);

void startup_task_make(void);
void startup_sequence_step(void);
s32 startup_sequence_result(void);
void title_menu_request_end(void);
void title_menu_make_task(void);
void title_menu_step(void);
s32 title_menu_choice(void);
void title_menu_setup(void);
int title_menu_input(void);
void title_menu_draw_entries(void);

/* --- 0x801D8B2C: make the start-up task --- */

void startup_task_make(void) {
    StartupState *result;

    lbl_80347654 = task_set_task(task_layer4, startup_sequence_step);
    lbl_80347654->slots[0] = arena_allocate_tracked(sizeof(StartupState));
    ((StartupState *)lbl_80347654->slots[0])->state = 0;
    result = lbl_80347654->slots[0];
    lbl_80347650 = result;
    memset(result, 0, sizeof(StartupState));
}

/* --- 0x801D8B94: step the start-up sequence --- */

void startup_sequence_step(void) {
    SkiesTask *task;

    task = lbl_80347654;
    switch (task->state) {
    case 0:
    case 0xFE:
        disc_change_directory(&lbl_8034BE48);
        capture_find_or_setup_texture(0);
        lbl_80347650->state = 0;
        fade_set_black_now();
        task->state = 3;
        break;
    case 1:
        fade_start_from_black(lbl_8034BE50);
        task->state = 2;
        break;
    case 2:
        if (screen_fading != 1) {
            task->state = 3;
        }
        break;
    case 3:
        card_menu_open_to_load(task_layer4, 1);
        task->state = 4;
        break;
    case 4:
        if (card_menu_result != 0) {
            if (card_menu_result == 1) {
                ((StartupState *)task->slots[0])->value = 0;
            } else {
                ((StartupState *)task->slots[0])->value = 1;
            }
            task->state = 7;
        }
        break;
    case 5:
        fade_start_to_black(lbl_8034BE50);
        task->state = 6;
        break;
    case 6:
        if (screen_fading != 1) {
            task->state = 7;
        }
        break;
    case 7:
        capture_release_texture();
        disc_change_to_saved_directory();
        task->state = 8;
        break;
    case 8:
    case 0xFF:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x801D8D18: the start-up sequence's result, or -1 --- */

s32 startup_sequence_result(void) {
    if (lbl_80347654->state == 7) {
        return ((StartupState *)lbl_80347654->slots[0])->value;
    }
    return -1;
}

/* --- 0x801D8D3C: ask the title menu to end --- */

void title_menu_request_end(void) {
    if (lbl_80347660 != 0) {
        lbl_80347660->state = 10;
    }
}

/* --- 0x801D8D54: make the title menu task --- */

void title_menu_make_task(void) {
    TitleMenu *result;

    lbl_80347660 = task_set_task(task_layer4, title_menu_step);
    lbl_80347660->slots[0] = arena_allocate_tracked(sizeof(TitleMenu));
    ((TitleMenu *)lbl_80347660->slots[0])->controls.flags_00 = 0;
    result = lbl_80347660->slots[0];
    lbl_8034765C = result;
    memset(result, 0, sizeof(TitleMenu));
}

/* --- 0x801D8DBC: step the title menu --- */

void title_menu_step(void) {
    SkiesTask *task = lbl_80347660;
    u16 run_cleanup = 1;

    switch (task->state) {
    case 0:
    case 0xfe:
        title_menu_setup();
        task->state = 1;
        run_cleanup = 0;
        break;
    case 1:
    case 3:
    case 4:
        task->state = 5;
        /* fallthrough */
    case 5:
        if (title_menu_input() >= 0) {
            task->state = 8;
        }
        break;
    case 8:
    case 9:
        task->state = 10;
        break;
    case 10:
        task->state = 11;
        run_cleanup = 0;
        break;
    case 11:
    case 0xff:
        task->flags |= 0x40;
        lbl_80347660 = 0;
        run_cleanup = 0;
        break;
    default:
        run_cleanup = 0;
        break;
    }

    if (run_cleanup == 1) {
        title_menu_draw_entries();
    }
    lbl_8034765C->tick++;
}

/* --- 0x801D8EE8: the title menu's choice --- */

s32 title_menu_choice(void) {
    if (lbl_80347660->state == 10) {
        return ((TitleMenu *)lbl_80347660->slots[0])->controls.selector;
    }
    return ((TitleMenu *)lbl_80347660->slots[0])->controls.state;
}

/* --- 0x801D8F18: set the title menu up --- */

void title_menu_setup(void) {
    s32 i;

    lbl_8034765C->controls.flags_00 = 0;
    lbl_8034765C->controls.selector = 0;
    lbl_8034765C->controls.ready_02 = 0;
    lbl_8034765C->controls.field_03 = 0;
    lbl_8034765C->controls.field_04 = 0;
    lbl_8034765C->controls.state = -1;
    lbl_8034765C->controls.field_0C = -1;
    lbl_8034765C->tick = 0;
    stepped_values_start_four(&lbl_8034765C->primary, 10, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    for (i = 0; i < 3; i++) {
        stepped_values_start_four(&lbl_8034765C->records_a[i], 10, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        stepped_values_start_four(&lbl_8034765C->records_b[i], 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        lbl_80311DF0[i] = 1.0f;
    }

    if (memory_card_service_channel() == 1) {
        lbl_8034765C->controls.field_03 = 1;
        stepped_values_start_one(&lbl_8034765C->records_b[1], 1, 0, 1.0f, 1.0f);
        lbl_80311DF0[1] = 1.0f;
        if (lbl_8034765C->controls.enabled[1] == 0) {
            lbl_8034765C->controls.selector = 1;
        }
        lbl_8034765C->controls.enabled[1] = 1;
    } else {
        lbl_8034765C->controls.field_03 = 0;
        lbl_8034765C->controls.enabled[1] = 0;
        stepped_values_start_one(&lbl_8034765C->records_b[1], 1, 0, 0.7f, 0.7f);
        lbl_80311DF0[1] = 0.7f;
    }

    if (lbl_8034765C->controls.field_03 == 1) {
        lbl_8034765C->controls.selector = 1;
    }
    lbl_8034765C->controls.field_04 = 0;
    lbl_8034765C->controls.enabled[0] = 1;
    if (lbl_8034765C->controls.field_03 == 1) {
        lbl_8034765C->controls.enabled[1] = 1;
    } else {
        lbl_8034765C->controls.enabled[1] = 0;
        stepped_values_start_one(&lbl_8034765C->records_b[1], 1, 0, 0.7f, 0.7f);
        lbl_80311DF0[1] = 0.7f;
    }
    if (lbl_8034765C->controls.field_04 == 1) {
        lbl_8034765C->controls.enabled[2] = 1;
    } else {
        lbl_8034765C->controls.enabled[2] = 0;
        stepped_values_start_one(&lbl_8034765C->records_b[2], 1, 0, 0.7f, 0.7f);
        lbl_80311DF0[2] = 0.7f;
    }
    lbl_8034765C->controls.selector_max = 2;
}

/* --- 0x801D91F4: title screen menu input --- */

int title_menu_input(void) {
    s16 i;
    if (memory_card_service_channel() == 1) {
        lbl_8034765C->controls.field_03 = 1;
        stepped_values_start_one(&lbl_8034765C->records_b[1], 1, 0, 1.0f, 1.0f);
        lbl_80311DF0[1] = 1.0f;
        if (lbl_8034765C->controls.enabled[1] == 0) {
            lbl_8034765C->controls.selector = 1;
        }
        lbl_8034765C->controls.enabled[1] = 1;
    } else {
        lbl_8034765C->controls.field_03 = 0;
        lbl_8034765C->controls.enabled[1] = 0;
        stepped_values_start_one(&lbl_8034765C->records_b[1], 1, 0, 0.7f, 0.7f);
        lbl_80311DF0[1] = 0.7f;
    }

    lbl_8034765C->controls.state=-1;
    if(pad_record_table[0]->pressed&0x100) {
        lbl_80347658=sound_effect_play(1,1,2);
        switch(lbl_8034765C->controls.selector) {
        case 0:return lbl_8034765C->controls.selector;
        case 1:return lbl_8034765C->controls.selector;
        case 2:return lbl_8034765C->controls.selector;
        }
        lbl_8034765C->controls.state=-2;
    } else if(pad_record_table[0]->pressed&8) {
        lbl_80347658=sound_effect_play(1,1,0);
        if(lbl_8034765C->controls.selector>0) lbl_8034765C->controls.selector--;
        else lbl_8034765C->controls.selector=lbl_8034765C->controls.selector_max;
        if(lbl_8034765C->controls.enabled[lbl_8034765C->controls.selector]==0) {
            for(i=0;i<3;i++) {
                if(lbl_8034765C->controls.selector>0) lbl_8034765C->controls.selector--;
                else lbl_8034765C->controls.selector=lbl_8034765C->controls.selector_max;
                if(lbl_8034765C->controls.enabled[lbl_8034765C->controls.selector]==1)break;
            }
        }
        lbl_8034765C->controls.state=-2;
    } else if(pad_record_table[0]->pressed&4) {
        lbl_80347658=sound_effect_play(1,1,0);
        if(lbl_8034765C->controls.selector<lbl_8034765C->controls.selector_max) lbl_8034765C->controls.selector++;
        else lbl_8034765C->controls.selector=0;
        if(lbl_8034765C->controls.enabled[lbl_8034765C->controls.selector]==0) {
            for(i=0;i<3;i++) {
                if(lbl_8034765C->controls.selector<lbl_8034765C->controls.selector_max) lbl_8034765C->controls.selector++;
                else lbl_8034765C->controls.selector=0;
                if(lbl_8034765C->controls.enabled[lbl_8034765C->controls.selector]==1)break;
            }
        }
        lbl_8034765C->controls.state=-2;
    }
    if(lbl_8034765C->controls.enabled[lbl_8034765C->controls.selector]==0) lbl_8034765C->controls.selector=0;
    return lbl_8034765C->controls.state;
}

/* --- 0x801D9508: advance the fades and draw the entries --- */

void title_menu_draw_entries(void) {
    s32 offset;
    s32 i;
    f32 cursor;
    TitleMenu *state;

    stepped_values_advance_four((u8*)lbl_8034765C + 0x14);

    i = 0;
    offset = 0;
    while ((s16)i < 3) {
        stepped_values_advance_four((u8*)lbl_8034765C + offset + 0x64);
        stepped_values_advance_four((u8*)lbl_8034765C + offset + 0x154);
        offset += 0x50;
        i += 1;
    }

    state = lbl_8034765C;
    cursor = title_submit_sprite(
        lbl_802F8CF0,
        -1.001f,
        0.0f,
        state->records_b[0].current.x,
        state->records_a[0].current.x,
        0,
        0);

    state = lbl_8034765C;
    cursor = title_submit_sprite(
        lbl_802F8E80,
        cursor,
        0.0f,
        state->records_b[1].current.x,
        state->records_a[1].current.x,
        0,
        0);

    state = lbl_8034765C;
    switch (state->controls.selector) {
    case 0:
        title_submit_sprite(
            lbl_802F8D40,
            cursor,
            0.0f,
            1.0f,
            state->primary.current.x,
            0,
            0);
        break;
    case 1:
        title_submit_sprite(
            lbl_802F8D90,
            cursor,
            0.0f,
            1.0f,
            state->primary.current.x,
            0,
            0);
        break;
    }
}
