/*
 * record_queries: small queries of an actor's record: its rotation, its motion list, which side of a line a point is on..
 */

#include "guest.h"

typedef float f32;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;

typedef struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
} Vec3f;

typedef struct Fn801C5AB4Vector {
    s32 x;
    s32 y;
    s32 z;
} Fn801C5AB4Vector;

typedef struct RouteObject801C5B98 {
    char pad_000[0x19C];
    int field_19C;
} RouteObject801C5B98;

typedef struct Fn801C5BD4State {
    char pad_0[0x198];
    int field_198;
    int field_19c;
    char pad_1a0[4];
    f32 field_1a4;
} Fn801C5BD4State;

typedef struct Fn801C5C80Controller {
    char pad_00[0x10];
    unsigned int table /* guest address: s32 * */;
} Fn801C5C80Controller;

typedef struct Fn801C5C80Route {
    char pad_00[0x1c8];
    unsigned int controller /* guest address: Fn801C5C80Controller * */;
} Fn801C5C80Route;

typedef struct Fn801C5DECU32Vector {
    u32 x;
    u32 y;
    u32 z;
} Fn801C5DECU32Vector;

typedef struct ValueAt12 {
    char pad00[0x12];
    u16 value;
} ValueAt12;

typedef struct RouteEntry {
    u32 count;
    char pad_04[0x10];
    s32 mode;
} RouteEntry;

typedef struct RouteController {
    char pad_00[0x10];
    unsigned int entry_10 /* guest address: RouteEntry * */;
} RouteController;

typedef struct RouteObject {
    char pad_00[0x1C8];
    unsigned int controller_1C8 /* guest address: RouteController * */;
} RouteObject;

typedef struct CountRecord {
    u32 count;
} CountRecord;

typedef struct RouteController_801C5F40 {
    char pad_00[0x1C];
    unsigned int record_1C /* guest address: CountRecord * */;
} RouteController_801C5F40;

typedef struct ActiveRecord {
    u32 pad_00;
    u32 active;
} ActiveRecord;

typedef struct RouteController_801C5FC0 {
    char pad_00[0x20];
    unsigned int record_20 /* guest address: ActiveRecord * */;
} RouteController_801C5FC0;

typedef struct RouteObject_801C5FFC {
    char pad_00[0x100];
    unsigned int record_100 /* guest address: ActiveRecord * */;
} RouteObject_801C5FFC;

typedef struct RouteController_801C602C {
    char pad_00[0x10];
    unsigned int record_10 /* guest address: CountRecord * */;
} RouteController_801C602C;

typedef struct RouteController_801C60A4 RouteController_801C60A4;

extern s16 lbl_80347548;
extern f32 lbl_8034BBE0;
extern f32 lbl_8034BBF8;

extern void scene_light_direction_angles(Vec3f *arg0, Vec3f *arg1);
extern void route_object_draw_blended(RouteObject801C5B98 *route);
extern void route_object_draw_with_textures(RouteObject801C5B98 *route);
extern void collision_list_update_world(void *publisher);
extern void render_matrix_transform_point(void *arg0, Vec3f *arg1, Vec3f *arg2);
extern f32 vector_dot_product(Vec3f *arg0, Vec3f *arg1);
extern void render_matrix_rotate_zyx(void *arg0, u32 arg1, u32 arg2, u32 arg3);
extern f32 vector_length(Vec3f *arg0);
extern void render_matrix_set_identity(void *arg0);

