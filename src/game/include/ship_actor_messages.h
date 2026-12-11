/*
 * ShipActorMessages: the record at ship_actor_messages.
 * The ship actors' message strings
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto ship_actor_messages itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SHIP_ACTOR_MESSAGES_H
#define SKIES_SHIP_ACTOR_MESSAGES_H

typedef struct ShipActorMessages {
    unsigned char pad_00[0x18];
    int x_18;
    int y_1C;
    int z_20;
} ShipActorMessages;

_Static_assert(__builtin_offsetof(ShipActorMessages, x_18) == 0x18, "ship_actor_messages +0x18");
_Static_assert(__builtin_offsetof(ShipActorMessages, y_1C) == 0x1C, "ship_actor_messages +0x1C");
_Static_assert(__builtin_offsetof(ShipActorMessages, z_20) == 0x20, "ship_actor_messages +0x20");

#endif
