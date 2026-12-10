/*
 * route_object_tasks: seven route object tasks not yet worked out.
 */

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Vec3;

typedef struct Fn800CD270Route {
    u8 pad_000[0x1C];
    f32 field_01C;
    u8 pad_020[0x18];
    f32 position_038[3];
    s32 field_044;
    s32 field_048;
    s32 field_04C;
    f32 field_050;
    f32 field_054;
    f32 field_058;
    f32 field_05C;
    f32 field_060;
    f32 field_064;
    u8 pad_068[0x08];
    s32 field_070;
    u8 pad_074[0x70];
    unsigned int field_0E4 /* guest address: void * */;
    u8 pad_0E8[0x18];
    unsigned int field_100 /* guest address: void * */;
    u8 pad_104[0x18];
    f32 field_11C;
    f32 field_120;
    f32 field_124;
    u8 pad_128[0x34];
    f32 field_15C;
    u8 pad_160[0x0E];
    s16 field_16E;
    u8 pad_170[0x10];
    s32 field_180;
    u8 pad_184[0x28];
    unsigned int field_1AC /* guest address: void * */;
    unsigned int field_1B0 /* guest address: void * */;
    u8 pad_1B4[0x52];
    s16 field_206;
    u8 pad_208[0x04];
    s32 field_20C;
    u8 pad_210[0x3C];
    f32 field_24C;
} Fn800CD270Route;

typedef struct Fn800CD56CRoute Fn800CD56CRoute;
typedef struct Fn800CD56CState Fn800CD56CState;
typedef struct Fn800CD56CTask {
    u8 pad_00[0x08];
    Fn800CD56CState *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    Fn800CD56CRoute *route_24;
} Fn800CD56CTask;

typedef struct Fn800CD56CState {
    u8 pad_00[0x18];
    u8 flags_18;
} Fn800CD56CState;

typedef struct Fn800CD56CResource {
    u8 pad_00[0x18];
    s16 frame_count_18;
} Fn800CD56CResource;

typedef struct Fn800CD56CAnimation {
    s16 frame;
} Fn800CD56CAnimation;

typedef struct Fn800CD56CRoute {
    u8 pad_000[0x1C];
    f32 field_01C;
    u8 pad_020[0x18];
    f32 position_038[3];
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    f32 field_050;
    f32 field_054;
    f32 field_058;
    f32 field_05C;
    f32 field_060;
    f32 field_064;
    u8 pad_068[0x08];
    u32 field_070;
    u8 pad_074[0x70];
    unsigned int field_0E4 /* guest address: void * */;
    u8 pad_0E8[0x34];
    f32 field_11C;
    f32 field_120;
    f32 field_124;
    u8 pad_128[0x34];
    f32 field_15C;
    u8 pad_160[0x0E];
    s16 field_16E;
    u8 pad_170[0x10];
    s32 field_180;
    u8 pad_184[0x28];
    unsigned int field_1AC /* guest address: void * */;
    unsigned int field_1B0 /* guest address: Fn800CD56CAnimation * */;
} Fn800CD56CRoute;

typedef struct Fn800CD72CRoute Fn800CD72CRoute;
typedef struct Fn800CD72CTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Fn800CD72CRoute *route_24;
} Fn800CD72CTask;

typedef struct Fn800CD72CRoute {
    u8 pad_000[0x1C];
    float field_01C;
    u8 pad_020[0x18];
    float position_038[3];
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0x94];
    unsigned int field_E4 /* guest address: void * */;
    u8 pad_E8[0x18];
    unsigned int field_100 /* guest address: void * */;
    u8 pad_104[0x6A];
    s16 field_16E;
    u8 pad_170[0x10];
    s32 field_180;
    s32 field_184;
    u8 pad_188[0x24];
    unsigned int field_1AC /* guest address: void * */;
    unsigned int field_1B0 /* guest address: void * */;
    u8 pad_1B4[0x4E];
    s16 mode_202;
} Fn800CD72CRoute;

typedef struct Fn800CD72CSource {
    u8 pad_000[0x38];
    float position_038[3];
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0x134];
    s32 field_184;
} Fn800CD72CSource;