s32 point_is_behind_direction_xz(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2);
s32 points_within_xz_distance(Vec3f *arg0, Vec3f *arg1, f32 arg2);
void record_rotation_between_points(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2);
void record_rotate_point_by_angles(Vec3f *arg0, Vec3f *arg1, u32 arg2, u32 arg3, u32 arg4);
f32 points_distance_xz(const Vec3f *left, const Vec3f *right);
f32 points_distance(const Vec3f *left, const Vec3f *right);
void matrix_transform_point_checked(void *object, const Vec3f *value, void *context);
void actor_record_rotation_angles(void *object, Fn801C5AB4Vector *output);
void actor_record_position(void *object, Vec3f *output);
void route_object_draw_by_state(RouteObject801C5B98 *route);
void route_object_clear_draw_state(Fn801C5BD4State *state);
void actor_record_motion_restart(char *route, u32 index);
f32 route_table_value_fraction(Fn801C5C80Route *route, u32 index);
f32 route_table_value_fraction_twin(Fn801C5C80Route *route, u32 index);
u32 actor_record_motion_entry(void *route, u32 index);
void actor_publish_collision_transform(void *route);
int collision_callback_id_is_one(void *unused, ValueAt12 *item);
s32 route_entry_condition_mode(RouteObject *route);
s32 controller_table_has_index(RouteObject *route, u32 value);
s32 controller_table_nonempty(RouteObject *route);
s32 route_controller_record20_active(RouteObject *route);
s32 route_record100_active(RouteObject_801C5FFC *route);
s32 route_parameter_count_above(RouteObject *route, u32 threshold);
s32 route_parameter_count_at_least(RouteObject *route, u32 threshold);
s32 route_has_controller(RouteObject *route);
f32 fade_value_add_clamped(f32 value, f32 delta);

/* --- 0x801C5758: whether a point lies behind a direction, seen from above --- */

/*
 * Returns 0 when the XZ dot product of (arg1 - arg0) with arg2 is positive,
 * otherwise 1 (also 1 for any null pointer).
 */
/*
 * point_is_behind_direction_xz: whether a point lies behind a direction, seen from above.
 *
 * Game: 0 when (to - from) has a positive dot product with the direction in the horizontal plane,
 *   else 1; 1 for a missing pointer.
 * In: from, to, direction.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 point_is_behind_direction_xz(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2) {
    s32 result;
    Vec3f delta_xz;
    Vec3f arg2_xz;

    result = 1;
    if (arg2 != 0 && arg0 != 0 && arg1 != 0) {
        delta_xz.x = arg1->x - arg0->x;
        delta_xz.y = lbl_8034BBE0;
        delta_xz.z = arg1->z - arg0->z;
        arg2_xz.x = arg2->x;
        arg2_xz.y = lbl_8034BBE0;
        arg2_xz.z = arg2->z;

        if (vector_dot_product(&delta_xz, &arg2_xz) > lbl_8034BBE0) {
            result = 0;
        }
    }

    return result;
}

/* --- 0x801C57F4: returns 1 when the XZ distance between arg0 and arg1 is <= arg2 (also 1 for a null pointer) --- */

/*
 * Returns 1 when the XZ distance between arg0 and arg1 is <= arg2 (also 1
 * for a null pointer). The inner block is the inlined points_distance_xz.
 */
s32 points_within_xz_distance(Vec3f *arg0, Vec3f *arg1, f32 arg2) {
    s32 result;
    f32 distance;
    Vec3f delta_xz;

    result = 1;
    if (arg0 != 0 && arg1 != 0) {
        distance = lbl_8034BBE0;
        if (arg0 != 0 && arg1 != 0) {
            delta_xz.x = arg0->x - arg1->x;
            delta_xz.y = distance;
            delta_xz.z = arg0->z - arg1->z;
            distance = vector_length(&delta_xz);
        }

        result = distance <= arg2;
    }

    return result;
}

/* --- 0x801C588C: converts the 3-D direction from arg0 to arg1 into rotation words in arg2 (scene_light_direction_angles) --- */

/*
 * Converts the 3-D direction from arg0 to arg1 into rotation words in arg2
 * (scene_light_direction_angles). No-op if any pointer is null.
 */
void record_rotation_between_points(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2) {
    Vec3f delta;

    if (arg0 != 0 && arg1 != 0 && arg2 != 0) {
        delta.x = arg1->x - arg0->x;
        delta.y = arg1->y - arg0->y;
        delta.z = arg1->z - arg0->z;
        scene_light_direction_angles(&delta, arg2);
    }
}

/* --- 0x801C58FC: rotate a point by three angle words --- */

