/*
 * selector_record: the selector object's work-slot record..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef unsigned char u8;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef float f32;

typedef struct ShipSelectorUpdateWorkRecordRecord {
    u8 pad_00[4];
    s8 mode_04;
    u8 field_05;
    s8 field_06;
    u8 field_07;
    u8 pad_08[0x0F];
    s8 active_17; /* base selection (ship_animation_transition_handoff base_17) */
    u8 pad_18[2];
    s16 field_1A; /* transition-running flag (changing_1A) */
    u8 pad_1C[4];
    s16 field_20;
    u8 pad_22[0x10];
    s16 field_32;
    u8 pad_34[0x1C];
    s32 field_50; /* sample cached */
    float value_54;
    float value_58;
    float value_5C;
    s32 value_60;
    s32 value_64;
    s32 value_68;
} ShipSelectorUpdateWorkRecordRecord;

typedef struct ShipSelectorUpdateWorkRecordNode {
    ShipSelectorUpdateWorkRecordRecord *record_00;
    void *transform_04;
    void *buffer_08;
} ShipSelectorUpdateWorkRecordNode;

typedef struct ShipSelectorUpdateWorkRecordState {
    u8 pad_000[0x23C];
    GuestPtr node_23C;
} ShipSelectorUpdateWorkRecordState;

typedef struct ShipSelectorUpdateWorkRecordSample {
    float x;
    float y;
    float z;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
    u8 pad_18[0x10];
} ShipSelectorUpdateWorkRecordSample;

typedef struct ShipSelectorRecordSettleState {
    u8 pad_00[0x24];
    u32 flags_24;
    u8 pad_28[0x10];
    float transform_38[3];
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    int ready_50;
    u8 pad_54[0x0C];
    u32 value_60;
    u32 value_64;
    u32 value_68;
} ShipSelectorRecordSettleState;

typedef struct Object {
    u8 pad00[4];
    u8 kind04;
    u8 pad05[0x2F];
    u16 field34;
} Object;

typedef struct Transform {
    u8 matrix00[0x40];
    u8 matrix40[0x40];
    u8 matrix80[0x40];
    u8 padC0[0x9B0];
    s32 countdownA70;
} Transform;

typedef struct Slot {
    Object *object;
    Transform *transform;
} Slot;

typedef struct Task {
    u8 pad00[0x19];
    u8 state19;
    u8 pad1A[0xA];
    FieldActor *route24;
} Task;

_Static_assert(__builtin_offsetof(ShipSelectorUpdateWorkRecordNode, buffer_08) == 2 * sizeof(void *), "work slot motion is its third host pointer (ship_selector_create_work_slot)");
_Static_assert(__builtin_offsetof(ShipSelectorUpdateWorkRecordState, node_23C) == 0x23C, "actor work slot is retail +0x23C");

extern u8 script_byte_variables[];
extern u32 lbl_80346EC8;
extern s32 ship_route_entry_index;

extern void route_task_release(Task *);
/* skies: the definition takes an unused float first and no task, so this passes 0.0f and drops the task: Windows x64
   numbers argument registers by position, and the route and object must arrive second and third */
extern void ship_spec_value_match_flag(f32 unused, FieldActor *, Object *);
extern void ship_selector_event_probe_and_toggle(FieldActor *, Object *);
extern void ship_selector_event_apply_mode(FieldActor *, Object *);
extern void ship_selector_draw_actor(FieldActor *, Slot *);
extern void ship_selector_update(FieldActor *, Slot *);
extern void ship_selector_resources_free(Slot *);
extern Slot *ship_selector_create_work_slot(FieldActor *);
extern void ship_selector_dispatch_updates(FieldActor *, void *, Object *);
extern void matrix_transform_copy_to_object(FieldActor *, void *, u8);
extern void ship_selector_route_callback(void);
extern void ship_path_sample_forward(ShipSelectorUpdateWorkRecordSample *output, s32 mode, float angle);
extern void ship_route_record_set_byte_07(u8 *object, u8 value);
extern int ship_positions_within_10_then_sample(void *unused, float first_angle, float second_angle);
extern void ship_route_slot_route_callback(void);
extern void ship_owner_bind_matrices(s32, void *, void *);
extern void ship_route_owner_register(s32, FieldActor *, void *, void (*)(void));
extern void ship_context_apply_position_rotation(void *, FieldActor *);
extern s32 script_actor_step(FieldActor *);
extern void script_handler_install(FieldActor *, s32, void (*)(void));
extern void actor_script_state_free(FieldActor *);
extern void actor_script_state_create(Task *);
extern void arena_free_list0_clone(void *);
extern void *arena_allocate_counted_flagged_list0(s32, s32);
extern s32 script_request_queue(u32 identifier);
extern void texture_cache_release_list(void *, s32);
extern void texture_cache_register_list(void *);
extern void render_matrix_set_identity(void *);

