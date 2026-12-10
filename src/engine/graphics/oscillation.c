/*
 * oscillation: a damped oscillation, stepped numerically.
 *
 * An Oscillation is a damping, a frequency, a starting position and velocity and a
 * time step: acceleration = -damping * velocity - frequency^2 * position, integrated
 * a step at a time (at most 300). oscillation_step takes one step, oscillation_after_steps gives the
 * position after a count of them, oscillation_count_settle_steps counts the steps until it settles.
 */

typedef signed int s32;
typedef unsigned short u16;
typedef float f32;

typedef struct Oscillation {
    f32 damping_00;
    f32 frequency_04;
    f32 position_08;
    f32 velocity_0C;
    f32 step_10;
} Oscillation;

s32 oscillation_count_settle_steps(const void *curve);
s32 oscillation_step(const Oscillation *curve, s32 index, f32 *first, f32 *second, f32 *third, f32 *fourth);
s32 oscillation_after_steps(const Oscillation *curve, s32 count, f32 *value);

/* --- 0x8022DFFC: count the steps a damped oscillation takes to settle --- */

s32 oscillation_count_settle_steps(const void *curve) {
    f32 fourth;
    f32 first;
    f32 second;
    f32 third;
    s32 index = 0;

    for (;;) {
        if (oscillation_step(curve, (u16)index, &first, &second, &third, &fourth) ==
                0 &&
            (u16)index != 0) {
            break;
        }
        index++;
    }
    return index;
}

/* --- 0x8022E068: one step of a damped oscillation --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 oscillation_step(const Oscillation *curve, s32 index, f32 *first,
                f32 *second, f32 *third, f32 *fourth) {
    f32 difference;
    f32 oldFourth;
    s32 result = 1;

    if (index > 300) {
        return 0;
    }

    if (index == 0) {
        f32 product;

        *third = curve->position_08;
        *second = curve->velocity_0C;
        *first = -curve->damping_00 * *second - *third * (curve->frequency_04 * curve->frequency_04);
        product = *first * curve->step_10;
        *second += product * 0.5f;
        *third += *second * curve->step_10;
        *fourth = -*third;
        return result;
    }

    oldFourth = *fourth;
    *first = -curve->damping_00 * *second - *third * (curve->frequency_04 * curve->frequency_04);
    *second += *first * curve->step_10;
    *third += *second * curve->step_10;
    *fourth = -*third;
    difference = oldFourth - *fourth;
    if (difference < 0.0f) {
        difference *= -1.0f;
    }
    if (difference < 0.0001) {
        result = 0;
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022E18C: a damped oscillation after a count of steps --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 oscillation_after_steps(const Oscillation *curve, s32 count, f32 *value)
{
    s32 result;
    s32 i;
    s32 n;
    f32 accel;
    f32 position;
    f32 velocity;
    f32 previous;
    f32 delta;

    result = 1;
    if (count > 300) {
        return 0;
    }
    i = 0;
    velocity = curve->velocity_0C;
    position = curve->position_08;
    accel = (-curve->damping_00) * velocity - position * (curve->frequency_04 * curve->frequency_04);
    velocity += accel * curve->step_10 / 2.0f;
    position += velocity * curve->step_10;
    for (n = 0; n < count; n++) {
        accel = (-curve->damping_00) * velocity - position * (curve->frequency_04 * curve->frequency_04);
        velocity += accel * curve->step_10;
        position += velocity * curve->step_10;
        if (count > 1 && i == count - 2) {
            previous = -position;
        }
        i++;
    }
    *value = -position;
    if (count != 0) {
        delta = previous - *value;
        if (delta < 0.0f) {
            delta *= -1.0f;
        }
        if (delta < 0.0001) {
            result = 0;
        }
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF
