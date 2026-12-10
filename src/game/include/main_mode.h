/*
 * The main modes and their state words.
 *
 * main_mode_dispatch (src/game/system/boot.c) runs one main mode each frame, chosen by
 * main_mode; main_mode_enter makes a mode current and clears its word in
 * main_mode_states, which holds one s32 state per mode (0x2C bytes in retail .bss).
 * Each mode's machine keeps its own state there: the title front end's in [3], the
 * field's in [6] (field_mode_machine; 0xF asks it to leave), the ending's in [9].
 */
#ifndef SKIES_MAIN_MODE_H
#define SKIES_MAIN_MODE_H

enum {
    MAIN_MODE_RESET = 0,  /* resets every system (game_reset_every_system), then goes to 2 */
    MAIN_MODE_BOOT = 2,   /* loads the first sound banks, then goes to 3 */
    MAIN_MODE_TITLE = 3,  /* the title front end (title_front_run_frame) */
    MAIN_MODE_FIELD = 6,  /* the field (field_mode_machine) */
    MAIN_MODE_BATTLE = 7, /* a battle (battle_mode_state_machine) */
    MAIN_MODE_ENDING = 9, /* the ending (ending_task_step) */
    MAIN_MODE_COUNT = 11
};

extern int main_mode_states[]; /* MAIN_MODE_COUNT words; the bound is left out (decision 0034) */

#endif
