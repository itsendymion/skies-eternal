/*
 * doors: objects the player's collision volume triggers, and door actors.
 */

#include "guest.h"
#include "ground_pool.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;
typedef signed char s8;

typedef struct Fn800D6618Entry {
    s32 kind_00;
    s32 identifier_04;
    u8 reserved_08[0x1C];
    u32 event_24;
} Fn800D6618Entry;

typedef struct Fn800D6618State Fn800D6618State;
typedef struct Fn800D6618Task {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Fn800D6618State *state_24;
} Fn800D6618Task;

typedef struct Fn800D6618Resource {
    u8 pad_00[4];
    GuestPtr field_04;
    u8 pad_08[0x0C];
    s16 field_14;
    u16 field_16;
} Fn800D6618Resource;

typedef struct Fn800D6618Group {
    u8 pad_00[0x10];
    GuestPtr resource_10;
} Fn800D6618Group;

typedef struct Fn800D6618State {
    u8 pad_000[0x38];
    f32 vector_038[3];
    u8 pad_044[0xC0];
    u8 transform_104[0xB0];
    GuestPtr resource_1B4;
    u8 pad_1B8[4];
    GuestPtr resource_1BC;
    u8 pad_1C0[8];
    GuestPtr group_1C8;
} Fn800D6618State;

typedef struct Fn800D6618Global {
    u8 pad_000[0x1BC];
    GuestPtr resource_1BC;
} Fn800D6618Global;

typedef struct Fn800D6618Command {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    u8 pad_0C[0x0C];
    f32 value_18;
    s32 value_1C;
    s32 value_20;
    f32 value_24;
    u32 value_28;
    u32 value_2C;
} Fn800D6618Command;

typedef struct Fn800D6974Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Fn800D6974Vec3;

typedef struct Fn800D6974Matrix {
    f32 values[4][4];
} Fn800D6974Matrix;

typedef struct Fn800D6974Record {
    s32 count_00;
    u8 pad_04[0x24];
    s32 phase_28;
    s32 phase_2C;
    s32 speed_30;
    s32 speed_34;
} Fn800D6974Record;

typedef struct Fn800D6974Route {
    s32 count_00;
    u8 pad_04[8];
    GuestPtr animation_0C;
    GuestPtr extra_10;
} Fn800D6974Route;

typedef struct Fn800D6974Animation {
    u8 pad_00[4];
    u32 length_04;
} Fn800D6974Animation;

typedef struct Fn800D6974Context {
    u8 pad_00[0x10];
    GuestPtr record_10;
    u8 pad_14[8];
    GuestPtr route_1C;
} Fn800D6974Context;

typedef struct Fn800D6974Attached {
    u8 pad_00[0x0C];
    GuestPtr animation_0C;
    f32 frame_10;
} Fn800D6974Attached;

typedef struct Fn800D6974State {
    u8 pad_000[0x38];
    Fn800D6974Vec3 position_038;
    s32 rotation_044[3];
    u8 pad_050[0x0C];
    Fn800D6974Vec3 direction_05C;
    u8 pad_068[0x4C];
    Fn800D6974Vec3 offset_0B4;
    u8 pad_0C0[0x98];
    Fn800D6974Vec3 reference_158;
    u8 pad_164[0x50];
    GuestPtr attached_1B4;
    u8 pad_1B8[0x10];
    GuestPtr context_1C8;
    u8 pad_1CC[0x22];
    s8 branch_1EE;
    u8 pad_1EF[0x5D];
    f32 speed_24C;
} Fn800D6974State;

typedef struct Fn800D6C04Record {
    s32 count_00;
    u8 pad_04[0x24];
    s32 phase_28;
    u8 pad_2C[4];
    s32 speed_30;
} Fn800D6C04Record;

typedef struct Fn800D6C04Route {
    s32 count_00;
    u8 pad_04[8];
    GuestPtr animation_0C;
} Fn800D6C04Route;

typedef struct Fn800D6E1CSub {
    s32 state_00;
    char pad_04[0x18];
    s32 level_1C;
} Fn800D6E1CSub;

typedef struct Fn800D6E1CRecord {
    char pad_00[0x08];
    u32 flags_08;
    GuestPtr sub_0C;
} Fn800D6E1CRecord;

typedef struct Fn800D6E1CItem {
    char pad_00[0x04];
    u32 id_04;
} Fn800D6E1CItem;

typedef struct Fn800D6E1CObject {
    char pad_00[0x188];
    u32 flags_188;
    char pad_18C[0x3C];
    GuestPtr item_1C8;
    char pad_1CC[0x20];
    u8 flag_1EC;
    u8 flag_1ED;
    s8 level_1EE;
    s8 flag_1EF;
} Fn800D6E1CObject;

typedef struct Fn800D701CList {
    s32 count_00;
    s32 first_04;
    char pad_08[0x04];
    GuestPtr extra_0C;
} Fn800D701CList;

typedef struct Fn800D701CItem {
    char pad_00[0x04];
    u32 id_04;
    char pad_08[0x08];
    GuestPtr entries_10;
    char pad_14[0x08];
    GuestPtr options_1C;
} Fn800D701CItem;

typedef struct Fn800D701CHandle {
    char pad_00[0x1C];
    GuestPtr position_1C;
    char pad_20[0x04];
    GuestPtr rotation_24;
    GuestPtr extra_position_28;
    GuestPtr extra_rotation_2C;
} Fn800D701CHandle;