/*
 * record_rotate_point_by_angles: rotate a point by three angle words.
 *
 * Game: builds a rotation matrix from the three angle words (render_matrix_rotate_zyx) and writes
 *   the rotated copy of the input to the output. The route actor moves use it to turn a fixed
 *   offset by an actor's angles.
 * In: the input point, the output point, the three angles.
 * Out: none.
 * Side effects: writes the output; nothing when either pointer is null.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void record_rotate_point_by_angles(Vec3f *arg0, Vec3f *arg1, u32 arg2, u32 arg3, u32 arg4) {
    u8 matrix[0x3C];
    Vec3f input;

    if (arg0 != 0 && arg1 != 0) {
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, arg2, arg3, arg4);

        if (matrix != 0 && arg0 != 0 && arg1 != 0) {
            input.x = arg0->x;
            input.y = arg0->y;
            input.z = arg0->z;
            render_matrix_transform_point(matrix, &input, arg1);
        }
    }
}

/* --- 0x801C599C: horizontal distance between two points --- */

/*
 * points_distance_xz: horizontal distance between two points.
 *
 * Game: 0 when either is missing.
 * In: two points.
 * Out: the distance.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 points_distance_xz(const Vec3f *left,
                const Vec3f *right) {
    f32 result = lbl_8034BBE0;

    if (left != 0 && right != 0) {
        Vec3f difference;

        difference.x = left->x - right->x;
        difference.y = result;
        difference.z = left->z - right->z;
        result = vector_length(&difference);
    }

    return result;
}

/* --- 0x801C59F8: distance between two points --- */

/*
 * points_distance: distance between two points.
 *
 * Game: 0 when either is missing.
 * In: two points.
 * Out: the distance.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 points_distance(const Vec3f *left,
                const Vec3f *right) {
    f32 result = lbl_8034BBE0;

    if (left != 0 && right != 0) {
        Vec3f difference;

        difference.x = left->x - right->x;
        difference.y = left->y - right->y;
        difference.z = left->z - right->z;
        result = vector_length(&difference);
    }

    return result;
}

/* --- 0x801C5A60: transform a point by a matrix, null-safe --- */

/*
 * matrix_transform_point_checked: transform a point by a matrix, null-safe.
 *
 * Game: copies the point and transforms the copy when all three pointers are present.
 * In: matrix, point, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void matrix_transform_point_checked(void *object, const Vec3f *value, void *context) {
    Vec3f copy;

    if (object != 0 && value != 0 && context != 0) {
        copy.x = value->x;
        copy.y = value->y;
        copy.z = value->z;
        render_matrix_transform_point(object, &copy, context);
    }
}

/* --- 0x801C5AB4: read an actor's record rotation as angles --- */

#define INNER(object) HOST(*(GuestPtr *)((char *)(object) + 0x1C8))

#define INNER_COMPONENT(object, offset) \
    (*(f32 *)((char *)INNER(object) + (offset)))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * field record keep their retail layout (decision 0009, model_data.h), so the record
 * slot (+0x1C8) is a guest address read with HOST();
 * the decomp read 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009.
 *
 * Writes the record's +0x50..+0x58 floats, scaled by lbl_8034BBE4, as three s32
 * angles; nothing without an actor, record or output.
 */

void actor_record_rotation_angles(void *object, Fn801C5AB4Vector *output) {
    s32 valid = object != 0 && INNER(object) != 0;

    if (!valid) {
        return;
    }
    if (output == 0) {
        return;
    }

    output->x = (s32)(182.04445f * INNER_COMPONENT(object, 0x50));
    output->y = (s32)(182.04445f * INNER_COMPONENT(object, 0x54));
    output->z = (s32)(182.04445f * INNER_COMPONENT(object, 0x58));
}

/* --- 0x801C5B44: read an actor's record position --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * field record keep their retail layout (decision 0009, model_data.h), so the record
 * slot (+0x1C8) is a guest address read with HOST();
 * the decomp read 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009.
 *
 * Copies the record's +0x44..+0x4C floats; nothing without an actor, record or
 * output.
 */

void actor_record_position(void *object, Vec3f *output) {
    s32 valid = object != 0 && INNER(object) != 0;

    if (!valid) {
        return;
    }
    if (output == 0) {
        return;
    }

    output->x = *(f32 *)((char *)INNER(object) + 0x44);
    output->y = *(f32 *)((char *)INNER(object) + 0x48);
    output->z = *(f32 *)((char *)INNER(object) + 0x4C);
}

