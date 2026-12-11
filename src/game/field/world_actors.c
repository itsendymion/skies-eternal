/*
 * world_actors: three actor tasks on the world map.
 */

#include "vec3f.h"
#include "field_actor.h"
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct ShipOrbitingFollowerTaskParams {
    u8 pad_00[0x2C];
    u32 orbit_2C;
    u32 lift_30;
    u32 pull_34;
} ShipOrbitingFollowerTaskParams;

typedef struct ShipOrbitingFollowerTaskSource {
    u8 pad_00[0x10];
    unsigned int params_10 /* guest address: ShipOrbitingFollowerTaskParams * */;
} ShipOrbitingFollowerTaskSource;

typedef struct ShipOrbitingFollowerTaskRoute {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[4];
    s32 yaw_48;
    u8 pad_04C[0xB4];
    unsigned int model_100 /* guest address: void * */;
    u8 pad_104[0xC4];
    unsigned int source_1C8 /* guest address: ShipOrbitingFollowerTaskSource * */;
    u8 pad_1CC[0x40];
    s32 angle_20C;
    u32 orbit_210;
    u32 lift_214;
    u8 pad_218[0x24];
    f32 anchor_23C[3];
    u8 pad_248[4];
    f32 drift_24C[3];
    f32 pull_258;
} ShipOrbitingFollowerTaskRoute;

typedef struct ShipOrbitingFollowerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    ShipOrbitingFollowerTaskRoute *route_24;
} ShipOrbitingFollowerTaskTask;

typedef struct PlayerStandInChildTaskChild {
    u8 pad_000[0x100];
    unsigned int resource /* guest address: void * */;
    u8 pad_104[0x6C];
    u16 field_170;
    u16 field_172;
} PlayerStandInChildTaskChild;

typedef struct PlayerStandInChildTaskObject {
    u8 pad_00[0x19];
    u8 state;
    u8 pad_1A[0xA];
    PlayerStandInChildTaskChild *child;
} PlayerStandInChildTaskObject;

extern s32 player_ship_placed;
extern FieldActor *player_actor;

extern void route_task_release(ShipOrbitingFollowerTaskTask *task);
extern void player_act_update(PlayerStandInChildTaskObject *object);
extern s32 script_actor_step(ShipOrbitingFollowerTaskRoute *route);
extern void actor_script_state_free(ShipOrbitingFollowerTaskRoute *route);
extern void actor_script_state_create(ShipOrbitingFollowerTaskTask *task);
extern s32 actor_poll_sync_record(ShipOrbitingFollowerTaskRoute *route);
extern void task_flag_finished_set(PlayerStandInChildTaskObject *object);
extern void route_object_draw_with_textures(ShipOrbitingFollowerTaskRoute *route);
extern void texture_cache_release_list(void *model, s32 mode);
extern void texture_cache_register_list(void *model);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern void *memcpy(void *destination, const void *source, u32 size);

void ship_orbiting_follower_task(ShipOrbitingFollowerTaskTask *task);
void player_stand_in_child_task(PlayerStandInChildTaskObject *object);
void player_stand_in_child_start_task(PlayerStandInChildTaskObject *object);

