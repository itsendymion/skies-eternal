/*
 * RumbleStateData: the record at rumble_state.
 * The controllers' rumble state
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto rumble_state itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_RUMBLE_STATE_H
#define SKIES_RUMBLE_STATE_H

typedef struct RumbleStateData {
    int available;
    int motor_on;
    int pulse;
    int flag_0C;
    unsigned int start_tick;
    unsigned int duration_ticks;
    int level;
} RumbleStateData;

_Static_assert(__builtin_offsetof(RumbleStateData, available) == 0x0, "rumble_state +0x0");
_Static_assert(__builtin_offsetof(RumbleStateData, motor_on) == 0x4, "rumble_state +0x4");
_Static_assert(__builtin_offsetof(RumbleStateData, pulse) == 0x8, "rumble_state +0x8");
_Static_assert(__builtin_offsetof(RumbleStateData, flag_0C) == 0xC, "rumble_state +0xC");
_Static_assert(__builtin_offsetof(RumbleStateData, start_tick) == 0x10, "rumble_state +0x10");
_Static_assert(__builtin_offsetof(RumbleStateData, duration_ticks) == 0x14, "rumble_state +0x14");
_Static_assert(__builtin_offsetof(RumbleStateData, level) == 0x18, "rumble_state +0x18");

#endif