/* --- 0x801C5B98: draw a route object by its draw state --- */

/*
 * route_object_draw_by_state: draw a route object by its draw state.
 *
 * Game: with word +0x19C set draws with textures, otherwise blended.
 * In: the object, or 0.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_draw_by_state(RouteObject801C5B98 *route) {
    if (route != 0) {
        if (route->field_19C != 0) {
            route_object_draw_with_textures(route);
        } else {
            route_object_draw_blended(route);
        }
    }
}

/* --- 0x801C5BD4: clear a route object's draw state --- */

/*
 * Clears a route object's +0x1A4 float and +0x198/+0x19C words (+0x19C
 * selects the route_object_draw_by_state handler). No-op for null.
 */
/*
 * route_object_clear_draw_state: clear a route object's draw state.
 *
 * Game: zeroes the float +0x1A4 and the words +0x198 and +0x19C.
 * In: the object, or 0.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_clear_draw_state(Fn801C5BD4State *state) {
    if (state == 0) {
        return;
    }

    state->field_1a4 = lbl_8034BBE0;
    state->field_198 = 0;
    state->field_19c = 0;
}

/* --- 0x801C5BF4: restart an actor's motion with an entry of its record's motion list --- */

#define CONTROLLER(route) HOST(*(GuestPtr *)((char *)(route) + 0x1C8))

#define VALUE_TABLE(controller) \
    ((u32 *)HOST(*(GuestPtr *)((char *)(controller) + 0x1C)))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its field record
 * keep their retail layout (decision 0009, model_data.h), so the record slot (+0x1C8)
 * and the record's +0x1C chunk list are guest addresses read with HOST(); the decomp
 * read 8 bytes at each. The list's entries are the chunks' guest addresses, which go
 * to the actor's motion word (+0xE8) as they are.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009.
 *
 * Saves the frame (+0x18C to +0x1A0) and motion (+0xE8 to +0xF0), resets the frame,
 * blend and two counters, and selects entry `index` of the count-prefixed list, or 0
 * when it is out of range.
 */

static inline u32 LookupValue(void *route, u32 index) {
    void *controller;
    u32 result;
    s32 valid;
    u32 *table;

    result = 0;
    valid = 0;
    if (route != 0) {
        controller = CONTROLLER(route);

        if (controller != 0) {
            table = VALUE_TABLE(controller);

            /* table[0] is the entry count; values start at table[1]. */
            if (table != 0 && table[0] != 0 && table[0] > index) {
                valid = 1;
            }
        }
    }

    if (valid != 0) {
        controller = CONTROLLER(route);
        table = VALUE_TABLE(controller);
        result = table[index + 1];
    }

    return result;
}

/*
 * Resets a route's motion state (previous values saved to +0x1A0 and +0xF0)
 * and selects +0xE8 from the controller's +0x1C count-prefixed table, or 0
 * when the index is out of range.
 */
void actor_record_motion_restart(char *route, u32 index) {
    if (route == 0) {
        return;
    }

    *(f32 *)(route + 0x1A0) = *(f32 *)(route + 0x18C);
    *(f32 *)(route + 0x18C) = lbl_8034BBE0;
    *(f32 *)(route + 0x1A4) = lbl_8034BBE0;
    *(u32 *)(route + 0x198) = 0;
    *(u32 *)(route + 0x19C) = 0;
    *(u32 *)(route + 0xF0) = *(u32 *)(route + 0xE8);
    *(u32 *)(route + 0xE8) = LookupValue(route, index);
}

/* --- 0x801C5C80: a route table value as a fraction --- */