/* --- 0x8010D8C0: task of an object that circles the player's ship --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_orbiting_follower_task: task of an object that circles the player's ship.
 *
 * Game: reads its radius, lift and pull, then each frame eases its anchor after the ship and its
 *   heading round it, and sets its position and yaw.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_orbiting_follower_task(ShipOrbitingFollowerTaskTask *task)
{
    ShipOrbitingFollowerTaskRoute *route;
    f32 anchor[3];
    f32 scaled[3];
    f32 orbit;
    f32 lift;
    s32 facing;
    s32 heading;
    s32 delta;
    s32 i;

    route = task->route_24;
    if (player_actor == 0) {
        return;
    }
    if (task->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        texture_cache_register_list(((void *)skies_host_address(route->model_100)));
        route->orbit_210 = ((ShipOrbitingFollowerTaskParams *)skies_host_address(((ShipOrbitingFollowerTaskSource *)skies_host_address(route->source_1C8))->params_10))->orbit_2C;
        route->lift_214 = ((ShipOrbitingFollowerTaskParams *)skies_host_address(((ShipOrbitingFollowerTaskSource *)skies_host_address(route->source_1C8))->params_10))->lift_30;
        route->pull_258 = (f32)((ShipOrbitingFollowerTaskParams *)skies_host_address(((ShipOrbitingFollowerTaskSource *)skies_host_address(route->source_1C8))->params_10))->pull_34 / 66.0f;
        memcpy(route->anchor_23C, player_actor->position_xyz, 0xC);
        actor_script_state_create(task);
        task->state_19++;
        /* fall through */
    case 1:
        if (actor_poll_sync_record(route) == 1) {
            task->state_19 = 2;
        }
        break;
    case 2:
        orbit = (f32)(s32)route->orbit_210 / 10.0f;
        lift = (f32)(s32)route->lift_214 / 10.0f;
        facing = 0xC000 - player_actor->angle;
        heading = player_actor->heading_C4;
        memcpy(anchor, route->anchor_23C, 0xC);
        if (player_actor->position_xyz[0] > anchor[0] + 8400.0f) {
            anchor[0] += 16800.0f;
        } else if (player_actor->position_xyz[0] < anchor[0] - 8400.0f) {
            anchor[0] = anchor[0] - 16800.0f;
        }
        if (player_actor->position_xyz[2] > anchor[2] + 7200.0f) {
            anchor[2] += 14400.0f;
        } else if (player_actor->position_xyz[2] < anchor[2] - 7200.0f) {
            anchor[2] = anchor[2] - 14400.0f;
        }
        for (i = 0; i < 3; i++) {
            scaled[i] = route->pull_258 * (player_actor->position_xyz[i] - anchor[i]);
        }
        for (i = 0; i < 3; i++) {
            route->drift_24C[i] += (scaled[i] - route->drift_24C[i]) / 5.0f;
        }
        if (route->angle_20C > 0) {
            while (route->angle_20C >= 0x10000) {
                route->angle_20C -= 0x10000;
            }
        } else {
            while (route->angle_20C < 0) {
                route->angle_20C += 0x10000;
            }
        }
        if (heading > 0) {
            while (heading >= 0x10000) {
                heading -= 0x10000;
            }
        } else {
            while (heading < 0) {
                heading += 0x10000;
            }
        }
        if (heading > route->angle_20C) {
            delta = heading - route->angle_20C;
            if (delta > 0x8000) {
                route->angle_20C = route->angle_20C - (0x10000 - heading + route->angle_20C) / 5;
            } else {
                route->angle_20C = route->angle_20C + delta / 5;
            }
        } else {
            delta = heading - route->angle_20C;
            if (delta < -0x8000) {
                route->angle_20C = route->angle_20C + (heading + 0x10000 - route->angle_20C) / 5;
            } else {
                route->angle_20C = route->angle_20C + delta / 5;
            }
        }
        route->position_38.x = orbit * angle_cosine_16bit(facing - route->angle_20C) + player_actor->position_xyz[0] - route->drift_24C[0];
        route->position_38.y = player_actor->position_xyz[1] - lift - route->drift_24C[1];
        route->position_38.z = orbit * angle_sine_16bit(facing - route->angle_20C) + player_actor->position_xyz[2] - route->drift_24C[2];
        delta = player_actor->angle + player_actor->heading_C4 / 3;
        route->yaw_48 = delta - 0x4000;
        memcpy(route->anchor_23C, player_actor->position_xyz, 0xC);
        if (script_actor_step(route) == 0) {
            route_object_draw_with_textures(route);
            if (actor_poll_sync_record(route) == 2) {
                task->state_19 = 1;
            }
        }
        break;
    case 0xFF:
        if (route->model_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->model_100)), 0);
            route->model_100 = 0;
            actor_script_state_free(route);
            route_task_release(task);
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8010DDBC: task of a child object that takes over the player's update --- */

/*
 * player_stand_in_child_task: task of a child object that takes over the player's update.
 *
 * Game: resets the child's action state, waits on its script (states 1 and 2), then runs
 *   player_act_update for it each frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_stand_in_child_task(PlayerStandInChildTaskObject *object)
{
    PlayerStandInChildTaskChild *child = object->child;

    switch (object->state) {
    case 0:
        child->field_170 = 0;
        child->field_172 = 0;
        if (child->resource != 0) {
            texture_cache_register_list(((void *)skies_host_address(child->resource)));
        }
        object->state = 1;
        break;
    case 1:
        route_object_draw_with_textures(child);
        break;
    case 2:
        route_object_draw_with_textures(child);
        break;
    case 3:
        player_act_update(object);
        break;
    case 0xFE:
        break;
    case 0xFF:
        if (child->resource != 0) {
            texture_cache_release_list(((void *)skies_host_address(child->resource)), 0);
        }
        task_flag_finished_set(object);
        break;
    default:
        break;
    }
}

/* --- 0x8010DE84: entry of player_stand_in_child_task that skips the wait --- */

/*
 * player_stand_in_child_start_task: entry of player_stand_in_child_task that skips the wait.
 *
 * Game: from state 0 resets the child and goes straight to state 2; otherwise runs player_stand_in_child_task.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_stand_in_child_start_task(PlayerStandInChildTaskObject *object)
{
    if (object->state == 0) {
        PlayerStandInChildTaskChild *child = object->child;

        child->field_170 = 0;
        child->field_172 = 0;
        if (child->resource != 0) {
            texture_cache_register_list(((void *)skies_host_address(child->resource)));
        }
        object->state = 2;
    } else {
        player_stand_in_child_task(object);
    }
}