void ship_selector_update_work_record(ShipSelectorUpdateWorkRecordState *state);
void ship_selector_record_settle(ShipSelectorRecordSettleState *state, ShipSelectorRecordSettleState *nested, u32 mask);
void ship_route_slot_task(Task *task);

/* --- 0x80127BC0: update a selector object's work-slot record --- */

/*
 * Departure from the decomp: the state is the actor (its 0x270-byte payload: ship_selector_route_callback passes the
 * route callback's primary), which keeps its retail layout. Its work slot at +0x23C
 * holds a guest address (ship_route_slot_task and ship_selector_follower_task store ship_selector_create_work_slot's slot with
 * skies_guest_address). The decomp declares a pointer there, which on a 64-bit host
 * reads 8 bytes from +0x240. The work slot itself is the host object ship_selector_create_work_slot
 * builds (object, transform, motion, effect: host pointers), so the motion the decomp
 * reads at +0x08 is its third host pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout).
 *
 * Caches the first non-zero sample (ship_path_sample_forward) in the record, clears the motion's
 * first word, then applies the record's mode 0x18/0x19/0x1B/0x1D to its base selection
 * (+0x17), mirrored into script_byte_variables[0xC0].
 */

void ship_selector_update_work_record(ShipSelectorUpdateWorkRecordState *state) {
    ShipSelectorUpdateWorkRecordNode *node = HOST(state->node_23C);
    ShipSelectorUpdateWorkRecordRecord *record = node->record_00;
    ShipSelectorUpdateWorkRecordSample sample;

    if (node->buffer_08 != 0) {
        *(s32 *)node->buffer_08 = 0;
    }

    if (record->field_50 == 0) {
        ship_path_sample_forward(&sample, 1, 0.0f);
        if (0.0f != sample.x ||
            0.0f != sample.y ||
            0.0f != sample.z ||
            0 != sample.angle_x ||
            0 != sample.angle_y ||
            0 != sample.angle_z) {
            record->value_54 = sample.x;
            record->value_58 = sample.y;
            record->value_5C = sample.z;
            record->value_60 = sample.angle_x;
            record->value_64 = sample.angle_y;
            record->value_68 = sample.angle_z;
            record->field_50 = 1;
        }
    }

    /* Gate below: current weighted entry (ship_route_entry_index) is 0 or this
       record's field_20. */
    switch (record->mode_04) {
    case 0x19:
        if (record->active_17 == 2) {
            break;
        }
        if (!((ship_route_entry_index == 0) | (ship_route_entry_index == record->field_20))) {
            break;
        }
        if (record->active_17 == 3) {
            record->field_32 = 0;
            record->active_17 = 2;
            script_byte_variables[0xC0] = record->active_17;
            record->field_1A = 0;
            record->field_06 = -1;
            record->field_05 = 2;
            ship_route_record_set_byte_07((u8 *)record, 0);
            break;
        }
        /* fall through */
    case 0x18:
        if (record->active_17 == 0) {
            break;
        }
        if (!((ship_route_entry_index == 0) | (ship_route_entry_index == record->field_20))) {
            break;
        }
        record->active_17 = 0;
        script_byte_variables[0xC0] = record->active_17;
        record->field_1A = 0;
        record->field_06 = -1;
        record->field_05 = 0;
        ship_route_record_set_byte_07((u8 *)record, 0);
        script_request_queue(0x74CC); /* id 0x74CC: meaning unknown */
        break;

    case 0x1D:
        if (ship_route_entry_index == 0) {
            ship_selector_record_settle(state, record, 0x100);
        }
        break;

    case 0x1B:
        if (record->active_17 == 0) {
            break;
        }
        if (!((ship_route_entry_index == 0) | (ship_route_entry_index == record->field_20))) {
            break;
        }
        record->active_17 = 0;
        break;
    }
}

