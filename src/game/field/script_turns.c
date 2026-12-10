/*
 * script_turns: script commands that turn a target toward its goal angles..
 */

#include "guest.h"

typedef signed int s32;
typedef signed short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef float f32;
typedef signed char s8;

typedef struct Fn80166138Inner {
    u8 pad_000[0x170];
    u16 route_170;
    u16 route_172;
    u8 pad_174[0x24];
    s32 mode_198;
} Fn80166138Inner;

typedef struct Fn80166138Owner {
    u8 pad_00[0x8];
    unsigned int inner_08 /* guest address: Fn80166138Inner * */;
    u8 pad_0C[0xE];
    s16 index_1A;
} Fn80166138Owner;

typedef struct Fn80166138Entry {
    u8 pad_00[0x2C];
    u32 mode_2C;
} Fn80166138Entry;

typedef struct Fn80166138Candidate {
    u8 pad_00[0x1C];
    u32 count_1C;
    Fn80166138Entry *entries_20;
} Fn80166138Candidate;

typedef struct Fn80166138Self {
    u8 pad_000[0x1D8];
    unsigned int owner_1D8 /* guest address: Fn80166138Owner * */;
} Fn80166138Self;

typedef struct Fn80166220Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Fn80166220Vec3;

typedef struct Fn80166220Link {
    u8 pad_00[0x18];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr angles_20;
} Fn80166220Link;

typedef struct Fn80166220Owner {
    u8 pad_00[0x38];
    Fn80166220Vec3 position_38;
    s32 angle_44[3];
    u8 pad_50[0x18];
    s32 speed_68[3];
    u8 pad_74[0x9C];
    s32 target_110[3];
    u8 pad_11C[0x56];
    u16 index_172;
    u8 pad_174[0x1C];
    f32 phase_190;
    u8 pad_194[4];
    s32 active_198;
    u8 pad_19C[0x20];
    GuestPtr link_1BC;
} Fn80166220Owner;

typedef struct Fn80166220Child {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0C[0xE];
    s16 index_1A;
    u8 pad_1C[4];
    f32 phase_20;
} Fn80166220Child;

typedef struct Fn80166220Root {
    u8 pad_00[0x1D8];
    GuestPtr child_1D8;
} Fn80166220Root;

typedef struct Fn80166220Record {
    u8 pad_00[0x2C];
    u32 state_2C;
} Fn80166220Record;

typedef struct Fn80166220Event {
    u8 pad_00[0x1C];
    u32 count_1C;
    Fn80166220Record *records_20;
} Fn80166220Event;

typedef struct Fn80166220Global {
    u8 pad_00[4];
    s32 route_id_04;
    s8 kind_08;
} Fn80166220Global;

typedef struct Fn8016645CInner {
    char pad_00[0x1A];
    s16 limit_1A;
} Fn8016645CInner;

typedef struct Fn8016645COwner {
    char pad_00[0x1D8];
    unsigned int inner_1D8 /* guest address: Fn8016645CInner * */;
} Fn8016645COwner;

typedef struct Fn8016645CCandidate {
    char pad_00[0x1C];
    u32 value_1C;
    void *present_20;
} Fn8016645CCandidate;