typedef struct Fn800CD72CState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    Fn800CD72CSource *source_24;
} Fn800CD72CState;

typedef struct Fn800CD924Route Fn800CD924Route;
typedef struct Fn800CD924State {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    Fn800CD924Route *route_24;
} Fn800CD924State;

typedef struct Fn800CD924Route Fn800CD924Route;
typedef struct Fn800CD924Object {
    u8 pad_00[0x08];
    Fn800CD924State *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    Fn800CD924Route *route_24;
} Fn800CD924Object;

typedef struct Fn800CD924Route {
    u8 pad_00[0x38];
    float field_38;
    float field_3C;
    float field_40;
    u32 field_44;
    u32 field_48;
    u8 pad_4C[0x98];
    unsigned int field_E4 /* guest address: void * */;
    u8 pad_E8[0x86];
    s16 field_16E;
    u8 pad_170[0x14];
    s32 field_184;
} Fn800CD924Route;

typedef struct Fn800CDA38Route Fn800CDA38Route;
typedef struct Fn800CDA38State {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    Fn800CDA38Route *route_24;
} Fn800CDA38State;

typedef struct Fn800CDA38Route Fn800CDA38Route;
typedef struct Fn800CDA38Task {
    u8 pad_00[0x08];
    Fn800CDA38State *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    Fn800CDA38Route *route_24;
} Fn800CDA38Task;

typedef struct Fn800CDA38Spec {
    u8 pad_00[0x2C];
    s32 speed_2C;
    s32 x_30;
    s32 y_34;
    s32 z_38;
} Fn800CDA38Spec;

typedef struct Fn800CDA38Resource {
    u8 pad_00[0x10];
    unsigned int spec_10 /* guest address: Fn800CDA38Spec * */;
} Fn800CDA38Resource;

typedef struct Fn800CDA38Route {
    u8 pad_000[0x38];
    f32 x_038;
    f32 y_03C;
    f32 z_040;
    s32 rotation_044[3];
    u8 pad_050[0x0C];
    f32 step_x_05C;
    f32 step_y_060;
    f32 step_z_064;
    u8 pad_068[0x64];
    f32 dest_x_0CC;
    f32 dest_y_0D0;
    f32 dest_z_0D4;
    u8 pad_0D8[0x2C];
    f32 target_x_104;
    f32 target_y_108;
    f32 target_z_10C;
    u8 pad_110[0x4C];
    f32 gravity_15C;
    u8 pad_160[0x0E];
    s16 field_16E;
    u8 pad_170[0x08];
    u16 id_178;
    u8 pad_17A[0x06];
    s32 ier_180;
    s32 done_184;
    u8 pad_188[0x40];
    unsigned int resource_1C8 /* guest address: Fn800CDA38Resource * */;
    u8 pad_1CC[0x30];
    s16 count_1FC;
    s16 field_1FE;
    s16 index_200;
    s16 index_202;
    s16 field_204;
    s16 phase_206;
    u8 pad_208[4];
    s32 seed_20C;
} Fn800CDA38Route;

typedef struct Fn800CDEF4Route Fn800CDEF4Route;
typedef struct Fn800CDEF4Task {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Fn800CDEF4Route *route_24;
} Fn800CDEF4Task;

typedef struct Fn800CDEF4Route Fn800CDEF4Route;
typedef struct Fn800CDEF4State {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    Fn800CDEF4Route *route_24;
} Fn800CDEF4State;

typedef struct Fn800CDEF4Record {
    u8 pad_00[0x24];
    s32 field_24;
} Fn800CDEF4Record;

typedef struct Fn800CDEF4Controller {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: Fn800CDEF4Record * */;
} Fn800CDEF4Controller;

typedef struct Fn800CDEF4Route {
    u8 pad_00[0xE8];
    u32 field_E8;
    u32 field_EC;
    u8 pad_F0[0x94];
    s32 field_184;
    u8 pad_188[0x08];
    f32 field_190;
    u8 pad_194[0x04];
    s32 field_198;
    u8 pad_19C[0x2C];
    unsigned int controller_1C8 /* guest address: Fn800CDEF4Controller * */;
    u8 pad_1CC[0x30];
    s16 field_1FC;
    u8 pad_1FE[0x02];
    s16 field_200;
} Fn800CDEF4Route;

