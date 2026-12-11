/*
 * SpringValue: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SPRING_VALUE_H
#define SKIES_SPRING_VALUE_H

typedef struct SpringValue {
    int enabled;
    float value_04;
    float velocity;
    float unused_0C;
    float target;
    float duration;
    float damping;
} SpringValue;

_Static_assert(__builtin_offsetof(SpringValue, enabled) == 0x0, "SpringValue +0x0");
_Static_assert(__builtin_offsetof(SpringValue, value_04) == 0x4, "SpringValue +0x4");
_Static_assert(__builtin_offsetof(SpringValue, velocity) == 0x8, "SpringValue +0x8");
_Static_assert(__builtin_offsetof(SpringValue, unused_0C) == 0xC, "SpringValue +0xC");
_Static_assert(__builtin_offsetof(SpringValue, target) == 0x10, "SpringValue +0x10");
_Static_assert(__builtin_offsetof(SpringValue, duration) == 0x14, "SpringValue +0x14");
_Static_assert(__builtin_offsetof(SpringValue, damping) == 0x18, "SpringValue +0x18");

#endif