/*
 * route_table_value_fraction: a route table value as a fraction.
 *
 * Game: reads the signed entry at the index of the controller's table and divides it by
 *   lbl_8034BBE8; 0 when the table or the entry is missing.
 * In: the object, index.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 route_table_value_fraction(Fn801C5C80Route *route, u32 index) {
    f32 result;
    Fn801C5C80Controller *controller;
    s32 *table;
    s32 valid;

    result = lbl_8034BBE0;
    valid = 0;
    if (route != 0) {
        controller = ((Fn801C5C80Controller *)skies_host_address(route->controller));
        if (controller != 0) {
            table = ((s32 *)skies_host_address(controller->table));
            if (table != 0 && (u32)table[0] > index) {
                valid = 1;
            }
        }
    }

    if (valid != 0) {
        controller = ((Fn801C5C80Controller *)skies_host_address(route->controller));
        table = ((s32 *)skies_host_address(controller->table));
        result = (f32)table[index + 1] / 100.0f;
    }

    return result;
}

/* --- 0x801C5D04: a route table value as a fraction (twin) --- */

/*
 * route_table_value_fraction_twin: a route table value as a fraction (twin).
 *
 * Game: the same code as route_table_value_fraction.
 * In: the object, index.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 route_table_value_fraction_twin(Fn801C5C80Route *route, u32 index) {
    f32 result;
    Fn801C5C80Controller *controller;
    s32 *table;
    s32 valid;

    result = lbl_8034BBE0;
    valid = 0;
    if (route != 0) {
        controller = ((Fn801C5C80Controller *)skies_host_address(route->controller));
        if (controller != 0) {
            table = ((s32 *)skies_host_address(controller->table));
            if (table != 0 && (u32)table[0] > index) {
                valid = 1;
            }
        }
    }

    if (valid != 0) {
        controller = ((Fn801C5C80Controller *)skies_host_address(route->controller));
        table = ((s32 *)skies_host_address(controller->table));
        result = (f32)table[index + 1] / 100.0f;
    }

    return result;
}

/* --- 0x801C5D88: look up an entry of an actor's record motion list --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * field record keep their retail layout (decision 0009, model_data.h), so the record
 * slot (+0x1C8) and the record's +0x1C chunk list are guest addresses read with HOST();
 * the decomp read 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009.
 *
 * Returns entry `index` of the record's count-prefixed +0x1C list, or 0 when it is
 * out of range.
 */

u32 actor_record_motion_entry(void *route, u32 index) {
    void *controller;
    s32 valid;
    u32 result;
    u32 *table;

    result = 0;
    valid = 0;
    if (route != 0) {
        controller = CONTROLLER(route);

        if (controller != 0) {
            table = VALUE_TABLE(controller);

            if (table != 0 && table[0] != 0 && table[0] > index) {
                valid = 1;
            }
        }
    }

    if (valid != 0) {
        controller = CONTROLLER(route);
        table = VALUE_TABLE(controller);
        result = table[index + 1];
    }

    return result;
}

/* --- 0x801C5DEC: publish an actor's transform to its collision volume list --- */

#define PUBLISHER(route) HOST(*(GuestPtr *)((char *)(route) + 0x1BC))

#define ROUTE_F32_VECTOR(route) \
    ((Vec3f *)((char *)(route) + 0x38))

#define ROUTE_U32_VECTOR(route) \
    ((Fn801C5DECU32Vector *)((char *)(route) + 0x44))

#define PUBLISHED_F32_VECTOR(route) \
    ((Vec3f *)HOST(*(GuestPtr *)((char *)PUBLISHER(route) + 0x18)))

#define PUBLISHED_U32_VECTOR(route) \
    ((Fn801C5DECU32Vector *)HOST(*(GuestPtr *)((char *)PUBLISHER(route) + 0x20)))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout,
 * so its volume list slot (+0x1BC) holds a guest address (guest.h), read through
 * HOST(); the list (collision_list_from_tree) keeps its retail layout too (collision_list_update_world,
 * collision_list_new_box), so its position and rotation words (+0x18, +0x20) are guest
 * addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Unless the actor or its list is null, copies the actor's position (+0x38..+0x40)
 * to the list's position vector and its rotation words (+0x44..+0x4C) to the list's
 * rotation vector, then applies the list's transform (collision_list_update_world).
 */

