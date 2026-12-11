#include "task.h"
/*
 * fade_overlay: the fade overlay task..
 */

typedef unsigned char u8;
typedef signed char s8;

typedef struct ShipFadeOverlayTaskState {
    u8 pad[0x18];
    u8 flags;
    u8 state;
} ShipFadeOverlayTaskState;

extern SkiesTask *ship_fade_overlay;
extern void *task_layer4;

extern void fade_queue_overlay_quad(float, float);
extern u8 *arena_allocate_tracked(int);
extern SkiesTask *task_set_task(void *, void (*)(void *));

void ship_fade_overlay_create_task(void);
void ship_fade_overlay_task(ShipFadeOverlayTaskState *state);
int ship_fade_state_update(void);

/* --- 0x8012C070: creates the fade overlay task (callback ship_fade_overlay_task) with its 0xC-byte payload --- */

/* Creates the fade overlay task (callback ship_fade_overlay_task) with its 0xC-byte
 * payload: +0 hidden, +1 fade state, +4 level, +8 direction. Starts hidden
 * at level 0.0. */
void ship_fade_overlay_create_task(void) {
    ship_fade_overlay = task_set_task(task_layer4, ship_fade_overlay_task);
    TASK_SLOT0(ship_fade_overlay) = arena_allocate_tracked(0xC);

    if (ship_fade_overlay != 0) {
        /* Hidden. */
        ((u8 *)TASK_SLOT0(ship_fade_overlay))[0] = 1;
    }

    /* Level 0.0; this store is outside the null test (retail). */
    *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.0f;
}

/* --- 0x8012C0D8: fade overlay task callback --- */

/* Fade overlay task callback: init -> 1, per-frame ship_fade_state_update in state 1,
 * state 2 (set by ship_fade_overlay_request_shutdown) -> 0xFF -> finished flag 0x40. */
void ship_fade_overlay_task(ShipFadeOverlayTaskState *state) {
    switch (state->state) {
        case 0:
        case 0xfe:
            state->state = 1;
            break;
        case 1:
            /* ship_fade_state_update always returns 1, so only ship_fade_overlay_request_shutdown ends state 1. */
            if (ship_fade_state_update() == 0) {
                state->state = 2;
            }
            break;
        case 2:
            state->state = 0xff;
            break;
        case 0xff:
            /* 0x40: flag the task scheduler tests (task finished). */
            state->flags = state->flags | 0x40;
            break;
    }
}

/* --- 0x8012C174: update the fade state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
static inline void set_state(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (ship_fade_overlay)
        ((u8 *)TASK_SLOT0(ship_fade_overlay))[1] = value;
}
static inline void set_hidden(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (ship_fade_overlay)
        ((u8 *)TASK_SLOT0(ship_fade_overlay))[0] = value;
}
/*
 * ship_fade_state_update: update the fade state.
 *
 * Game: states 18 and 22 start opposite transitions through state 20 and states 19 and 21 finish
 *   at their bounds; updates the visibility and the interpolation value.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the fade state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_fade_state_update(void) {
    switch (*(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 1)) {
    case 0:
        break;
    case 18:
        *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.0f;
        *(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 8) = 1;
        set_state(20);
        set_hidden(0);
        break;
    case 19:
        *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.4f;
        set_state(0);
        break;
    case 20:
        *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) +=
            0.04f * *(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 8);
        switch (*(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 8)) {
        case 0:
            break;
        case 1:
            if (*(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) >= 0.4f) {
                set_state(19);
                *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.4f;
            }
            break;
        case -1:
            if (*(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) <= 0.0f) {
                set_state(21);
                *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.0f;
            }
            break;
        }
        break;
    case 21:
        *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.0f;
        set_state(0);
        set_hidden(1);
        break;
    case 22:
        *(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4) = 0.4f;
        *(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 8) = -1;
        set_state(20);
        break;
    }
    if (*(s8 *)(((u8 *)TASK_SLOT0(ship_fade_overlay))) == 0)
        fade_queue_overlay_quad(*(float *)(((u8 *)TASK_SLOT0(ship_fade_overlay)) + 4), -1.31f);
    return 1;
}
#pragma STDC FP_CONTRACT OFF