typedef struct RouteObject RouteObject;
typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    RouteObject *route_24;
} RouteTask;

typedef struct RouteControllerRecord {
    u32 ready_00;
    u8 pad_04[0x24];
    s32 value_28;
} RouteControllerRecord;

typedef struct RouteController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: RouteControllerRecord * */;
    unsigned int record_14 /* guest address: RouteControllerRecord * */;
    u8 pad_18[0x04];
    unsigned int record_1C /* guest address: RouteControllerRecord * */;
} RouteController;

typedef struct RouteObject {
    u8 pad_00[0x38];
    f32 position_x;
    f32 position_y;
    f32 position_z;
    u8 pad_44[0x134];
    u16 selector_178;
    u8 pad_17A[0x06];
    s32 timer_180;
    u8 pad_184[0x44];
    unsigned int controller_1C8 /* guest address: RouteController * */;
    u8 pad_1CC[0x30];
    s16 pending_1FC;
    s16 pending_1FE;
    s16 child_index_200;
    u8 pad_202[0x04];
    s16 pending_206;
} RouteObject;

extern u8 uv_manager[];
extern const f32 lbl_803492F0;

extern void route_task_release_models(Fn800CD56CTask *task);
extern int object_textures_register(Fn800CD270Route *route);
extern void field_object_select_model(Fn800CD270Route *route, int index);
extern s32 fade_layer_object_shown(RouteObject *route);
extern void route_task_release(RouteTask *task);
extern Fn800CDA38Task *route_task_spawn_with_object(Fn800CDA38Task *task, void (*callback)(Fn800CDA38Task *), int id, Fn800CDA38Resource *resource);
extern void bound_sfx_start(s32 value_08, int value_0c, int value_0d, int value_18, void *field_2c, f32 value_1c, f32 value_20, f32 value_24, f32 value_28);
extern u32 actor_record_motion_entry(Fn800CDEF4Route *route, u32 index);
extern void rotation_scaled_fixed_vector(Vec3 *destination, const s32 rotation[2], s32 z, f32 scale);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3 *vector);
extern void *texture_slot_allocate_placeholder(void);
extern void *texture_slot_acquire(void *manager, void *key, void *resource, void *other, void *point);
extern void route_object_draw_with_textures(Fn800CDEF4Route *route);
extern void route_update_simple_draw_and_animate(Fn800CD56CRoute *route);
extern int route_object_draw_plain_wrapped(Fn800CD56CRoute *route);
extern void texcoord_clear_tree_flags(void *object);
extern void texcoord_translate_tree(void *object, int first, int second, int mode);
extern s32 game_rand(void);
extern f32 math_signed_sqrt(double value);

void lobbed_fragment_setup(Fn800CD270Route *route);
void lobbed_fragment_task(Fn800CD56CTask *task);
void lobbed_projectile_flame_task(Fn800CD72CTask *task);
void lobbed_projectile_trail_task(Fn800CD924Object *object);
void lobbed_projectile_task(Fn800CDA38Task *task);
void lobbed_burst_part_task(Fn800CDEF4Task *task);
void lobber_task(RouteTask *task);