typedef struct Fn800D701CObject {
    char pad_00[0x38];
    u8 position_38[0x0C];
    u8 rotation_44[0x70];
    u8 extra_position_B4[0x0C];
    u8 extra_rotation_C0[0xAC];
    s16 mode_16C;
    char pad_16E[0x46];
    GuestPtr handle_1B4;
    char pad_1B8[0x10];
    GuestPtr item_1C8;
    char pad_1CC[0x20];
    u8 flag_1EC;
    u8 flag_1ED;
    u8 flag_1EE;
    u8 flag_1EF;
    char pad_1F0[0x60];
    f32 timer_250;
    char pad_254[0x08];
    GuestPtr secondary_25C;
} Fn800D701CObject;

typedef struct Record {
    s32 count_00;
    u32 identity_04;
    char pad_08[0x10 - 0x08];
    s32 initial_count_10;
} Record;

typedef struct Context {
    char pad_00[0x04];
    u32 identity_04;
    char pad_08[0x10 - 0x08];
    GuestPtr record_10;
} Context;

typedef struct Attached {
    char pad_00[0x06];
    u16 flags_06;
    char pad_08[0x0C - 0x08];
    GuestPtr record_0C;
    f32 value_10;
    char pad_14[0x2A - 0x14];
    u16 identity_2A;
    char pad_2C[0x30 - 0x2C];
    Fn800D6974Vec3 position_30;
} Attached;

typedef struct MotionState {
    char pad_000[0x38];
    Fn800D6974Vec3 position_038;
    char pad_044[0x5C - 0x44];
    char orientation_05C[0xE4 - 0x5C];
    GuestPtr handle_0E4;
    char pad_0E8[0x158 - 0xE8];
    Fn800D6974Vec3 reference_158;
    char pad_164[0x188 - 0x164];
    s32 flags_188;
    char pad_18C[0x190 - 0x18C];
    f32 frame_190;
    char pad_194[0x1B4 - 0x194];
    GuestPtr attached_1B4;
    char pad_1B8[0x1C8 - 0x1B8];
    GuestPtr context_1C8;
    char pad_1CC[0x1EC - 0x1CC];
    s8 next_1EC;
    s8 branch_1ED;
    s8 branch_1EE;
    char pad_1EF[0x24C - 0x1EF];
    f32 speed_24C;
    char pad_250[0x25C - 0x250];
    GuestPtr update_position_25C;
} MotionState;

typedef struct MotionTask {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x20 - 0x1A];
    f32 initial_count_20;
    MotionState *motion_24;
} MotionTask;

typedef struct WorldState {
    char pad_000[0x38];
    Fn800D6974Vec3 position_038;
    char pad_044[0x1B8 - 0x44];
    GuestPtr current_1B8;
} WorldState;

typedef struct SharedState {
    u8 pad_00[0x11];
    s8 mode_11;
} SharedState;

_Static_assert(__builtin_offsetof(Fn800D6618Task, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Fn800D6618Resource, field_04) == 0x04, "volume list pair word is retail +0x04");
_Static_assert(__builtin_offsetof(Fn800D6618Resource, field_14) == 0x14 &&
                   __builtin_offsetof(Fn800D6618Resource, field_16) == 0x16,
               "volume list +0x14/+0x16 keep their retail offsets");