void actor_publish_collision_transform(void *route) {
    if (route != 0 && PUBLISHER(route) != 0) {
        PUBLISHED_F32_VECTOR(route)->x = ROUTE_F32_VECTOR(route)->x;
        PUBLISHED_F32_VECTOR(route)->y = ROUTE_F32_VECTOR(route)->y;
        PUBLISHED_F32_VECTOR(route)->z = ROUTE_F32_VECTOR(route)->z;
        PUBLISHED_U32_VECTOR(route)->x = ROUTE_U32_VECTOR(route)->x;
        PUBLISHED_U32_VECTOR(route)->y = ROUTE_U32_VECTOR(route)->y;
        PUBLISHED_U32_VECTOR(route)->z = ROUTE_U32_VECTOR(route)->z;
        collision_list_update_world(PUBLISHER(route));
    }
}

/* --- 0x801C5E80: collision callback: the other list's id is 1 --- */

/*
 * Returns whether the u16 at +0x12 of the item equals 1; the first argument
 * is ignored (callback signature).
 */
/*
 * collision_callback_id_is_one: collision callback: the other list's id is 1.
 *
 * Game: answers whether the halfword +0x12 of the second argument is 1; the route gate installs
 *   it.
 * In: unused, the other list.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int collision_callback_id_is_one(void *unused, ValueAt12 *item) {
    (void)unused;
    return item->value == 1;
}

/* --- 0x801C5E94: evaluates a route entry's condition mode (table word +0x14, requires a count of at least 8) --- */

/*
 * Evaluates a route entry's condition mode (table word +0x14, requires a
 * count of at least 8): 0 and unknown modes pass, 1 requires lbl_80347548 == 1,
 * 2 requires lbl_80347548 == 0.
 */