/* --- 0x800CD270: set up a fragment thrown off a lobbed projectile --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * lobbed_fragment_setup: set up a fragment thrown off a lobbed projectile.
 *
 * Game: gives it a random life, a velocity spread about the projectile's, a random size that
 *   shrinks and a spin; a rising fragment uses the animated model 8, a falling one model 9 to 11.
 * In: the fragment.
 * Out: none.
 * Side effects: writes it; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_fragment_setup(Fn800CD270Route *route) {
    s32 rotation[3];
    s16 point[2];
    f32 random;
    f32 duration;

    duration = 0.1f +
               0.3f * (3.0517578e-5f * (f32)game_rand());
    route->field_24C = duration;
    angle_pitch_and_yaw_of_vector(rotation, (const Vec3 *)((u8 *)route + 0xCC));
    rotation_scaled_fixed_vector((Vec3 *)((u8 *)route + 0x5C), rotation, route->field_20C,
                duration);

    route->position_038[0] +=
        route->field_05C * (4.0f / duration);
    route->position_038[1] +=
        route->field_060 * (4.0f / duration);
    route->position_038[2] +=
        route->field_064 * (4.0f / duration);

    random = (f32)game_rand();
    route->field_050 = 3.0517578e-5f * random;
    random = (f32)game_rand();
    route->field_054 = 3.0517578e-5f * random;
    random = (f32)game_rand();
    route->field_058 = 3.0517578e-5f * random;
    route->field_11C = (1.0f - route->field_050) / 30.0f;
    route->field_120 = (1.0f - route->field_054) / 30.0f;
    route->field_124 = (1.0f - route->field_058) / 30.0f;

    route->field_04C =
        (s32)(((f32)game_rand() * 3.0517578e-5f) * 65536.0f);

    if (0.0f < route->field_060) {
        field_object_select_model(route, 8);
        if (object_textures_register(route) != 0) {
            point[1] = 0x20;
            point[0] = 0x20;
            route->field_1AC = skies_guest_address(texture_slot_acquire(
                uv_manager, ((void *)skies_host_address(route->field_0E4)), ((void *)skies_host_address(route->field_100)),
                ((void *)skies_host_address(route->field_100)), point));
            route->field_1B0 = skies_guest_address(texture_slot_allocate_placeholder());
        }
        route->field_180 = 10;
        route->field_16E = 1;
        route->field_15C = 0.0f;
        route->field_070 = 0;
        random = route->field_050;
        route->field_058 = random;
        route->field_054 = random;
    } else {
        field_object_select_model(route, route->field_206 % 3 + 9);
        object_textures_register(route);
        route->field_15C = -0.2f;
        route->field_070 =
            (s32)(((f32)game_rand() * 3.0517578e-5f) * 8192.0f);
        if (0x8000 < route->field_04C) {
            route->field_070 = -route->field_070;
        }
    }

    route->field_16E = 5;
    route->field_180 = 30;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CD56C: task of a fragment thrown off a lobbed projectile --- */

/*
 * lobbed_fragment_task: task of a fragment thrown off a lobbed projectile.
 *
 * Game: moves under gravity for its life while fading and shrinking, animating its texture when it
 *   has one.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_fragment_task(Fn800CD56CTask *task) {
    Fn800CD56CState *state = task->state_08;
    Fn800CD56CRoute *route = task->route_24;

    if ((state->flags_18 & 0x40) != 0) {
        task->status_19 = 0xFF;
    }

    switch (task->status_19) {
    case 0:
    case 0xFE:
        lobbed_fragment_setup(route);
        task->status_19 = 1;
        break;
    case 1:
        if (route->field_1B0 != 0) {
            route_update_simple_draw_and_animate(route);
            ((Fn800CD56CAnimation *)skies_host_address(route->field_1B0))->frame++;
            if (((Fn800CD56CAnimation *)skies_host_address(route->field_1B0))->frame >=
                ((Fn800CD56CResource *)((void *)skies_host_address(route->field_1AC)))->frame_count_18) {
                ((Fn800CD56CAnimation *)skies_host_address(route->field_1B0))->frame = 0;
            }
        } else {
            route_object_draw_plain_wrapped(route);
        }

        if (route->field_180 > 0) {
            route->position_038[0] += route->field_05C;
            route->position_038[1] += route->field_060;
            route->position_038[2] += route->field_064;
            route->field_060 += route->field_15C;
            route->field_01C +=
                (-1.0f - route->field_01C) /
                (f32)route->field_180;
            route->field_050 += route->field_11C;
            route->field_054 += route->field_120;
            route->field_058 += route->field_124;
            route->field_04C += route->field_070;
            route->field_180--;
        } else {
            task->status_19 = 3;
        }
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CD72C: task of an animated sprite riding a lobbed projectile --- */