_Static_assert(__builtin_offsetof(Fn800D6618Group, resource_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Fn800D6618State, transform_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6618State, resource_1B4) == 0x1B4, "actor +0x1B4 slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(Fn800D6618State, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(Fn800D6618State, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(Fn800D6618State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6618Global, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(Fn800D6974Route, animation_0C) == 0x0C, "record +0x1C list entries keep their retail offsets");
_Static_assert(__builtin_offsetof(Fn800D6974Context, record_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Fn800D6974Context, route_1C) == 0x1C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(Fn800D6974Attached, animation_0C) == __builtin_offsetof(SkiesGroundNode, path_0C), "pool node path is retail +0x0C");
_Static_assert(__builtin_offsetof(Fn800D6974Attached, frame_10) == __builtin_offsetof(SkiesGroundNode, frame_10), "pool node frame is retail +0x10");
_Static_assert(__builtin_offsetof(Fn800D6974State, reference_158) == 0x158, "actor +0x158 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6974State, attached_1B4) == 0x1B4, "actor attached resource slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(Fn800D6974State, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Fn800D6974State, branch_1EE) == 0x1EE, "actor +0x1EE keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6974State, speed_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(Fn800D6974State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6C04Route, animation_0C) == 0x0C, "record +0x1C list entries keep their retail offsets");
_Static_assert(sizeof(Fn800D6E1CRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(Fn800D6E1CObject, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6E1CObject, item_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Fn800D6E1CObject, flag_1EF) == 0x1EF, "actor +0x1EF keeps its retail offset");
_Static_assert(sizeof(Fn800D6E1CObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D701CList, extra_0C) == 0x0C, "record +0x1C list entries keep their retail offsets");
_Static_assert(__builtin_offsetof(Fn800D701CItem, entries_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Fn800D701CItem, options_1C) == 0x1C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(Fn800D701CHandle, position_1C) == __builtin_offsetof(SkiesGroundNode, position_1C), "pool node position pointer is retail +0x1C");
_Static_assert(__builtin_offsetof(Fn800D701CHandle, rotation_24) == __builtin_offsetof(SkiesGroundNode, rotation_24), "pool node rotation pointer is retail +0x24");
_Static_assert(__builtin_offsetof(Fn800D701CHandle, extra_position_28) == __builtin_offsetof(SkiesGroundNode, position2_28), "pool node second position pointer is retail +0x28");
_Static_assert(__builtin_offsetof(Fn800D701CHandle, extra_rotation_2C) == __builtin_offsetof(SkiesGroundNode, rotation2_2C), "pool node second rotation pointer is retail +0x2C");
_Static_assert(__builtin_offsetof(Fn800D701CObject, mode_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D701CObject, handle_1B4) == 0x1B4, "actor attached resource slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(Fn800D701CObject, item_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Fn800D701CObject, timer_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D701CObject, secondary_25C) == 0x25C, "actor secondary resource slot is retail +0x25C");
_Static_assert(sizeof(Fn800D701CObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Context, record_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Attached, flags_06) == __builtin_offsetof(SkiesGroundNode, flags_06), "pool node flags are retail +0x06");
_Static_assert(__builtin_offsetof(Attached, record_0C) == __builtin_offsetof(SkiesGroundNode, path_0C), "pool node path is retail +0x0C");
_Static_assert(__builtin_offsetof(Attached, value_10) == __builtin_offsetof(SkiesGroundNode, frame_10), "pool node frame is retail +0x10");
_Static_assert(__builtin_offsetof(Attached, identity_2A) == 0x2A, "the collision state's key is retail +0x2A");
_Static_assert(__builtin_offsetof(Attached, position_30) == __builtin_offsetof(SkiesGroundNode, position_30), "pool node position cache is retail +0x30");
_Static_assert(__builtin_offsetof(MotionState, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(MotionState, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(MotionState, attached_1B4) == 0x1B4, "actor attached resource slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(MotionState, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MotionState, speed_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(MotionState, update_position_25C) == 0x25C, "actor secondary resource slot is retail +0x25C");
_Static_assert(sizeof(MotionState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MotionTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(MotionTask, initial_count_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(MotionTask, motion_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(WorldState, current_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");

extern const Fn800D6974Vec3 lbl_802B15A0;
extern s8 field_stage_path[];
extern SharedState script_byte_variables;
extern Fn800D6618Global *player_actor;
extern f32 lbl_80349520;

extern void route_task_release_models(MotionTask *task);
extern void object_textures_register(MotionState *state);
extern Fn800D6E1CRecord *field_record_find_lowest(s32 kind, u32 id);
extern int field_record_remove(u32 kind, u32 id, u32 value);
extern int field_message_post(u32 type, u32 id, u32 value, u32 extra);
extern s32 fade_layer_object_shown(MotionState *state);
extern void route_nodes_order_by_distance(Fn800D6618Resource *left, Fn800D6618Resource *right);
extern void route_task_release(Fn800D6618Task *task);
extern u32 actor_has_script_target(Fn800D6618Global *global);
extern int words_blocks_equal(const signed char *left, const signed char *right, u32 count);
extern void *words_copy_block(u8 *destination, u8 *source, u32 count);
extern void route_object_draw_with_textures(MotionState *state);
extern void actor_switch_motion(s32 target, Fn800D6974State *state, f32 phase);
extern void motion_first_node_difference(Fn800D6974Vec3 *out, f32 first_frame, void *animation, f32 second_frame);
extern s32 script_object_queue_path_follow(u32 first, s32 second, void *command, ...);
extern s32 script_task_queue_tag0d(u32 identifier);
extern void collision_list_update_world(Fn800D6618Resource *resource);
extern int collision_lists_touch(Fn800D6618Resource *left, Fn800D6618Resource *right);
extern Fn800D6618Resource *collision_list_find_touching_id(int id, Fn800D6618Resource *excluded);
extern void path_object_apply_frame(Fn800D6974Attached *attached);
extern void pool_resource_set_matrices(Fn800D701CHandle *handle);
extern void pool_resource_moved(Attached *attached);
extern void resource_carry_point_two(void *destination, void *source, void *transform);
extern Fn800D6618Resource *collision_resource_find(u32 first, int second);
extern void render_matrix_transform_point(Fn800D6974Matrix *matrix, Fn800D6974Vec3 *source, Fn800D6974Vec3 *destination);
extern void render_matrix_transform_direction(Fn800D6974Matrix *matrix, Fn800D6974Vec3 *source, Fn800D6974Vec3 *destination);
extern f32 vector_dot_product(Fn800D6974Vec3 *delta, void *orientation);
extern void render_matrix_rotate_zyx(Fn800D6974Matrix *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_translate(Fn800D6974Matrix *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(Fn800D6974Matrix *matrix);

void trigger_object_step(Fn800D6618Task *task);
void door_actor_motion_start(Fn800D6974State *state);
void door_motion_start(Fn800D6974State *state);
s32 route_object_mode_setup(Fn800D6E1CObject *object);
s32 door_actor_attach(Fn800D701CObject *object);
void door_actor_task(MotionTask *task);
int field_mode11_not_two(void);

/* --- 0x800D6618: step a field object that the player's collision volume triggers --- */

#define ENTRY(state) ((Fn800D6618Entry *)HOST(((Fn800D6618Group *)HOST((state)->group_1C8))->resource_10))

/*
 * Departure from the decomp: the collision volume lists at the actor's +0x1BC (this
 * one's and the player's, player_actor) keep their retail layout, a 0x34-byte header
 * (collision_list_from_tree, src/engine/draw2d/fn_80222B30.c), whose +0x04 word, the volume list it is
 * paired with, is a guest address (guest.h): route_nodes_order_by_distance stores it with
 * skies_guest_address. The decomp declared it an 8-byte pointer, which moved the
 * +0x14/+0x16 halfwords to host +0x1C/+0x1E and cleared the paired list through a
 * misread pointer. The actor (the task's 0x270-byte payload) keeps its retail layout,
 * so its +0x1B4, +0x1BC and +0x1C8 slots and the record's +0x10 word hold guest
 * addresses, read through HOST() and stored through GUEST(), as the transforms already
 * had them; the task's slot 0 is at host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0, for a record of nine or more parameters, takes its collision resource
 * (collision_resource_find) and clears the volume list's rank (else idles, state 7). State 2 moves
 * the volume list with the resource's transform; while unranked, when the player's
 * volume list touches it and the nearest other list of kind 0x15 (collision_list_find_touching_id), ranks
 * the two by distance to the player (route_nodes_order_by_distance). Rank 1 posts the event, sends the
 * command (script_object_queue_path_follow) and waits for the player's script to start and end (states 3 to
 * 5), then clears both ranks and the pair and posts the release (state 1 posts it
 * again); rank 2 waits for its rank to clear (state 6).
 */

enum { FN800D6618_COMMAND_MODE = 2 };

void trigger_object_step(Fn800D6618Task *task)
{
    Fn800D6618Task *object;
    Fn800D6618State *state;
    Fn800D6618Resource *resource;
    Fn800D6618Entry *entry;

    object = task;

    state = object->state_24;
    resource = (Fn800D6618Resource *)HOST(state->resource_1BC);

    switch (object->state_19) {
    case 0: {
        int active = 0;

        if (state->group_1C8 != 0) {
            entry = ENTRY(state);

            if (entry->kind_00 >= 9) {
                if ((s32)entry->identifier_04 >= 0) {
                    state->resource_1B4 =
                        GUEST(collision_resource_find(0xFFFF, (u16)entry->identifier_04));
                }
                if (state->resource_1BC != 0) {
                    ((Fn800D6618Resource *)HOST(state->resource_1BC))->field_16 = 0;
                    active = 1;
                }
            }
        }
        if (active != 0) {
            object->state_19 = 2;
        } else {
            object->state_19 = 7;
        }
        break;
    }

    case 1:
        field_record_remove(8, ENTRY(state)->event_24, 0x50000);
        object->state_19 = 2;

    case 2:
        if (state->resource_1B4 != 0) {
            words_copy_block(state->transform_104, (u8 *)state->vector_038, 0x0C);
            resource_carry_point_two(state->vector_038, state->vector_038, HOST(state->resource_1B4));
            if (words_blocks_equal((const signed char *)state->transform_104, (const signed char *)state->vector_038, 0x0C) == 0) {
                collision_list_update_world((Fn800D6618Resource *)HOST(state->resource_1BC));
            }
        }

        if (resource->field_16 == 0) {
            if (player_actor != 0 && player_actor->resource_1BC != 0 &&
                collision_lists_touch(resource, (Fn800D6618Resource *)HOST(player_actor->resource_1BC)) != 0) {
                Fn800D6618Resource *candidate = collision_list_find_touching_id(0x15, resource);
                if (candidate != 0 &&
                    collision_lists_touch(candidate, (Fn800D6618Resource *)HOST(player_actor->resource_1BC)) != 0) {
                    route_nodes_order_by_distance(resource, candidate);
                }
            }
        }

        if (resource->field_16 == 0) {
            break;
        }

        resource->field_14 = -0x8000;
        if (resource->field_16 == 1) {
            Fn800D6618Command command;

            entry = ENTRY(state);
            field_message_post(8, entry->event_24, 0x40000, 0);
            command.value_00 = state->vector_038[0];
            command.value_04 = 1.1754944e-38f;
            command.value_08 = state->vector_038[2];
            command.value_18 = 0.7f;
            command.value_1C = FN800D6618_COMMAND_MODE;
            command.value_20 = 0x7FFFFFFF;
            command.value_24 = 1.0f;
            command.value_28 = entry->identifier_04;
            command.value_2C = 1;
            script_object_queue_path_follow(-1, 1, &command);
            script_task_queue_tag0d(0xFFFFFFFF);
            object->state_19 = 3;
        } else {
            object->state_19 = 6;
        }
        break;

    case 3:
        field_record_remove(8, ENTRY(state)->event_24, 0x40000);
        object->state_19 = 4;

    case 4:
        if (actor_has_script_target(player_actor) == 0) {
            break;
        }
        object->state_19 = 5;
        break;

    case 5:
        if (actor_has_script_target(player_actor) != 0) {
            break;
        }
        resource = (Fn800D6618Resource *)HOST(state->resource_1BC);
        resource->field_16 = 0;
        resource->field_14 = 0;
        ((Fn800D6618Resource *)HOST(resource->field_04))->field_16 = 0;
        resource->field_04 = 0;
        field_message_post(8, ENTRY(state)->event_24, 0x50000, 0);
        object->state_19 = 1;
        break;

    case 6:
        if (resource->field_16 != 0) {
            break;
        }
        resource->field_14 = 0;
        object->state_19 = 2;
        break;

    case 7:
        break;
    case 0xFE:
        break;

    default:
        route_task_release(object);
        break;
    }
}

/* --- 0x800D6974: start an animated door actor's motion --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * attached resource (+0x1B4) and record (+0x1C8) slots hold guest addresses
 * (guest.h), as do the record's parameter list (+0x10), its +0x1C list and that
 * list's entries (model_data.h). The attached resource (an collision_resource_find pool node)
 * keeps its retail 0x90-byte layout (ground_pool.h), so the animation it receives
 * at +0x0C is a guest address too, stored with GUEST().
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * Plays the actor's door animation backwards or forwards: takes chunk entry 4 (or,
 * when missing, entry 3 at a negative speed) as the attached resource's animation,
 * the speed from parameter word 13, starts it at its end or start, sets the phase
 * from word 11 into channel 1, and recomputes the actor's motion direction and
 * reference point from the animation's next frame.
 */

static inline void *fn_800D6974_valid(void *pointer)
{
    void *result = 0;

    if (pointer != 0) {
        result = pointer;
    }
    return result;
}

void door_actor_motion_start(Fn800D6974State *state)
{
    Fn800D6974Matrix rotation;
    Fn800D6974Matrix world;
    Fn800D6974Vec3 position;
    Fn800D6974Vec3 origin;
    Fn800D6974Context *context;
    Fn800D6974Animation *animation;
    Fn800D6974Attached *attached;
    Fn800D6974Record *record;
    Fn800D6974Route *route;
    f32 speed;
    s32 value;

    context = (Fn800D6974Context *)HOST(state->context_1C8);
    attached = (Fn800D6974Attached *)HOST(state->attached_1B4);
    route = (Fn800D6974Route *)HOST(context->route_1C);
    animation = route->count_00 > 3 ? fn_800D6974_valid(HOST(route->extra_10)) : 0;
    record = (Fn800D6974Record *)HOST(context->record_10);
    if (animation != 0) {
        if (record->count_00 > 12) {
            value = record->speed_34;
        } else {
            value = 100;
        }
        speed = 0.01f * (f32)value;
    } else {
        if (record->count_00 > 12) {
            value = record->speed_34;
        } else {
            value = -100;
        }
        speed = 0.01f * (f32)value;
        animation = route->count_00 > 2 ? fn_800D6974_valid(HOST(route->animation_0C)) : 0;
    }
    attached->animation_0C = GUEST(animation);
    state->speed_24C = speed;
    if (0.0f > speed) {
        attached->frame_10 = (f32)animation->length_04 - 1.0f;
    } else {
        attached->frame_10 = 0.0f;
    }
    path_object_apply_frame(attached);
    if (record->count_00 > 10) {
        value = record->phase_2C;
    } else {
        value = 0;
    }
    actor_switch_motion(1, state, 0.01f * (f32)value);
    state->branch_1EE = 1;
    motion_first_node_difference(&position, 10.0f * speed + attached->frame_10, animation, attached->frame_10);
    render_matrix_set_identity(&rotation);
    render_matrix_rotate_zyx(&rotation, state->rotation_044[0], state->rotation_044[1], state->rotation_044[2]);
    render_matrix_transform_direction(&rotation, &position, &state->direction_05C);
    origin = lbl_802B15A0;
    render_matrix_set_identity(&world);
    render_matrix_translate(&world, state->position_038.x, state->position_038.y, state->position_038.z);
    render_matrix_rotate_zyx(&world, state->rotation_044[0], state->rotation_044[1], state->rotation_044[2]);
    render_matrix_translate(&world, state->offset_0B4.x, state->offset_0B4.y, state->offset_0B4.z);
    render_matrix_transform_point(&world, &origin, &state->reference_158);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D6C04: start a door's motion --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * attached resource (+0x1B4) and record (+0x1C8) slots hold guest addresses
 * (guest.h), as do the record's parameter list (+0x10), its +0x1C list and that
 * list's entries (model_data.h). The attached resource (an collision_resource_find pool node)
 * keeps its retail 0x90-byte layout (ground_pool.h), so the animation it receives
 * at +0x0C is a guest address too, stored with GUEST().
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * Plays the actor's door animation forwards: takes chunk entry 3 as the attached
 * resource's animation, the speed from parameter word 12, starts it at its start
 * (or end for a negative speed), sets the phase from word 10 into channel 0, and
 * recomputes the actor's motion direction and reference point from the animation's
 * next frame.
 */

/*
 * door_motion_start: starts an animated door actor's motion.
 *
 * Game: plays a door's opening animation forwards.
 * In: state (the actor: attached resource +0x1B4, record +0x1C8, rotation +0x44, position
 *   +0x38); the record's parameter word 12 (speed) and word 10 (phase), and chunk entry 3 (the
 *   animation).
 * Out: nothing.
 * Side effects: gives the attached pool node the animation and its start frame (or end, for a
 *   negative speed), sets the speed (+0x24C) and channel 0's phase, and computes the motion
 *   direction (+0x5C) and reference point (+0x158).
 * Confirmed: read from code. With no animation and a negative speed it reads the length through
 *   address 4; docs/milestone-2-plan.md 5.4 names that null-page read, which this override keeps
 *   as retail does.
 */
void door_motion_start(Fn800D6974State *state)
{
    Fn800D6974Matrix rotation;
    Fn800D6974Matrix world;
    Fn800D6974Vec3 position;
    Fn800D6974Vec3 origin;
    Fn800D6974Context *context;
    Fn800D6974Animation *animation;
    Fn800D6C04Record *record;
    Fn800D6974Attached *attached;
    Fn800D6C04Route *route;
    f32 speed;
    s32 value;

    context = (Fn800D6974Context *)HOST(state->context_1C8);
    attached = (Fn800D6974Attached *)HOST(state->attached_1B4);
    record = (Fn800D6C04Record *)HOST(context->record_10);

    if (record->count_00 > 11) {
        value = record->speed_30;
    } else {
        value = 100;
    }
    speed = 0.01f * (f32)value;
    route = (Fn800D6C04Route *)HOST(context->route_1C);
    if (route->count_00 > 2) {
        animation = 0;
        if (route->animation_0C != 0) {
            animation = HOST(route->animation_0C);
        }
    } else {
        animation = 0;
    }
    attached->animation_0C = GUEST(animation);
    state->speed_24C = speed;
    if (0.0f > speed) {
        attached->frame_10 = (f32)animation->length_04 - 1.0f;
    } else {
        attached->frame_10 = 0.0f;
    }
    path_object_apply_frame(attached);
    if (record->count_00 > 9) {
        value = record->phase_28;
    } else {
        value = 0;
    }
    actor_switch_motion(0, state, 0.01f * (f32)value);
    state->branch_1EE = 0;
    motion_first_node_difference(&position, 10.0f * speed + attached->frame_10, animation, attached->frame_10);
    render_matrix_set_identity(&rotation);
    render_matrix_rotate_zyx(&rotation, state->rotation_044[0], state->rotation_044[1], state->rotation_044[2]);
    render_matrix_transform_direction(&rotation, &position, &state->direction_05C);
    origin = lbl_802B15A0;
    render_matrix_set_identity(&world);
    render_matrix_translate(&world, state->position_038.x, state->position_038.y, state->position_038.z);
    render_matrix_rotate_zyx(&world, state->rotation_044[0], state->rotation_044[1], state->rotation_044[2]);
    render_matrix_translate(&world, state->offset_0B4.x, state->offset_0B4.y, state->offset_0B4.z);
    render_matrix_transform_point(&world, &origin, &state->reference_158);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D6E1C: route object mode setup from the kind-8 record --- */

/*
 * Departure from the decomp: the field message queue field_message_queue keeps its retail 0x10-byte records
 * of four u32 words, so the posted object at +0x0C is a guest address (guest.h), as
 * script_command_post_object posts it, instead of a pointer that would make the record 0x18 bytes
 * on a 64-bit host. The object (the task's 0x270-byte actor payload) keeps its
 * retail layout, so its record slot (+0x1C8) holds a guest address too.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Looks up the kind-8 record of the object's item. With an object, the level is its
 * +0x1C word minus 1 (or the object's own level when 0) and the object is marked
 * finished (state 2). The record's status (high half of +0x08) sets the flag bytes
 * and returns mode 5 or 7 (statuses 0..2), switches the level (3, returns 2) or sets
 * or clears bit 0 of +0x188 (4/5). It returns -1 without a record.
 */

s32 route_object_mode_setup(Fn800D6E1CObject *object)
{
    s8 level;
    s32 result = -1;
    Fn800D6E1CRecord *record;
    Fn800D6E1CSub *sub;
    s8 mode;
    s32 value;

    record = field_record_find_lowest(8, ((Fn800D6E1CItem *)HOST(object->item_1C8))->id_04);
    if (record != 0) {
        sub = (Fn800D6E1CSub *)HOST(record->sub_0C);
        if (sub != 0) {
            level = sub->level_1C == 0 ? object->level_1EE : sub->level_1C - 1;
            sub->state_00 = 2;
        }
        switch (record->flags_08 >> 16) {
        case 0:
            mode = level == 0 ? 6 : 8;
            object->flag_1ED = 0;
            object->flag_1EC = 1;
            if (mode == 6) {
                object->flag_1EF = 1;
                value = 5;
            } else {
                value = 7;
                object->flag_1EF = 0;
            }
            result = value;
            break;
        case 1:
            mode = level == 0 ? 6 : 8;
            object->flag_1ED = 1;
            object->flag_1EC = 1;
            if (mode == 6) {
                object->flag_1EF = 1;
                value = 5;
            } else {
                value = 7;
                object->flag_1EF = 0;
            }
            result = value;
            object->flag_1ED = 0;
            object->flag_1EC = 0;
            break;
        case 2:
            mode = level == 0 ? 6 : 8;
            object->flag_1ED = 1;
            object->flag_1EC = 1;
            if (mode == 6) {
                object->flag_1EF = 1;
                value = 5;
            } else {
                value = 7;
                object->flag_1EF = 0;
            }
            result = value;
            break;
        case 3:
            object->flag_1ED = 0;
            object->flag_1EC = 0;
            value = level;
            if (value == 0) {
                door_motion_start(object);
            } else {
                door_actor_motion_start(object);
            }
            object->level_1EE = value;
            result = 2;
            object->flag_1EF = value;
            break;
        case 4:
            object->flags_188 |= 1;
            break;
        case 5:
            object->flags_188 &= 0xFFFFFFFE;
            break;
        }
    }
    return result;
}

/* --- 0x800D701C: attach a door actor's resources --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its attached
 * resource (+0x1B4), record (+0x1C8) and secondary resource (+0x25C) slots hold
 * guest addresses (guest.h), as do the record's parameter list (+0x10), its +0x1C
 * list and that list's entries (model_data.h); entry 3 is only tested. The attached
 * resource (an collision_resource_find pool node) keeps its retail 0x90-byte layout
 * (ground_pool.h), so the transform pointers it binds to the actor (+0x1C, +0x24,
 * +0x28, +0x2C) are guest addresses too, stored with GUEST().
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a record returns 1. Attaches the resource of the record's key, bound to
 * the actor's position and rotation; when the +0x1C list has a third entry also
 * binds the offset position and rotation, and sets the door's mode from its kind-8
 * message (route_object_mode_setup) or, without one, closed (5) or open (2) by field_stage_path.
 * Attaches the secondary resource named by parameter word 1 (none when negative).
 * Returns the mode.
 */

s32 door_actor_attach(Fn800D701CObject *object)
{
    Fn800D701CItem *item = (Fn800D701CItem *)HOST(object->item_1C8);
    Fn800D701CHandle *handle;
    Fn800D701CList *options;
    u32 extra;
    s32 value;
    s32 id;
    s32 result = 1;

    if (item == 0) {
        return 1;
    }
    handle = ((Fn800D701CHandle * (*)(s32, u16))collision_resource_find)(0xFFFF, (u16)item->id_04);
    object->handle_1B4 = GUEST(handle);
    object->flag_1ED = object->flag_1EC = extra = 0;
    if (handle != 0) {
        handle->position_1C = GUEST(object->position_38);
        handle->rotation_24 = GUEST(object->rotation_44);
        options = (Fn800D701CList *)HOST(item->options_1C);
        if (options->count_00 > 2 && options->extra_0C != 0) {
            extra = options->extra_0C;
        }
        if (extra != 0) {
            handle->extra_position_28 = GUEST(object->extra_position_B4);
            handle->extra_rotation_2C = GUEST(object->extra_rotation_C0);
            object->mode_16C = 1;
            object->flag_1EE = 0;
            value = route_object_mode_setup(object);
            if ((s8)value < 0) {
                if (field_stage_path[0] == 0) {
                    object->timer_250 = 1.0f;
                    object->flag_1ED = 0;
                    object->flag_1EC = 1;
                    object->flag_1EF = 1;
                    result = 5;
                } else {
                    result = 2;
                }
            } else {
                result = value;
            }
        }
        pool_resource_set_matrices(handle);
    }
    if (((Fn800D701CList *)HOST(item->entries_10))->count_00 > 0) {
        id = ((Fn800D701CList *)HOST(item->entries_10))->first_04;
        if (id >= 0) {
            object->secondary_25C = GUEST(((Fn800D701CHandle * (*)(s32, u16))collision_resource_find)(0xFFFF, (u16)id));
        } else {
            object->secondary_25C = 0;
        }
    }
    return result;
}

/* --- 0x800D7190: the door actor task --- */

#define NULL ((void *)0)

#define CONTEXT(state) ((Context *)HOST((state)->context_1C8))

/*
 * Departure from the decomp: the task's slot 0
 * is at host +0x28 (task.h); the actor (its 0x270-byte payload) and the player
 * actor keep their retail layout, so the model (+0xE4, only tested), attached
 * resource (+0x1B4), collision (+0x1B8), record (+0x1C8) and secondary resource
 * (+0x25C) slots hold guest addresses (guest.h), as does the record's parameter
 * list (+0x10, model_data.h). The attached resource (an collision_resource_find pool node) keeps its
 * retail 0x90-byte layout (ground_pool.h), so its animation (+0x0C) is a guest
 * address, read through HOST(). The decomp reads the player's collision state
 * (ground_probe_state_new, 0x34 bytes of scalars) through the same view, for its key at +0x2A.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Initialises the door (door_actor_attach picks its mode) with the priority from
 * parameter word 3. Every state follows the secondary resource and polls the door's
 * kind-8 message (route_object_mode_setup); closed doors open (states 4, 6/8) when the player
 * stands on the door's ground and moves through it, opening/closing plays the
 * attached animation (door_motion_start/door_actor_motion_start, states 5/7) to its end. Draws the
 * door while it has a model and is active.
 */

static inline void update_attached_position(MotionState *state) {
    Attached *attached = (Attached *)HOST(state->attached_1B4);
    void *transform;

    if (attached != NULL) {
        pool_resource_moved(attached);
        transform = HOST(state->update_position_25C);
        if (transform != NULL) {
            resource_carry_point_two(&state->position_038, &state->position_038, transform);
            if ((state->position_038.x != attached->position_30.x) ||
                (state->position_038.y != attached->position_30.y) ||
                (state->position_038.z != attached->position_30.z)) {
                attached->flags_06 |= 1;
            }
        }
    }
}

void door_actor_task(MotionTask *task) {
    Fn800D6974Vec3 delta;
    f32 world_z;
    f32 world_y;
    f32 saved_frame_state1;
    f32 saved_frame_state2;
    f32 saved_frame_state3;
    f32 saved_frame_state4;
    f32 saved_frame_state5;
    f32 saved_frame_state6;
    f32 saved_frame_state7;
    f32 saved_frame_state8;
    s32 initial_count;
    s32 transition_ready;
    s32 use_alternate_state;
    s8 next_state_2;
    s8 next_state_3;
    s8 next_state_4;
    u8 current_state;
    u8 next_state_4_branch;
    u8 next_state_5;
    u8 next_state_6;
    u8 next_state_7;
    u8 next_state_8;
    MotionState *state;
    Record *record;
    Attached *current_target;
    Attached *current_attachment;

    current_state = task->state_19;
    state = task->motion_24;
    switch ((s32) current_state) {
    case 0x0:
        object_textures_register(state);
        task->state_19 = ((u8 (*)(MotionState *))door_actor_attach)(state);
        record = (Record *)HOST(CONTEXT(state)->record_10);
        if ((s32) record->count_00 > 3) {
            initial_count = record->initial_count_10;
        } else {
            initial_count = 0;
        }
        if (initial_count > 0) {
            task->initial_count_20 = lbl_80349520 + (f32) initial_count;
        }
        break;
    case 0x1:
        update_attached_position(state);
        ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state1 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state1;
            return;
        }
        break;
    case 0x2: {
        update_attached_position(state);
        next_state_2 = ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if (next_state_2 > 0) {
            task->state_19 = (u8) next_state_2;
        }
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state2 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state2;
            return;
        }
        break;
    }
    case 0x3: {
        update_attached_position(state);
        next_state_3 = ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if (next_state_3 > 0) {
            task->state_19 = (u8) next_state_3;
        } else {
            use_alternate_state = 0;
            if ((WorldState *) (*(WorldState * *)&player_actor) != NULL) {
                current_attachment = (Attached *)HOST((*(WorldState * *)&player_actor)->current_1B8);
                if ((current_attachment != NULL) && ((u16) CONTEXT(state)->identity_04 != current_attachment->identity_2A)) {
                    use_alternate_state = 1;
                }
            }
            if (use_alternate_state != 0) {
                task->state_19 = 4;
            }
        }
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state3 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state3;
            return;
        }
        break;
    }
    case 0x4: {
        update_attached_position(state);
        next_state_4 = ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if (next_state_4 > 0) {
            task->state_19 = (u8) next_state_4;
        } else {
            if ((WorldState *) (*(WorldState * *)&player_actor) == NULL) {
                transition_ready = 0;
            } else {
                current_target = (Attached *)HOST((*(WorldState * *)&player_actor)->current_1B8);
                transition_ready = 0;
                if ((current_target != NULL) && ((u16) CONTEXT(state)->identity_04 == current_target->identity_2A)) {
                    world_y = (*(WorldState * *)&player_actor)->position_038.y;
                    world_z = (*(WorldState * *)&player_actor)->position_038.z;
                    delta.x = (*(WorldState * *)&player_actor)->position_038.x - state->reference_158.x;
                    delta.y = world_y - state->reference_158.y;
                    delta.z = world_z - state->reference_158.z;
                    if (0.0f < vector_dot_product(&delta, state->orientation_05C)) {
                        transition_ready = 1;
                    }
                }
            }
            if (transition_ready != 0) {
                next_state_4_branch = 8;
                if ((s8) (u8) state->branch_1EE == 0) {
                    next_state_4_branch = 6;
                }
                task->state_19 = next_state_4_branch;
            }
        }
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state4 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state4;
            return;
        }
        break;
    }
    case 0x5: {
        update_attached_position(state);
        ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        door_motion_start(state);
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state5 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state5;
        }
        next_state_5 = 6;
        if ((s8) (u8) state->branch_1ED != 0) {
            next_state_5 = 3;
        }
        task->state_19 = next_state_5;
        return;
    }
    case 0x6: {
        Attached *moving;
        s32 ended;
        f32 lower_bound;
        f32 step;
        f32 upper_bound;

        update_attached_position(state);
        ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if (!(state->flags_188 & 1)) {
            moving = (Attached *)HOST(state->attached_1B4);
            ended = 0;
            step = state->speed_24C;
            lower_bound = 0.0f;
            moving->value_10 = moving->value_10 + step;
            if (lower_bound > step) {
                if (lower_bound >= moving->value_10) {
                    moving->value_10 = lower_bound;
                    ended = 1;
                }
            } else {
                upper_bound = (f32) ((Record *)HOST(moving->record_0C))->identity_04 - 1.0f;
                if (upper_bound <= moving->value_10) {
                    moving->value_10 = upper_bound;
                    ended = 1;
                }
            }
            path_object_apply_frame(moving);
            if (ended != 0) {
                next_state_6 = 2;
                if ((s8) (u8) state->next_1EC != 0) {
                    next_state_6 = 7;
                }
                task->state_19 = next_state_6;
            }
        }
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state6 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state6;
            return;
        }
        break;
    }
    case 0x7: {
        update_attached_position(state);
        ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        door_actor_motion_start(state);
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state7 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state7;
        }
        next_state_7 = 8;
        if ((s8) (u8) state->branch_1ED != 0) {
            next_state_7 = 3;
        }
        task->state_19 = next_state_7;
        return;
    }
    case 0x8: {
        Attached *moving;
        s32 ended;
        f32 lower_bound;
        f32 step;
        f32 upper_bound;

        update_attached_position(state);
        ((s8 (*)(MotionState *))route_object_mode_setup)(state);
        if (!(state->flags_188 & 1)) {
            moving = (Attached *)HOST(state->attached_1B4);
            ended = 0;
            step = state->speed_24C;
            lower_bound = 0.0f;
            moving->value_10 = moving->value_10 + step;
            if (lower_bound > step) {
                if (lower_bound >= moving->value_10) {
                    moving->value_10 = lower_bound;
                    ended = 1;
                }
            } else {
                upper_bound = (f32) ((Record *)HOST(moving->record_0C))->identity_04 - 1.0f;
                if (upper_bound <= moving->value_10) {
                    moving->value_10 = upper_bound;
                    ended = 1;
                }
            }
            path_object_apply_frame(moving);
            if (ended != 0) {
                next_state_8 = 2;
                if ((s8) (u8) state->next_1EC != 0) {
                    next_state_8 = 5;
                }
                task->state_19 = next_state_8;
            }
        }
        if ((state->handle_0E4 != 0) && (fade_layer_object_shown(state) != 0)) {
            saved_frame_state8 = state->frame_190;
            if (state->flags_188 & 1) {
                state->frame_190 = 0.0f;
            }
            route_object_draw_with_textures(state);
            state->frame_190 = saved_frame_state8;
            return;
        }
        break;
    }
    case 0xFE:
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800D7B04: whether the field mode byte is not 2 --- */

/*
 * field_mode11_not_two: whether the field mode byte is not 2.
 *
 * Game: script_byte_variables +0x11 != 2; the ship route update asks.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   mode 2 is is not worked out
 */
int field_mode11_not_two(void) {
    return script_byte_variables.mode_11 != 2;
}