s32 route_entry_condition_mode(RouteObject *route) {
    s32 valid;
    s32 result;
    RouteController *controller;
    RouteEntry *entry;

    result = 0;
    valid = 0;
    if (route != 0) {
        controller = ((RouteController *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            entry = ((RouteEntry *)skies_host_address(controller->entry_10));
            if (entry != 0 && entry->count >= 8) {
                valid = 1;
            }
        }
    }

    if (valid != 0) {
        entry = ((RouteEntry *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->entry_10));
        switch (entry->mode) {
            case 0:
                result = 1;
                break;
            case 1:
                if (lbl_80347548 == 1) {
                    result = 1;
                }
                break;
            case 2:
                if (lbl_80347548 == 0) {
                    result = 1;
                }
                break;
            default:
                result = 1;
                break;
        }
    }

    return result;
}

/* --- 0x801C5F40: returns 1 when `value` indexes the controller's +0x1C table (count nonzero and greater than value) --- */

/*
 * Returns 1 when `value` indexes the controller's +0x1C table (count nonzero
 * and greater than value).
 */
s32 controller_table_has_index(RouteObject *route, u32 value) {
    s32 result;
    RouteController_801C5F40 *controller;
    CountRecord *record;
    u32 count;

    result = 0;
    if (route != 0) {
        controller = ((RouteController_801C5F40 *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            record = ((CountRecord *)skies_host_address(controller->record_1C));
            if (record != 0) {
                count = record->count;
                if (count != 0 && count > value) {
                    result = 1;
                }
            }
        }
    }

    return result;
}

/* --- 0x801C5F84: returns 1 when the controller's +0x1C table exists and is non-empty --- */

/* Returns 1 when the controller's +0x1C table exists and is non-empty. */
s32 controller_table_nonempty(RouteObject *route) {
    s32 result;
    RouteController_801C5F40 *controller;
    CountRecord *record;

    result = 0;
    if (route != 0) {
        controller = ((RouteController_801C5F40 *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            record = ((CountRecord *)skies_host_address(controller->record_1C));
            if (record != 0) {
                if (record->count != 0) {
                    result = 1;
                }
            }
        }
    }

    return result;
}

/* --- 0x801C5FC0: whether the controller's +0x20 record is active --- */

/*
 * Returns 1 when the controller's +0x20 record exists and its word +0x04 is
 * nonzero.
 */
/*
 * route_controller_record20_active: whether the controller's +0x20 record is active.
 *
 * Game: 1 when the object's controller (+0x1C8) has a record at +0x20 whose word +4 is nonzero.
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_controller_record20_active(RouteObject *route) {
    s32 result;
    RouteController_801C5FC0 *controller;
    ActiveRecord *record;

    result = 0;
    if (route != 0) {
        controller = ((RouteController_801C5FC0 *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            record = ((ActiveRecord *)skies_host_address(controller->record_20));
            if (record != 0) {
                if (record->active != 0) {
                    result = 1;
                }
            }
        }
    }

    return result;
}

/* --- 0x801C5FFC: whether the object's +0x100 record is active --- */

/*
 * Returns 1 when the route's +0x100 record exists and its word +0x04 is
 * nonzero.
 */
/*
 * route_record100_active: whether the object's +0x100 record is active.
 *
 * Game: 1 when the record at +0x100 (the texture list) exists and its word +4 is nonzero.
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_record100_active(RouteObject_801C5FFC *route) {
    s32 result;
    ActiveRecord *record;

    result = 0;
    if (route != 0) {
        record = ((ActiveRecord *)skies_host_address(route->record_100));
        if (record != 0) {
            if (record->active != 0) {
                result = 1;
            }
        }
    }

    return result;
}

/* --- 0x801C602C: whether an object has more than N parameters --- */

/*
 * Returns 1 when the controller's +0x10 table count is greater than
 * `threshold` (unsigned).
 */
/*
 * route_parameter_count_above: whether an object has more than N parameters.
 *
 * Game: 1 when the count of the controller's parameter list (+0x10) is greater than N.
 * In: the object, N.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_parameter_count_above(RouteObject *route, u32 threshold) {
    s32 result;
    RouteController_801C602C *controller;
    CountRecord *record;

    result = 0;
    if (route != 0) {
        controller = ((RouteController_801C602C *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            record = ((CountRecord *)skies_host_address(controller->record_10));
            if (record != 0) {
                if (record->count > threshold) {
                    result = 1;
                }
            }
        }
    }

    return result;
}

/* --- 0x801C6068: whether an object has at least N parameters --- */

/*
 * Returns 1 when the controller's +0x10 table count is at least `threshold`
 * (unsigned).
 */
/*
 * route_parameter_count_at_least: whether an object has at least N parameters.
 *
 * Game: 1 when the count of the controller's parameter list (+0x10) is N or more.
 * In: the object, N.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_parameter_count_at_least(RouteObject *route, u32 threshold) {
    s32 result;
    RouteController_801C602C *controller;
    CountRecord *record;

    result = 0;
    if (route != 0) {
        controller = ((RouteController_801C602C *)skies_host_address(route->controller_1C8));
        if (controller != 0) {
            record = ((CountRecord *)skies_host_address(controller->record_10));
            if (record != 0) {
                if (record->count >= threshold) {
                    result = 1;
                }
            }
        }
    }

    return result;
}

/* --- 0x801C60A4: returns 1 when the route is non-null and has a controller at +0x1C8 --- */

/* Returns 1 when the route is non-null and has a controller at +0x1C8. */
s32 route_has_controller(RouteObject *route) {
    s32 result;

    result = 0;
    if (route != 0) {
        if (route->controller_1C8 != 0) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x801C60C8: add to a fade value and stop at the end --- */

/*
 * Returns value + delta, clamped to 0.0 when moving up (delta >= 0) and to
 * -1.0 when moving down (delta < 0).
 */
/*
 * fade_value_add_clamped: add to a fade value and stop at the end.
 *
 * Game: value + delta, stopped at 0 going up and at -1 going down.
 * In: value, delta.
 * Out: the new value.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 fade_value_add_clamped(f32 value, f32 delta) {
    value += delta;

    if (delta >= lbl_8034BBE0) {
        if (value > lbl_8034BBE0) {
            return lbl_8034BBE0;
        }
    }
    if (!(delta < *(f32 *)((char *)&lbl_8034BBE0))) {
        return value;
    }
    /* lbl_8034BBF8 = -1.0f; lbl_8034BBE0 = 0.0f. */
    if (value < lbl_8034BBF8) {
        return lbl_8034BBF8;
    }
    return value;
}