_Static_assert(__builtin_offsetof(Fn80166220Link, position_18) == 0x18, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(Fn80166220Link, angles_20) == 0x20, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(Fn80166220Owner, target_110) == 0x110, "actor +0x110 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn80166220Owner, active_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn80166220Owner, link_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(Fn80166220Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn80166220Child, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(Fn80166220Child, phase_20) == 0x20, "script state +0x20 keeps its retail offset");
_Static_assert(sizeof(Fn80166220Child) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(Fn80166220Root, child_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");

extern Fn80166220Global party_route;

extern s32 script_cmd_move_velocity_goal(Fn80166138Self *self, Fn80166138Candidate *candidate);
extern void actor_switch_motion(s32 index, Fn80166138Inner *inner, f32 value);
extern void collision_list_update_world(Fn80166220Link *link);

s32 actor_path_move_goal_and_motion(Fn80166138Self *self, Fn80166138Candidate *candidate);
s32 script_cmd_turn_to_goal(Fn80166220Root *root, Fn80166220Event *event);
int actor_path_has_points_left(Fn8016645COwner *owner, Fn8016645CCandidate *candidate);

/* --- 0x80166138: move toward the velocity goal and switch motion --- */

static inline s32 fn_80166138HasCandidate(Fn80166138Owner *owner,
                                           Fn80166138Candidate *candidate) {
    if (owner != 0 && candidate != 0 && candidate->entries_20 != 0 &&
        candidate->count_1C != 0 && candidate->count_1C > owner->index_1A) {
        return 1;
    }
    return 0;
}

/*
 * actor_path_move_goal_and_motion: move toward the velocity goal and switch motion.
 *
 * Game: runs script_cmd_move_velocity_goal for an actor on a path and, when the path has a further
 *   point, the actor's wanted motion differs from its current one, and the point's mode is not 1,
 *   switches the motion (actor_switch_motion).
 * In: self (the actor), candidate (the path).
 * Out: what script_cmd_move_velocity_goal returns.
 * Side effects: may switch the actor's motion.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_path_move_goal_and_motion(Fn80166138Self *self, Fn80166138Candidate *candidate) {
    Fn80166138Owner *owner = ((Fn80166138Owner *)skies_host_address(self->owner_1D8));
    Fn80166138Inner *inner = ((Fn80166138Inner *)skies_host_address(owner->inner_08));
    s32 result = script_cmd_move_velocity_goal(self, candidate);

    if (fn_80166138HasCandidate(((Fn80166138Owner *)skies_host_address(self->owner_1D8)), candidate)) {
        Fn80166138Entry *entry = candidate->entries_20 + owner->index_1A;
        if (inner->route_170 != inner->route_172 && entry->mode_2C != 1 &&
            inner->mode_198 != 0) {
            actor_switch_motion(inner->route_172, inner, 1.0f);
        }
    }

    return result;
}

/* --- 0x80166220: script command: turn the target toward its goal angles --- */

#define LINK(owner) ((Fn80166220Link *)HOST((owner)->link_1BC))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's target
 * (+0x08, another actor) and the target's volume list slot (+0x1BC) hold guest
 * addresses (guest.h); the list (collision_list_from_tree) keeps its retail 0x34-byte header too
 * (collision_list_update_world's override), so its position (+0x18) and rotation (+0x20) pointers are
 * guest addresses, read through HOST(). The command's object (a heap block the script
 * handler fills) keeps the host view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline s32 fn_80166220_step(Fn80166220Owner *owner, u32 axis)
{
    s16 delta;

    if (owner != 0 && axis < 3) {
        owner->angle_44[axis] += owner->speed_68[axis];
        delta = owner->target_110[axis] - owner->angle_44[axis];
        if ((owner->speed_68[axis] > 0 && delta <= 0) || (owner->speed_68[axis] <= 0 && delta >= 0)) {
            owner->angle_44[axis] = owner->target_110[axis];
            return 1;
        }
    }
    return 0;
}

static inline void fn_80166220_sync(Fn80166220Owner *owner)
{
    Fn80166220Link *link;
    Fn80166220Vec3 *position;
    f32 x;
    f32 y;
    f32 z;

    if (owner == 0) {
        return;
    }
    if (owner->link_1BC == 0) {
        return;
    }
    link = LINK(owner);
    position = (Fn80166220Vec3 *)HOST(link->position_18);
    x = owner->position_38.x;
    y = owner->position_38.y;
    z = owner->position_38.z;
    position->z = z;
    position->y = y;
    position->x = x;
    ((s32 *)HOST(LINK(owner)->angles_20))[0] = owner->angle_44[0];
    ((s32 *)HOST(LINK(owner)->angles_20))[1] = owner->angle_44[1];
    ((s32 *)HOST(LINK(owner)->angles_20))[2] = owner->angle_44[2];
    collision_list_update_world(LINK(owner));
}

static inline s32 fn_80166220_step_all(Fn80166220Owner *owner, s32 result)
{
    s32 i;

    if (owner != 0) {
        for (i = 0; i < 3; i++) {
            result = fn_80166220_step(owner, i) && result;
        }
    }
    return result;
}

static inline s32 fn_80166220_rotate(Fn80166220Owner *owner, f32 phase)
{
    s32 result = 1;

    if (owner != 0) {
        s32 saved_x;
        s32 saved_z;

        saved_x = owner->angle_44[0];
        saved_z = owner->angle_44[2];
        result = fn_80166220_step_all(owner, result);
        if (party_route.route_id_04 != 0x1C || party_route.kind_08 != 'b') {
            owner->angle_44[0] = saved_x;
            owner->angle_44[2] = saved_z;
        }
        fn_80166220_sync(owner);
        if (result != 0) {
            owner->phase_190 = phase;
        }
    }
    return result;
}

s32 script_cmd_turn_to_goal(Fn80166220Root *root, Fn80166220Event *event)
{
    s32 result;
    Fn80166220Child *child;
    Fn80166220Owner *owner;
    s32 ready;
    Fn80166220Record *record;

    child = (Fn80166220Child *)HOST(root->child_1D8);
    result = 1;
    owner = (Fn80166220Owner *)HOST(child->owner_08);
    if (owner != 0) {
        result = fn_80166220_rotate(owner, child->phase_20);
        result = result != 0;
        if (root->child_1D8 != 0 && event != 0 && event->records_20 != 0 && event->count_1C != 0 &&
            event->count_1C > (u32)((Fn80166220Child *)HOST(root->child_1D8))->index_1A) {
            ready = 1;
        } else {
            ready = 0;
        }
        if (ready != 0) {
            record = &event->records_20[child->index_1A];
            if (record->state_2C != 1 && owner->active_198 != 0) {
                actor_switch_motion(owner->index_172, owner, 1.0f);
            }
        }
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016645C: whether an actor's path has points left --- */

/*
 * actor_path_has_points_left: whether an actor's path has points left.
 *
 * Game: true when the path has entries and more of them than the actor's point index (script state
 *   +0x1A).
 * In: owner (the actor), candidate (the path).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int actor_path_has_points_left(Fn8016645COwner *owner, Fn8016645CCandidate *candidate) {
    Fn8016645CInner *inner = ((Fn8016645CInner *)skies_host_address(owner->inner_1D8));

    if (inner != 0 && candidate != 0 && candidate->present_20 != 0 &&
        candidate->value_1C != 0 && candidate->value_1C > inner->limit_1A) {
        return 1;
    }
    return 0;
}