/* --- 0x80127E24: settle a selector record at its sampled position --- */

/*
 * ship_selector_record_settle: settle a selector record at its sampled position.
 *
 * Game: initialises the transform and, when within the 10 and 12 bounds (ship_positions_within_10_then_sample), copies the
 *   angles to the nested record and clears the request.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_record_settle(ShipSelectorRecordSettleState *state,
                 ShipSelectorRecordSettleState *nested,
                 u32 mask) {
    ship_path_sample_forward(state->transform_38, 1, 0.0f);

    if (ship_positions_within_10_then_sample(state, 10.0f, 12.0f)) {
        nested->value_44 = state->value_44;
        nested->value_48 = state->value_48;
        nested->value_4C = state->value_4C;
        nested->flags_24 &= ~mask;
        nested->flags_24 |= 0x20;
    } else if (nested->ready_50 != 0) {
        if (mask & 0x80) {
            u32 value = nested->value_60;
            state->value_44 = value;
            nested->value_44 = value;
        }
        if (mask & 0x100) {
            u32 value = nested->value_64;
            state->value_48 = value;
            nested->value_48 = value;
        }
        if (mask & 0x200) {
            u32 value = nested->value_68;
            state->value_4C = value;
            nested->value_4C = value;
        }
        nested->flags_24 &= ~(1u << 5);
        nested->flags_24 |= mask;
    }
}

/* --- 0x80127F20: task: a route slot --- */

/*
 * ship_route_slot_task: task: a route slot.
 *
 * Game: states 0 and 0xFE allocate and set up the model; the update runs as the decompiled source.
 * In: the task.
 * Out: none.
 * Side effects: allocates; writes the task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_slot_task(Task *task)
{
    FieldActor *route;
    Slot *slot;
    Transform *transform;
    void *destination;
    Object *object;
    route = task->route24;
    switch (task->state19) {
    case 0:
    case 0xFE:
        texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        route->model_1E4 = skies_guest_address(arena_allocate_counted_flagged_list0(1, 0x88));
        actor_script_state_create(task);
        script_handler_install(route, 1, ship_route_slot_route_callback);
        slot = ship_selector_create_work_slot(route);
        route->work = skies_guest_address(slot);
        transform = slot->transform;
        ship_route_owner_register(1, route, transform->matrix80, ship_selector_route_callback);
        ship_owner_bind_matrices(1, transform, transform->matrix40);
        task->state19 = 1;
        break;
    case 1:
        slot = ((Slot *)skies_host_address(route->work));
        transform = slot->transform;
        object = slot->object;
        if (script_actor_step(task->route24) != 0) {
            render_matrix_set_identity(transform->matrix40);
            ship_selector_event_probe_and_toggle(route, object);
            ship_context_apply_position_rotation(transform->matrix40, route);
            break;
        }
        destination = transform->matrix80;
        ship_selector_event_apply_mode(route, object);
        ship_selector_draw_actor(route, slot);
        ship_path_sample_forward(&route->position, 1, 0.0f);
        ship_selector_dispatch_updates(route, destination, object);
        ship_selector_update(route, slot);
        ship_spec_value_match_flag(0.0f, route, object);
        matrix_transform_copy_to_object(route, destination, object->kind04);
        object->field34 = 0;
        if (transform->countdownA70 != 0)
            transform->countdownA70--;
        break;
    case 0xFF:
        ship_selector_resources_free(((Slot *)skies_host_address(route->work)));
        route->work = 0;
        arena_free_list0_clone(((void *)skies_host_address(route->model_1E4)));
        route->model_1E4 = 0;
        lbl_80346EC8 = 0;
        actor_script_state_free(task->route24);
        if (route->resource_100 != 0)
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        route_task_release(task);
        break;
    }
}
