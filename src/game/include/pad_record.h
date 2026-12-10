/*
 * The game's pad records (engine/platform/controller.c).
 *
 * Each frame controller_update_directions turns the pads' state into one 0x1C-byte record
 * per controller (pad_records, in retail .bss): the buttons held and not held, the
 * pressed and released edges, the triggers and both sticks, with the main stick also
 * folded into the d-pad bits. pad_record_table points at them: entries 0 to 3 at the four
 * controllers' records and entry 5 at a snapshot of the active pad's
 * (controller_choose_active_pad picks it), which is the one most of the game reads.
 */
#ifndef SKIES_PAD_RECORD_H
#define SKIES_PAD_RECORD_H

typedef struct PadRecord {
    unsigned int held;
    unsigned int not_held;
    unsigned int pressed;
    unsigned int released;
    unsigned short trigger_right;
    unsigned short trigger_left;
    short stick_x;
    short stick_y;
    short substick_x;
    short substick_y;
} PadRecord;

/* The bounds are left out (decision 0034). */
extern PadRecord pad_records[];
extern PadRecord *pad_record_table[];

#endif