/*
 * lobbed_projectile_flame_task: task of an animated sprite riding a lobbed projectile.
 *
 * Game: takes model 4 to 6 with an animated texture started at a random frame and copies the
 *   projectile's pose every frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_flame_task(Fn800CD72CTask *task) {
    Fn800CD72CState *state;
    Fn800CD72CRoute *route;
    Fn800CD72CSource *source;

    state = *(Fn800CD72CState **)((u8 *)task + 0x08);
    route = task->route_24;
    if ((state->flags_18 & 0x40) == 0) {
        source = state->source_24;
        if (source->field_184 != 0) {
            task->state_19 = 0xFF;
        }
    } else {
        source = 0;
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, route->mode_202 + 4);
        if (object_textures_register(route) != 0) {
            s16 point[2];

            point[1] = 0x20;
            point[0] = 0x20;
            route->field_1AC = skies_guest_address(texture_slot_acquire(uv_manager, ((void *)skies_host_address(route->field_E4)),
                                           ((void *)skies_host_address(route->field_100)),
                                           ((void *)skies_host_address(route->field_100)), point));
            route->field_1B0 = skies_guest_address(texture_slot_allocate_placeholder());

            if (route->field_1AC != 0 && route->field_1B0 != 0) {
                ((Fn800CD56CAnimation *)((void *)skies_host_address(route->field_1B0)))->frame =
                    (s16)(((float)game_rand() * 3.0517578e-5f) *
                          (float)(((Fn800CD56CResource *)((void *)skies_host_address(route->field_1AC)))
                                      ->frame_count_18 - 1));
            }
        }
        route->field_16E = 0;
        task->state_19 = 1;
        break;

    case 1:
        route->position_038[0] = source->position_038[0];
        route->position_038[1] = source->position_038[1];
        route->position_038[2] = source->position_038[2];
        route->field_044 = source->field_044;
        route->field_048 = source->field_048;
        route->field_04C = source->field_04C;
        route_update_simple_draw_and_animate(route);

        if (route->field_1AC != 0 && route->field_1B0 != 0) {
            ((Fn800CD56CAnimation *)((void *)skies_host_address(route->field_1B0)))->frame++;
            if (((Fn800CD56CAnimation *)((void *)skies_host_address(route->field_1B0)))->frame >=
                ((Fn800CD56CResource *)((void *)skies_host_address(route->field_1AC)))->frame_count_18) {
                ((Fn800CD56CAnimation *)((void *)skies_host_address(route->field_1B0)))->frame = 0;
            }
        }
        break;

    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CD924: task of the scrolling trail model on a lobbed projectile --- */

/*
 * lobbed_projectile_trail_task: task of the scrolling trail model on a lobbed projectile.
 *
 * Game: takes model 7, copies the projectile's pose and scrolls its texture every frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_trail_task(Fn800CD924Object *object) {
    Fn800CD924State *state = object->state_08;
    Fn800CD924Route *route = object->route_24;
    Fn800CD924Route *source;

    if ((state->flags_18 & 0x40) == 0) {
        source = state->route_24;
        if (source->field_184 != 0) {
            object->status_19 = 0xFF;
        }
    } else {
        source = 0;
        object->status_19 = 0xFF;
    }

    switch (object->status_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, 7);
        object_textures_register(route);
        route->field_16E = 0;
        texcoord_clear_tree_flags(((void *)skies_host_address(route->field_E4)));
        object->status_19 = 1;
        break;
    case 1:
        route->field_38 = source->field_38;
        route->field_3C = source->field_3C;
        route->field_40 = source->field_40;
        route->field_44 = source->field_44;
        route->field_48 = source->field_48;
        route_object_draw_plain_wrapped(route);
        texcoord_translate_tree(((void *)skies_host_address(route->field_E4)), 0, -8, 1);
        break;
    default:
        route_task_release_models(object);
        break;
    }
}

/* --- 0x800CDA38: task of a projectile lobbed to a target --- */

