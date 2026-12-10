/*
 * rumble: the rumble motor of pad 0.
 *
 * rumble_apply_packet starts, changes or stops the motor from a rumble packet (a level of
 * 0 to 7), rumble_set_duration sets how long it runs and rumble_stop_and_clear stops it; controller_read_pads
 * (not in this source) stops the motor when the time is up.
 */

typedef signed int s32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;

/* The pad-0 rumble state (rumble_state). */
typedef struct RumbleState {
    s32 available_00;
    s32 motor_on_04;
    s32 pulse_08;
    s32 flag_0C;
    u32 start_tick_10;
    u32 duration_ticks_14;
    s32 level_18;
} RumbleState;

extern RumbleState rumble_state;

extern u32 OSGetTick(void);
extern void fn_80240BF8(void *channel, s32 command);

s32 rumble_stop_and_clear(void *channel);
s32 rumble_apply_packet(void *channel, s8 *input);
s32 rumble_set_duration(void *channel, s32 durationSteps);
s32 rumble_channel_available(s32 channel);

/* --- 0x801D6C3C: stop the rumble motor and clear its state --- */

/* Stops the pad-0 rumble motor if it is running and clears the rumble
   state (rumble_state); returns -2 when rumble is unavailable. */
s32 rumble_stop_and_clear(void *channel)
{
    if (rumble_state.available_00 == 0) {
        return -2;
    }

    if (rumble_state.motor_on_04 != 0) {
        fn_80240BF8(channel, 0);
        rumble_state.motor_on_04 = 0;
        rumble_state.duration_ticks_14 = 0;
        rumble_state.pulse_08 = 0;
        rumble_state.flag_0C = 0;
        rumble_state.start_tick_10 = 0;
        rumble_state.duration_ticks_14 = 0;
        rumble_state.level_18 = 0;
    }

    return 0;
}

/* --- 0x801D6CBC: start, change or stop the rumble from a rumble packet --- */

/* Starts, changes or stops the pad-0 rumble (rumble_state is the pad-0
   rumble state) from a rumble packet: the magnitude of input[2] is the
   rumble level, clamped to 7; level 0 stops the motor (PADControlMotor via
   fn_80240BF8) and clears the state, any other level starts it. */
s32 rumble_apply_packet(void *channel, s8 *input)
{
    RumbleState *state = &rumble_state;
    s32 sign;
    s32 value;
    s8 raw;
    s32 magnitude;
    s32 ready;

    if (state->available_00 == 0) {
        return -2;
    }
    raw = input[2];
    value = raw;
    sign = value >> 31;
    magnitude = sign ^ value;
    magnitude -= sign;
    if (magnitude != state->level_18) {
        if (raw == 0) {
            ready = state->motor_on_04 != 0;
        } else {
            ready = 1;
        }
        if (ready) {
            rumble_state.flag_0C = (u8)input[1] & 1;
            rumble_state.start_tick_10 = OSGetTick();
            state->level_18 = magnitude;
            if (magnitude >= 8) {
                state->level_18 = 7;
            }
            if (state->level_18 == 0) {
                fn_80240BF8(channel, 0);
                rumble_state.flag_0C = 0;
                rumble_state.motor_on_04 = 0;
                rumble_state.duration_ticks_14 = 0;
                rumble_state.pulse_08 = 0;
                rumble_state.start_tick_10 = 0;
                rumble_state.duration_ticks_14 = 0;
                state->level_18 = 0;
                rumble_state.motor_on_04 = 0;
            } else {
                fn_80240BF8(channel, 1);
                rumble_state.motor_on_04 = 1;
            }
            return 0;
        }
    }
}

/* --- 0x801D6DE8: set the rumble's duration --- */

/* rumble_state is the pad-0 rumble state; controller_read_pads stops the motor once
   OSGetTick() - startTick reaches durationTicks. */

/* Sets the rumble duration to (durationSteps + 1) * 250 ms, in timer ticks.
   The channel argument is not read. */
s32 rumble_set_duration(void *channel, s32 durationSteps) {
    u32 timerTicksPerMillisecond;
    u32 durationMilliseconds;

    if (rumble_state.available_00 == 0) {
        return -2;
    }

    timerTicksPerMillisecond = (SKIES_BUS_CLOCK / 4) / 1000;
    durationMilliseconds = (durationSteps + 1) * 250;
    rumble_state.duration_ticks_14 =
        durationMilliseconds * timerTicksPerMillisecond;
    return 0;
}

/* --- 0x801D6E38: whether a pad channel can rumble --- */

/* Returns the rumble-available word for pad channel 0, and 0 for any other
   channel. */
s32 rumble_channel_available(s32 channel) {
    return channel == 0 ? rumble_state.available_00 : 0;
}