/*
 * lobbed_projectile_task: task of a projectile lobbed to a target.
 *
 * Game: works out a ballistic arc to the target in its parameters, spawns its trail and three
 *   flames, flies turning along its velocity and every other frame throws off one to three
 *   fragments; on reaching the target height spawns three bursts with a sound and waits for them.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_task(Fn800CDA38Task *task)
{
    s32 i;
    Fn800CDA38Route *route;
    Fn800CDA38Route *source;
    Fn800CDA38Task *child;
    Fn800CDA38Spec *spec;
    s32 saved;
    f32 scale;

    route = task->route_24;
    if ((task->state_08->flags_18 & 0x40) == 0) {
        source = task->state_08->route_24;
    } else {
        source = 0;
        task->status_19 = 0xFF;
    }

    switch (task->status_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, 3);
        object_textures_register(route);
        spec = ((Fn800CDA38Spec *)skies_host_address(((Fn800CDA38Resource *)skies_host_address(route->resource_1C8))->spec_10));
        route->target_x_104 = 0.01f * (f32)spec->x_30;
        route->target_y_108 = 0.01f * (f32)spec->y_34;
        route->target_z_10C = 0.01f * (f32)spec->z_38;
        scale = 0.01f * (f32)spec->speed_2C;
        route->step_y_060 = math_signed_sqrt(0.4f * scale);
        scale = 10.0f * route->step_y_060;
        route->step_x_05C = (route->target_x_104 - route->x_038) / scale;
        route->step_z_064 = (route->target_z_10C - route->z_040) / scale;
        route->gravity_15C = -0.2f;
        route->field_16E = 0;
        route_task_spawn_with_object(task, lobbed_projectile_trail_task, route->id_178, ((Fn800CDA38Resource *)skies_host_address(route->resource_1C8)));
        for (i = 0; i < 3; i++) {
            child = route_task_spawn_with_object(task, lobbed_projectile_flame_task, route->id_178, ((Fn800CDA38Resource *)skies_host_address(route->resource_1C8)));
            if (child != 0 && child->route_24 != 0) {
                child->route_24->index_202 = i;
            }
        }
        task->status_19 = 1;
        route->ier_180 = 2;
        break;
    case 1:
        if (source->done_184 == 0) {
            saved = route->rotation_044[2];
            angle_pitch_and_yaw_of_vector(route->rotation_044, &route->step_x_05C);
            route->rotation_044[2] = saved + 0x1000;
            route_object_draw_plain_wrapped(route);
            if (route->y_03C < route->target_y_108) {
                task->status_19 = 2;
                for (i = 0; i < 3; i++) {
                    child = route_task_spawn_with_object(task, lobbed_burst_part_task, route->id_178, ((Fn800CDA38Resource *)skies_host_address(route->resource_1C8)));
                    if (child != 0 && child->route_24 != 0) {
                        child->route_24->x_038 = route->x_038;
                        child->route_24->y_03C = route->y_03C;
                        child->route_24->z_040 = route->z_040;
                        child->route_24->index_200 = i;
                        route->count_1FC++;
                        if (i == 0) {
                            bound_sfx_start(1, 5, 8, 0, child, 0.0f, 0.0f, 0.0f, 500.0f);
                        }
                    }
                }
            } else {
                route->ier_180--;
                if (route->ier_180 == 0) {
                    i = (s32)(lbl_803492F0 * (3.0517578e-5f * (f32)game_rand()));
                    i++;
                    do {
                        child = route_task_spawn_with_object(task, lobbed_fragment_task, route->id_178, ((Fn800CDA38Resource *)skies_host_address(route->resource_1C8)));
                        if (child != 0 && child->route_24 != 0) {
                            child->route_24->phase_206 = route->phase_206;
                            child->route_24->seed_20C = (s32)(65536.0f * (3.0517578e-5f * (f32)game_rand()));
                            child->route_24->x_038 = route->x_038;
                            child->route_24->y_03C = route->y_03C;
                            child->route_24->z_040 = route->z_040;
                            child->route_24->dest_x_0CC = route->step_x_05C;
                            child->route_24->dest_y_0D0 = route->step_y_060;
                            child->route_24->dest_z_0D4 = route->step_z_064;
                            route->phase_206 = (route->phase_206 + 1) % 3;
                        }
                    } while (--i > 0);
                    route->ier_180 = 2;
                }
            }
        } else {
            task->status_19 = 4;
        }
        route->x_038 += route->step_x_05C;
        route->y_03C += route->step_y_060;
        route->z_040 += route->step_z_064;
        route->step_y_060 += route->gravity_15C;
        break;
    case 2:
        if (route->field_204 <= 0 && route->count_1FC <= 0) {
            task->status_19 = 4;
            route->done_184 = 1;
        }
        break;
    default:
        if (source != 0) {
            source->field_1FE--;
        }
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CDEF4: task of one part of a launch or landing burst --- */

/*
 * lobbed_burst_part_task: task of one part of a launch or landing burst.
 *
 * Game: plays model and motion 0 to 2 once at the given place and tells its parent when done.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_burst_part_task(Fn800CDEF4Task *task) {
    Fn800CDEF4State *state = *(Fn800CDEF4State **)((u8 *)task + 0x08);
    Fn800CDEF4Route *route = task->route_24;
    Fn800CDEF4Route *source;

    if ((state->flags_18 & 0x40) == 0) {
        source = state->route_24;
    } else {
        source = 0;
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        {
            s32 index = route->field_200 % 3;
            field_object_select_model(route, index);
            route->field_E8 = actor_record_motion_entry(route, index);
            route->field_EC = actor_record_motion_entry(route, index + 3);
            route->field_190 =
                0.01f * (f32)((Fn800CDEF4Record *)skies_host_address(((Fn800CDEF4Controller *)skies_host_address(route->controller_1C8))->record_10))->field_24;
            object_textures_register(route);
            task->state_19 = 1;
        }
        break;
    case 1:
        if (source->field_184 == 0) {
            route_object_draw_with_textures(route);
            if (route->field_198 != 0) {
                task->state_19 = 3;
            }
        } else {
            task->state_19 = 3;
        }
        break;
    default:
        if (source != 0) {
            source->field_1FC--;
        }
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CE064: task of an object that lobs projectiles --- */

/*
 * lobber_task: task of an object that lobs projectiles.
 *
 * Game: on a timer from its parameters, while shown and when the last shot has finished, spawns
 *   three burst parts with a sound and one lobbed projectile.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobber_task(RouteTask *task) {
    RouteObject *route = task->route_24;
    u8 state = task->state_19;

    switch (state) {
    case 0:
    case 0xFE:
        {
            s32 ready = 0;
            RouteController *controller = ((RouteController *)skies_host_address(route->controller_1C8));

            if (controller != 0 && ((RouteControllerRecord *)skies_host_address(controller->record_10))->ready_00 >= 0x0E &&
                ((RouteControllerRecord *)skies_host_address(controller->record_14))->ready_00 >= 0x0C &&
                ((RouteControllerRecord *)skies_host_address(controller->record_1C))->ready_00 >= 6) {
                ready = 1;
            }
            task->state_19 = ready == 0 ? 3 : 1;
        }
        break;
    case 1:
        route->timer_180 = ((RouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_28;
        task->state_19 = 2;
        /* fall through */
    case 2:
        if (fade_layer_object_shown(route) != 0) {
            s32 value = route->timer_180;

            if (value > 0) {
                value--;
            }
            route->timer_180 = value;
            if (value <= 0) {
                if (route->pending_1FC == 0 && route->pending_1FE == 0 &&
                    route->pending_206 == 0) {
                    s32 i;

                    task->state_19 = 1;
                    for (i = 0; i < 3; i++) {
                        RouteTask *child = route_task_spawn_with_object(
                            task, (void *)lobbed_burst_part_task, route->selector_178,
                            (void *)((RouteController *)skies_host_address(route->controller_1C8)));

                        if (child != 0 && child->route_24 != 0) {
                            child->route_24->position_x = route->position_x;
                            child->route_24->position_y = route->position_y;
                            child->route_24->position_z = route->position_z;
                            child->route_24->child_index_200 = (s16)i;
                            route->pending_1FC++;
                            if (i == 0) {
                                bound_sfx_start(1, 5, 7, 0, child, 0.0f,
                                            0.0f, 0.0f, 500.0f);
                            }
                        }
                    }

                    {
                        RouteTask *child = route_task_spawn_with_object(
                            task, (void *)lobbed_projectile_task, route->selector_178,
                            (void *)((RouteController *)skies_host_address(route->controller_1C8)));
                        if (child != 0 && child->route_24 != 0) {
                            route->pending_1FE++;
                        }
                    }
                } else {
                    route->timer_180 = 1;
                }
            }
        }
        break;
    case 4:
    case 0xFF:
        route_task_release(task);
        break;
    default:
        break;
    }
}
