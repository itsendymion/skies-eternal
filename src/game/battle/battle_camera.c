/*
 * battle_camera: the battle target camera, and stopping actors..
 */

#include "battle_object.h"
#include "battle_resource.h"
#include "guest.h"
#include "battle_camera.h"
#include "battle_stage.h"
#include "task.h"
#include "battle_globals.h"
#include "battle_data.h"
#include "battle_slot.h"
#include "pad_record.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;
typedef double f64;

typedef BattleVec3 Vec3f;

typedef struct Fn80011208State {
    s8 index_00;
    char pad_01[0xEB];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x70];
    f32 value_164;
} Fn80011208State;

typedef struct Fn80011208Middle {
    char pad_00[0x1C];
    Vec3f position_1C;
    char pad_28[0x24];
    Fn80011208State *state_4C;
} Fn80011208Middle;

typedef struct Fn80011400Object {
    char pad0[0x50];
    u32 flags50;
    char pad54[0x9C];
    u32 flagsF0;
    char padF4[0x70];
    float value164;
    char pad168[0x84];
    u32 flags1EC;
} Fn80011400Object;

typedef struct Fn80011400Child {
    char pad0[0x4C];
    Fn80011400Object *object;
} Fn80011400Child;

typedef struct Fn800114ACState {
    char pad_00[0xEC];
    u32 flags_EC;
    char pad_F0[0x4C];
    Vec3f position_13C;
    char pad_148[0x14];
    f32 radius_15C;
} Fn800114ACState;

typedef struct Fn800114ACMiddle {
    char pad_00[0x10];
    GuestPtr probe_10;          /* the registry node */
    char pad_14[0x08];
    Vec3f position_1C;
    char pad_28[0x24];
    Fn800114ACState *state_4C;
} Fn800114ACMiddle;

typedef struct Fn800114ACEntry {
    char pad_00[0x24];
    Fn800114ACMiddle *middle_24;
} Fn800114ACEntry;

typedef struct Vec3f_80011694 {
    float x;
    float y;
    float z;
} Vec3f_80011694;

typedef struct Fn80011694State {
    s8 index_00;
    char pad_01[0xEB];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x68];
    float radius_15C;
} Fn80011694State;

typedef struct Fn80011694Middle {
    char pad_00[0x4C];
    Fn80011694State *state_4C;
} Fn80011694Middle;

typedef struct { Vec3f_80011694 origin, direction; } Ray;

typedef struct { int x, y, z; } Angles;

typedef struct Fn80011984Key {
    u32 time;
    Vec3f_80011694 value;
} Fn80011984Key;

typedef struct Fn80011984Keys {
    GuestPtr keys;
    char pad_04[4];
    u32 count;
} Fn80011984Keys;

typedef struct Fn80011984Animation {
    GuestPtr keys;
    u32 duration;
} Fn80011984Animation;

typedef struct Fn80011984State {
    GuestPtr animation;
    u32 value_04;
    u32 duration_08;
    u32 index_0C;
    float value_10;
    float step_14;
    float time_18;
    Vec3f_80011694 value_1C;
} Fn80011984State;

typedef struct Key {
    u32 time;
    float x;
    float y;
    float z;
} Key;

typedef struct KeyTable {
    GuestPtr keys;
    u32 unused;
    u32 count;
} KeyTable;

typedef struct KeyStream {
    GuestPtr table;
    u32 duration;
} KeyStream;

typedef struct Animation {
    GuestPtr first;
    GuestPtr second;
    u32 duration;
    u32 first_index;
    u32 second_index;
    float step;
    float time;
    float first_value[3];
    float second_value[3];
} Animation;

typedef struct State800121D8 {
    s8 mode_00;
    s8 previous_mode_01;
    s16 selected_02;
    u8 pad_04[4];
    f32 height_08;
    f32 distance_0C;
    u8 pad_10[0x1E];
    u8 index_2E;
    u8 pad_2F;
    s16 substate_30;
} State800121D8;

typedef struct Inner800121D8 {
    u8 pad_00[0x20];
    Vec3f current_20;
    Vec3f context_2C;
    Vec3f previous_38;
    u8 pad_44[0x24];
    u32 flags_68;
    State800121D8 *state_6C;
} Inner800121D8;

typedef struct Object800121D8 {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 lifecycle_19;
    u8 pad_1A[0xA];
    Inner800121D8 *inner_24;
} Object800121D8;

typedef struct ActorData800121D8 {
    u8 pad_00[0xF0];
    u32 flags_F0;
    u8 pad_F4[0x70];
    f32 value_164;
    u8 pad_168[0x84];
    u32 flags_1EC;
} ActorData800121D8;

typedef struct ActorBody800121D8 {
    u8 pad_00[0x4C];
    ActorData800121D8 *data_4C;
} ActorBody800121D8;

typedef struct ActorLoop800121D8 {
    s8 index;
    SkiesTask **position;
} ActorLoop800121D8;

typedef struct Fn800125A8Work {
    u8 pad_00[2];
    s16 target_02;
    s16 other_04;
    u8 pad_06[2];
    f32 yaw_08;
    f32 radius_0C;
    f32 height_10;
    Vec3f eye_step_14;
    Vec3f look_step_20;
    s16 frames_2C;
    u8 pad_2E[2];
    s16 state_30;
} Fn800125A8Work;

typedef struct Fn800125A8Camera {
    u8 pad_00[0x20];
    Vec3f eye_20;
    Vec3f orientation_2C;
    Vec3f look_38;
    Vec3f target_eye_44;
    Vec3f target_look_50;
    u8 pad_5C[0x10];
    Fn800125A8Work *work_6C;
} Fn800125A8Camera;

typedef struct Fn800125A8ActorData {
    u8 pad_000[0xF0];
    u32 flags_F0;
    u8 pad_0F4[0x70];
    f32 value_164;
    u8 pad_168[0x84];
    u32 flags_1EC;
} Fn800125A8ActorData;

typedef struct Fn800125A8ActorBody {
    u8 pad_00[0x4C];
    Fn800125A8ActorData *data_4C;
} Fn800125A8ActorBody;

typedef struct State { u8 reserved[2]; s16 primary, secondary; u8 reserved6[0x29]; s8 mode; s16 stage; } State;

typedef struct Work { u8 reserved[0x20]; Vec3f current; u32 context[3]; Vec3f previous; u8 reserved44[0x28]; State *state; } Work;

typedef struct Action { u8 reserved[0x30]; void *context; } Action;

typedef struct Data { u8 reserved[6]; s16 type, subtype; u8 reservedA[0xE6]; u32 flags; u8 reservedF4[0x70]; f32 value; u8 reserved168[0x84]; u32 flags1EC; } Data;

typedef struct Body { u8 reserved[0x10]; GuestPtr action; u8 reserved14[0x38]; Data *data; } Body;

typedef struct Actor { u8 reserved[0x24]; Body *body; } Actor;

typedef struct ActorLoop { s8 index; Actor **position; } ActorLoop;

typedef struct FlagRecord800136DC {
    u8 pad_00[0x20];
    u32 flags_20;
} FlagRecord800136DC;

typedef struct Fn80013FD0State {
    char pad_00[8];
    f32 value_08;
    f32 step_0c;
    char pad_10[0x1c];
    s16 count_2c;
    char pad_2e[2];
    s16 mode_30;
    u32 flags_34;
} Fn80013FD0State;

typedef struct Fn80013FD0Inner {
    char pad_00[0x20];
    Vec3f vector_20;
    u32 context_2c[3];
    Vec3f vector_38;
    char pad_44[0x28];
    Fn80013FD0State *state_6c;
} Fn80013FD0Inner;

typedef struct Fn800143A0State {
    char pad_00[0x30];
    s16 state_30;
} Fn800143A0State;

typedef struct Fn800143A0Inner {
    char pad_00[0x20];
    Vec3f current_20;
    Vec3f context_2C;
    Vec3f previous_38;
    char pad_44[0x28];
    Fn800143A0State *state_6C;
} Fn800143A0Inner;

typedef struct Fn80014784Payload {
    u8 pad_00[0x6C];
    void *field_6C;
} Fn80014784Payload;

typedef struct Fn80014784Node {
    u8 pad_00[0x24];
    Fn80014784Payload *payload_24;
} Fn80014784Node;

typedef struct Fn80014808Camera {
    Vec3f position_00;
    Vec3f direction_0C;
    s16 angle_18;
    u8 pad_1A[6];
    Vec3f eye_20;
    s32 yaw_2C;
    s32 pitch_30;
    s32 roll_34;
    Vec3f target_38;
} Fn80014808Camera;

typedef struct Fn800149ACObject {
    u8 pad_00[0x68];
    u32 flags_68;
} Fn800149ACObject;

typedef struct Fn80014BA8Object {
    s8 index_00;
} Fn80014BA8Object;

typedef struct Fn80014BA8Child {
    u8 pad_00[0x4C];
    Fn80014BA8Object *object_4C;
} Fn80014BA8Child;

typedef struct Fn80014D1CEntry {
    GuestPtr name_00;
    u32 words_04[2];
} Fn80014D1CEntry;

typedef struct Fn80014D1CTable {
    GuestPtr entries_00;
    u32 count_04;
} Fn80014D1CTable;

typedef struct Fn80014D1CRecord {
    u8 pad_00[0x0E];
    s16 value_0E;
    u8 pad_10[8];
} Fn80014D1CRecord;

typedef struct Fn80014D1CState {
    s8 id_00;
    u8 pad_01[0xDB];
    GuestPtr records_DC;
    u8 pad_E0[4];
    s16 current_E4;
    u8 pad_E6[0x1AE];
    s16 slot_294;
} Fn80014D1CState;

typedef struct Fn80014D1CMiddle {
    u8 pad_00[8];
    GuestPtr names_08;
    u8 pad_0C[0x3C];
    GuestPtr table_48;
    Fn80014D1CState *state_4C;
} Fn80014D1CMiddle;

typedef struct Fn80014EC4Object {
    u8 pad_00[0x134];
    u32 field_134;
} Fn80014EC4Object;

typedef struct Fn80014EC4Child {
    u8 pad_00[0x4C];
    Fn80014EC4Object *object_4C;
} Fn80014EC4Child;

typedef struct Fn80014EC4Input {
    s8 index_00;
    u8 pad_01[0x47];
    s8 selected_48;
} Fn80014EC4Input;

typedef struct Index80014F50 {
    s8 slot_00;
} Index80014F50;

typedef struct State80014F50 {
    char pad_00[0x4C];
    Index80014F50 *index_4C;
} State80014F50;

typedef struct UnknownSubSub {
    char pad0[0x50];
    u32 flags;
} UnknownSubSub;

typedef struct UnknownSub {
    char pad0[0x4c];
    UnknownSubSub *sub;
} UnknownSub;

typedef union Fn80015020Index {
    u8 raw;
    s8 signed_value;
} Fn80015020Index;

typedef struct Fn80015020Object {
    Fn80015020Index index_00;
    u8 pad_01[0x43];
    u32 flags_44;
} Fn80015020Object;

typedef struct Fn80015020Child {
    u8 pad_00[0x4C];
    Fn80015020Object *object_4C;
} Fn80015020Child;

typedef struct Fn80015138Object {
    s8 index_00;
    u8 pad_01[0x43];
    u32 flags_44;
} Fn80015138Object;

typedef struct Fn80015138Child {
    u8 pad_00[0x4C];
    Fn80015138Object *object_4C;
} Fn80015138Child;

typedef struct Fn800152A0Object {
    s8 index_00;
    u8 pad_01[0x43];
    u32 field_44;
    u8 pad_48[0x8];
    u32 flags_50;
    u8 pad_54[0x188];
    GuestPtr field_1DC;
} Fn800152A0Object;

typedef struct Fn800152A0Child {
    u8 pad_00[0x4C];
    Fn800152A0Object *object_4C;
} Fn800152A0Child;

typedef struct Fn80015344Object {
    s8 index_00;
    u8 pad_01[0x43];
    u32 field_44;
    u8 pad_48[0x194];
    GuestPtr field_1DC;
} Fn80015344Object;

typedef struct Fn80015344State {
    u8 pad_00[0x4C];
    Fn80015344Object *object_4C;
} Fn80015344State;

typedef struct Fn800153E0Entry {
    int key;
    int value;
} Fn800153E0Entry;

typedef struct Fn800154BCInner {
    s8 magic0;
    s8 magic1;
    u8 padE;
    s8 magic3;
} Fn800154BCInner;

typedef struct Fn800154BCMiddle {
    u8 pad0[0x10];
    GuestPtr inner;             /* the registry node */
} Fn800154BCMiddle;

typedef struct Fn800154BCRoot {
    u8 pad0[0x24];
    Fn800154BCMiddle* middle;
} Fn800154BCRoot;

typedef struct Fn8001552CObject {
    unsigned char pad0[0xEC];
    u32 flags;
} Fn8001552CObject;

typedef struct Fn80015580Inner {
    char pad_0[0xEC];
    u32 flags;
} Fn80015580Inner;

typedef struct Fn80015580Middle {
    char pad_0[0x4C];
    Fn80015580Inner *inner;
} Fn80015580Middle;

typedef struct Fn80015580Task {
    char pad_0[0x24];
    void *payload;
} Fn80015580Task;

typedef struct Fn80015640Task {
    char pad_0[0x18];
    u8 flags;
    u8 state;
} Fn80015640Task;

typedef struct Fn80015728Inner {
    char pad_0[0x6];
    s16 type;
    char pad_8[0x48];
    u32 flags;
    char pad_54[0xE0];
    s32 state;
} Fn80015728Inner;

typedef struct Fn80015728Middle {
    char pad_0[0x4C];
    Fn80015728Inner *inner;
} Fn80015728Middle;

typedef struct Fn80015880Value {
    char pad_00[0x0C];
    char value_0C;
} Fn80015880Value;

typedef struct Fn80015880Inner {
    char pad_00[0x10];
    GuestPtr value_10;          /* the registry node */
} Fn80015880Inner;

typedef struct Fn80015880Object {
    char pad_00[0x24];
    Fn80015880Inner *inner_24;
} Fn80015880Object;

_Static_assert(__builtin_offsetof(Fn800114ACMiddle, position_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Fn800114ACMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Fn800114ACEntry, middle_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(Fn80011984State) == 0x28, "the record keeps its retail 0x28 bytes");
_Static_assert(sizeof(Fn80011984Animation) == 8, "the stream is 8 retail bytes");
_Static_assert(sizeof(Fn80011984Keys) == 0xC, "the key table is 0xC retail bytes");
_Static_assert(sizeof(Fn80011984Key) == 0x10, "keys are 0x10 retail bytes");
_Static_assert(sizeof(Animation) == 0x34, "the record keeps its retail 0x34 bytes");
_Static_assert(sizeof(KeyStream) == 8, "the stream is 8 retail bytes");
_Static_assert(sizeof(KeyTable) == 0xC, "the key table is 0xC retail bytes");
_Static_assert(sizeof(Key) == 0x10, "keys are 0x10 retail bytes");
_Static_assert(__builtin_offsetof(Inner800121D8, state_6C) == 0x70, "the work pointer where battle_camera_create_target_task and battle_camera_target_mode put it");
_Static_assert(__builtin_offsetof(ActorBody800121D8, data_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Fn800125A8Camera, target_look_50) == 0x50, "camera vectors at retail offsets");
_Static_assert(__builtin_offsetof(Fn800125A8Camera, work_6C) == 0x70, "the work pointer where battle_camera_target_task and battle_camera_create_target_task put it");
_Static_assert(__builtin_offsetof(Fn800125A8Work, state_30) == 0x30, "work block at retail offsets");
_Static_assert(__builtin_offsetof(Fn800125A8ActorData, flags_1EC) == 0x1EC, "actor data at retail offsets");
_Static_assert(__builtin_offsetof(Body, data) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Actor, body) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(Fn80014784Payload, field_6C) == 0x70, "the work pointer where battle_camera_target_task and battle_camera_target_mode read it");
_Static_assert(__builtin_offsetof(Fn80014784Node, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(Fn80014D1CEntry) == 0xC && sizeof(Fn80014D1CTable) == 8, "texture lists keep retail layout");
_Static_assert(__builtin_offsetof(Fn80014D1CState, slot_294) == 0x294, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(Fn80014D1CMiddle, table_48) == 0x48, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Fn80014D1CMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Fn800152A0Object, field_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(Fn80015344Object, field_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(Fn800154BCRoot, middle) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(Fn80015880Object, inner_24) == 0x28, "task slot 0 is at host +0x28");

extern const Fn800153E0Entry battle_route_key_values[];
extern const Fn800153E0Entry battle_route_key_steps[];
extern Vec3f_80011694 battle_placement_points[62];
extern BattleSlotMotion battle_slots[];
extern SkiesBattleMember *battle_members[];
extern SkiesTask *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern u32 lbl_8030A6D4[];
extern f32 battle_camera_saved_yaw;
extern s32 lbl_80346AB4;
extern unsigned int lbl_803472F4;
extern s32 battle_party_left_to_act;
extern s8 acting_battle_slot;
extern s32 current_battle_phase;
extern signed short battle_slot_wait_bits;
extern s32 battle_mode_state;
extern void *lbl_80347394;
extern s32 active_pad_index;
extern void *task_layer4;
extern const f32 lbl_80348238;

extern int battle_match_table_count(void *,int,int,s16,s16);
extern void keyframe_ring_sample_by_angle(Vec3f_80011694 *values, s16 count, Vec3f_80011694 *output, float angle);
extern void battle_opening_status_task(void);
extern int battle_slots_any_state_above_reference(int);
extern int battle_slots_any_masked_state_set(int);
extern u8 battle_character_pick_random_by_class(int value);
extern void battle_party_start_turn_poses(u8 index);
extern int battle_character_exists(int);
extern s8 battle_actor_classify_state_record(Fn80014D1CState *state);
extern void battle_character_start_queued_action(SkiesTask *);
extern int battle_selection_pair_resolved(s16 *, s16 *);
extern void battle_selection_pair(s16 *primary, s16 *secondary);
extern void battle_object_local_to_world(Vec3f_80011694 *input, Vec3f_80011694 *output, Fn80015880Object *object);
extern int battle_name_classify_six_pairs(char *probe);
extern SkiesTask *battle_character_find_by_id(int index);
extern void* battle_character_find_by_id_or_first(int index);
extern void battle_status_window_clear_or_latch_mask(int index, int mask, s32 mode);
extern void battle_status_window_clear_activity(s16 index);
extern s32 battle_status_window_exists(s16 index);
extern void battle_slots_refresh_unless_suppressed(void);
extern void battle_status_window_reset_forward(void);
extern void battle_status_window_set_step_gated(s32 value, s32 state);
extern void battle_status_window_show_or_hide_gated(s32 value, s32 state);
extern void battle_texture_list_copy_entry(Fn80014D1CTable *dst, u16 dst_index, Fn80014D1CTable *src, u16 src_index);
extern Object800121D8 *battle_task_node_create_counted(void (*)(void));
extern void battle_stv_start_next_load(void);
extern void battle_camera_action_start_task(int,int);
extern void battle_camera_capture_current_and_previous(Vec3f *current, Vec3f *previous, void *source, f32 value);
extern void battle_member_apply_model_records(s8 index);
extern void battle_random_camera_angle(f32 *);
extern void battle_vector_subtract(Vec3f *from, Vec3f *to, Vec3f *out);
extern float u16_scale_to_float_wrapped(int);
extern void battle_vector_copy_words(const void *, Vec3f_80011694 *);
extern void vector_z_rotate_by_mode(Vec3f *, s8, f32, f32, f32);
extern int arena_allocate_filled(void **, int, int);
extern s32 battle_resources_ready(void);
extern void battle_resources_finish_cleanup(void);
extern int battle_mld_all_released(void);
extern int battle_selector_next_usable(void);
extern void battle_vector_subtract_second(const Vec3f_80011694 *, const Vec3f_80011694 *, Vec3f_80011694 *);
extern void battle_vector_add(Vec3f *add, Vec3f *target);
extern void battle_vector_copy(f32 *source, f32 *destination);
extern f32 battle_distance_3d(f32 *first, f32 *second);
extern void direction_angles_from_a_to_b(Angles *, const Vec3f_80011694 *, const Vec3f_80011694 *);
extern s32 battle_slot_is_able(s8 index);
/* skies: --live-battles' follow camera (src/features/live_battle/live_battle.c); 0 leaves the view alone */
extern int skies_live_battle_camera(float *eye, float *look);
extern void rotation_turn_fixed_pair(Vec3f *destination_a, Vec3f *destination_b, const s32 *rotation);
extern void rotation_turn_fixed_vector(Vec3f *destination, const s32 *rotation);
extern void arena_free_list0_clone(State800121D8 *state);
extern void *arena_allocate_tracked(int size);
extern Fn80014784Node *task_set_task(void *pool, void (*callback)(void));
extern void camera_reset_view_from_eye(Fn80014808Camera *camera);
extern s32 camera_negated_angle_between(const Vec3f *direction, const Vec3f *source);
extern int game_rand(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_camera_set_defaults(void *object);
extern float geometry_point_line_distance(Vec3f_80011694 *, Ray *, Vec3f_80011694 *);
extern void debug_text_set_colour(u32);
extern void debug_text_set_glyph_size(int);
extern void render_matrix_copy_current_out(void *matrix);
extern void *memset(void *dst, int value, unsigned int size);

void battle_actors_zero_speed_not_listed(u8 *arg0);
void battle_camera_proximity_speed_limit(s32 arg0, s32 arg1, s32 arg2);
void battle_actors_limit_speed_overwrite(s32 arg0, s32 arg1);
void battle_actors_stop_all(int arg0_wide);
int battle_actor_stop(int arg0, int arg1);
f32 battle_characters_bounding_square(Vec3f *output, f32 *width_output, f32 *depth_output, int use_state_position_wide);
float battle_camera_nearest_candidate_radius(Vec3f_80011694 *arg0, int arg1_wide, Vec3f_80011694 *arg2, s8 *arg3);
int battle_camera_projected_distance(Vec3f_80011694 *point, Vec3f_80011694 *other, float *output, Vec3f_80011694 *reference);
int battle_key_animation_step_one_stream(Fn80011984State *state);
int battle_key_animation_step_two_stream(Animation *animation);
int battle_camera_axis_boundary_adjust(Vec3f_80011694 *point, float *result, int axis_wide);
void battle_camera_shake_set_angles(float *value);
void battle_camera_shake_set_offset(float *value);
void battle_camera_copy_state_64(void* object);
void battle_camera_copy_target(float *arg0);
void battle_camera_copy_eye(float *arg0);
s32 battle_mode_result_code(void);
void battle_camera_overview_mode(Object800121D8 *object);
void battle_camera_target_mode(void *object);
int battle_object_test_state_bit21(int index_wide);
void battle_camera_select_behaviour(SkiesTask *owner);
void battle_camera_vector_step_and_forward(Vec3f *current, Vec3f *delta, void *context, f32 y, f32 z);
f32 battle_camera_extent_selector_1(Vec3f *destination, f32 *magnitude);
f32 battle_camera_extent_selector_0(Vec3f *destination, f32 *magnitude);
void battle_camera_target_task(Object800121D8 *object);
void battle_mode_history_and_colours(int mode_wide, int update_wide);
void battle_camera_idle_drift(SkiesTask *object);
void battle_camera_setup_sequence_step(SkiesTask *object);
void battle_camera_overview(Object800121D8 *object);
void battle_camera_create_target_task(void);
void battle_camera_apply_view_with_shake(Fn80014808Camera *camera, void *matrix);
void battle_camera_apply_body(void);
int battle_camera_release_body(int selector_wide, void *object);
void battle_camera_install_body(int selector_wide, Fn800149ACObject *object);
void battle_objects_dispatch_missing_capabilities(void);
unsigned int battle_slot_status_bits(int index_wide, unsigned int mask);
int battle_test_action_modes_in_mode7(void *arg0);
void battle_actor_mask_clear_low(void);
void battle_actor_mask_set_low(void);
void battle_character_swap_texture(SkiesTask *object, int value_wide);
int battle_input_selected_object_ready(Fn80014EC4Input *input);
int battle_object_slot_active(SkiesTask *object);
void battle_slot_group_dispatch_capabilities(int arg0_wide);
void battle_slot_dispatch_missing_capabilities(s32 index);
void battle_slot_group_reconcile_capabilities(int group_wide);
void battle_members_copy_colours(void);
void battle_member_copy_colour(int index_wide);
int record_present_and_above_one(u32 *arg0);
int battle_route_key_classify(int selector, int key);
int battle_item_mapped_value(int value_wide);
int battle_object_is_ma_model(Fn800154BCRoot* root);
s32 battle_object_mode_from_status_bits(Fn8001552CObject *object);
void battle_pending_flag_task_start_unless_blocked(void);
void battle_camera_request_mode11(void);
void battle_camera_mode11_task(Fn80015640Task *task);
s32 battle_pending_flag_task_allowed(void);
s32 name_is_ma1_or_ma2(const s8 *data);
int battle_character_placement_points(int index_wide, Vec3f_80011694 *first_output, Vec3f_80011694 *second_output, float angle);

/* --- 0x80011160: zero the speed of the actors not in a list --- */

/*
 * Departure from the decomp: the battle task keeps its battle object at slot 0, host +0x28 (task.h),
 * where the decomp reads retail +0x24, and the object keeps its state as a host
 * pointer at +0x50 (battle_object.h), where the decomp reads retail +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0009 (task header); Decision 0010.
 *
 * Zeroes the value at +0x164 (speed) of every indexed actor whose state index is not
 * in the 12-byte list arg0.
 */

/* Zeroes the value at +0x164 (speed) of every indexed actor whose state
   index is not in the 12-byte list `arg0`. */
void battle_actors_zero_speed_not_listed(u8 *arg0) {
    s8 i;

    for (i = 0; i < 12; i++) {
        u8 *entry = ((u8 * (*)(s8))battle_character_find_by_id)(i);

        if (entry != 0) {
            s8 j = 0;
            u8 *obj = *(u8 **)(*(u8 **)(entry + 0x28) + 0x50);

            while (j < 12) {
                if ((s8)obj[0] == (s8)arg0[j]) {
                    break;
                }
                j++;
            }

            if (j == 12) {
                *(float *)(obj + 0x164) = 0.0f;
            }
        }
    }
}

/* --- 0x80011208: limit a speed by the nearest actor --- */

/*
 * battle_camera_proximity_speed_limit: limit a speed by the nearest actor.
 *
 * Game: measures the horizontal distance from the reference position to each of the 13 actors but
 *   the two excluded and limits the speed by the nearest.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_camera_proximity_speed_limit(s32 arg0, s32 arg1, s32 arg2)
{
    Vec3f position;

    battle_vector_copy(&battle_camera_globals.eye.x, &position.x);
    {
        SkiesTask **entries = ((SkiesTask * *)&battle_character_tasks);
        signed char mode = (s8)arg2;
        s8 i;

        for (i = 0; i < 13; i++) {
            SkiesTask *object = entries[i];
            Fn80011208Middle *middle;
            Fn80011208State *state;
            f32 distance;
            f32 radius;
            f32 proposed;
            f32 scale;

            if (object == 0) {
                continue;
            }
            middle = ((Fn80011208Middle *)TASK_SLOT0(object));
            state = middle->state_4C;
            if ((state->flags_F0 & 0x80000000) != 0) {
                continue;
            }
            if ((s8)state->index_00 == (s8)arg0 ||
                (s8)state->index_00 == (s8)arg1) {
                continue;
            }

            position.y = middle->position_1C.y;
            distance = battle_distance_3d(&position.x, &middle->position_1C.x);
            radius = 7.5f;
            if ((state->flags_EC & 0x00200000) != 0) {
                radius *= 3.0f;
            } else {
                radius *= 1.5f;
            }
            distance -= radius;
            if (distance < 0.0f) {
                distance = 0.0f;
            }
            distance /= 7.5f;
            scale = -(1.0f - distance);
            if (scale < 0.0f) {
                f32 limit = 3.0f * scale;
                proposed = state->value_164;
                if (proposed > limit) {
                    proposed = limit;
                }
                if (proposed < -1.0f) {
                    proposed = -1.0f;
                }
            } else {
                proposed = 0.0f;
            }

            if (mode != 1) {
                state->value_164 = proposed;
            } else if (state->value_164 > proposed) {
                state->value_164 = proposed;
            }
        }
    }
}

/* --- 0x80011370: speed limit near actors, overwrite mode (battle_camera_proximity_speed_limit mode 0) --- */

/* Speed limit near actors, overwrite mode (battle_camera_proximity_speed_limit mode 0). */
void battle_actors_limit_speed_overwrite(s32 arg0, s32 arg1) {
    battle_camera_proximity_speed_limit(arg0, arg1, 0);
}

/* --- 0x80011394: stop every actor --- */

/*
 * Departure from the decomp: the battle task keeps
 * its battle object at slot 0, host +0x28 (task.h), where the decomp reads retail
 * +0x24, and the object keeps its state as a host pointer at +0x50 (battle_object.h),
 * where the decomp reads retail +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0009 (task header); Decision 0010.
 *
 * Stops every actor in battle_character_tasks (speed 0, flag 0x20000000 at +0x1EC). Actors
 * flagged 0x80000000 at +0xF0 are skipped unless arg0 is set.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Stops every actor in battle_character_tasks (speed 0, flag 0x20000000 at +0x1EC).
   Actors flagged 0x80000000 at +0xF0 are skipped unless arg0 is set. */
void battle_actors_stop_all(int arg0_wide) {
    s8 arg0 = (s8)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    float value = 0.0f;
    s8 i;

    for (i = 0; i < 14; i++) {
        unsigned char *entry = ((void * *)&battle_character_tasks)[i];
        if (entry != 0) {
            unsigned char *obj = *(unsigned char **)(*(unsigned char **)(entry + 0x28) + 0x50);

            if ((*(u32 *)(obj + 0xF0) & 0x80000000u) || (arg0 != 0)) {
                if (arg0 == 0) {
                    continue;
                }
            }

            *(float *)(obj + 0x164) = value;
            *(u32 *)(obj + 0x1EC) |= 0x20000000;
        }
    }
}

/* --- 0x80011400: stops one actor (speed 0, flag 0x20000000) --- */

/* Stops one actor (speed 0, flag 0x20000000). Returns 1 only when an
   unflagged actor was stopped; flag 0x40000 at +0x50 blocks the stop. */
int battle_actor_stop(int arg0, int arg1) {
    SkiesTask *entry = battle_character_find_by_id((s8)arg0);

    if (entry == 0) {
        return 0;
    } else {
        Fn80011400Object *obj = ((Fn80011400Child *)TASK_SLOT0(entry))->object;

        if (obj->flags50 & 0x40000) {
            return 0;
        }

        if (obj->flagsF0 & 0x80000000u) {
            if ((s8)arg1 != 0) {
                int ret = 0;

                obj->value164 = 0.0f;
                obj->flags1EC |= 0x20000000;
                return ret;
            }
            return 0;
        }

        obj->value164 = 0.0f;
        obj->flags1EC |= 0x20000000;
        return 1;
    }
}

/* --- 0x800114AC: bounding square of the battle characters --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference (a host
 * pointer there would move the position at +0x1C), a host registry node
 * (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Over the first 12 battle tasks (battle_character_tasks) whose state lacks flag 0x100 or
 * whose model name has an owner id (battle_name_classify_six_pairs), extends the x/z bounds by each
 * one's position (the object's, or the state's +0x13C when asked) plus a radius
 * (lbl_803481D8 with state flag 0x00200000, else lbl_803481BC). Writes half the
 * absolute extents (scaled by lbl_803481DC) and the corner plus them as the centre
 * (y 0), and returns the largest state radius (+0x15C).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

f32 battle_characters_bounding_square(Vec3f *output, f32 *width_output, f32 *depth_output,
                int use_state_position_wide)
{
    s8 use_state_position = (s8)use_state_position_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 min_z;
    f32 max_x;
    f32 min_x;
    f32 max_z;
    f32 max_radius;
    Fn800114ACEntry *entry;
    Fn800114ACState *state;
    Fn800114ACMiddle *middle;
    s16 index;

    max_z = max_x = -500.0f;
    min_z = min_x = 500.0f;
    max_radius = 0.0f;
    for (index = 0; index < 12; index++) {
        entry = ((Fn800114ACEntry * *)&battle_character_tasks)[index];

        if (entry != 0) {
            state = entry->middle_24->state_4C;

            if ((state->flags_EC & 0x100) == 0 ||
                (s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(entry->middle_24->probe_10))->name_10) >= 0) {
                Vec3f position;
                f32 radius;

                middle = entry->middle_24;

                if (use_state_position == 0) {
                    battle_vector_copy(&middle->position_1C, &position);
                } else {
                    battle_vector_copy(&state->position_13C, &position);
                }

                if ((state->flags_EC & 0x00200000) != 0) {
                    radius = 22.5f;
                } else {
                    radius = 7.5f;
                }

                if (position.x + radius > max_x) {
                    max_x = position.x + radius;
                }
                if (position.x - radius < min_x) {
                    min_x = position.x - radius;
                }
                if (position.z + radius > max_z) {
                    max_z = position.z + radius;
                }
                if (position.z - radius < min_z) {
                    min_z = position.z - radius;
                }
                if (max_radius < state->radius_15C) {
                    max_radius = state->radius_15C;
                }
            }
        }
    }

    {
        f32 width = max_x - min_x;
        f32 depth;

        if (width < 0.0f) {
            width = -1.0f * width;
        }
        depth = max_z - min_z;
        if (depth < 0.0f) {
            depth = -1.0f * depth;
        }

        width *= 0.5f;
        depth *= 0.5f;
        *width_output = width;
        *depth_output = depth;
        output->x = min_x + width;
        output->z = min_z + depth;
        output->y = 0.0f;
    }

    return max_radius;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80011694: find the nearest actor through the angular test --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_camera_nearest_candidate_radius: find the nearest actor through the angular test.
 *
 * Game: evaluates each of the twelve objects but the selected one with battle_camera_projected_distance, sums the
 *   adjusted distance and publishes the smallest radius; with none returns a random value near
 *   5000.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
float battle_camera_nearest_candidate_radius(Vec3f_80011694 *arg0, int arg1_wide, Vec3f_80011694 *arg2, s8 *arg3)
{ s16 arg1 = (s16)arg1_wide; /* skies: narrowed on entry, as on PowerPC */
    float total = 0.0f;
    float best = 0.0f;
    float distance;
    s8 i;

    *arg3 = -1;
    for (i = 0; i < 12; i++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[i];

        if (entry != 0) {
            Fn80011694Middle *middle = ((Fn80011694Middle *)TASK_SLOT0(entry));
            Fn80011694State *state = middle->state_4C;

            if ((state->flags_F0 & 0x80000000u) == 0 &&
                state->index_00 != arg1 &&
                battle_camera_projected_distance(arg0, (Vec3f_80011694 *)((char *)middle + 0x1C),
                             &distance, arg2) != 0) {
                float adjustment = 7.5f;

                if ((state->flags_EC & 0x00200000) != 0) {
                    adjustment *= 3.0f;
                }
                distance -= adjustment;
                total += distance;
                if (best <= state->radius_15C) {
                    *arg3 = state->index_00;
                    best = state->radius_15C;
                }
            }
        }
    }

    if (0.0f == total) {
        return 3.0517578e-5f * (float)game_rand() + 5000.0f;
    }
    return total;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800117EC: project a point on the reference ray and test its angle --- */

static inline void copy_vector(const Vec3f_80011694 *source, Vec3f_80011694 *dest) {
    float x = source->x;
    float y = source->y;
    float z = source->z;
    dest->x = x;
    dest->y = y;
    dest->z = z;
}

/*
 * battle_camera_projected_distance: project a point on the reference ray and test its angle.
 *
 * Game: aligns the reference to the point's height, projects the other point on the ray and
 *   accepts it by angle.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_camera_projected_distance(Vec3f_80011694 *point, Vec3f_80011694 *other, float *output, Vec3f_80011694 *reference)
{
    Ray ray;
    Vec3f_80011694 target, nearest, base, delta;
    Angles other_angle, point_angle;
    float distance, projection, angle;

    if (reference != 0) {
        battle_vector_copy(reference, &base);
    } else {
        battle_vector_copy((Vec3f_80011694 *)&battle_camera_globals.eye, &base);
    }
    base.y = point->y;
    copy_vector(&base, &ray.origin);
    battle_vector_subtract_second(&base, point, &delta);
    copy_vector(&delta, &ray.direction);
    target.x = other->x;
    target.y = other->y;
    target.z = other->z;
    projection = geometry_point_line_distance(&target, &ray, &nearest);
    distance = battle_distance_3d(&base, other);
    if (distance <= battle_distance_3d(&base, point)) {
        direction_angles_from_a_to_b(&other_angle, other, &base);
        direction_angles_from_a_to_b(&point_angle, point, &base);
        angle = u16_scale_to_float_wrapped(other_angle.y);
        angle -= u16_scale_to_float_wrapped(point_angle.y);
        if (angle < 0.0f) {
            angle = -1.0f * angle;
        }
        if (angle < 45.0f) {
            *output = projection;
        } else {
            return 0;
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x80011984: step a one-stream key animation record --- */

/*
 * Departure from the decomp: the record is the 0x28-byte retail record its callers embed in their effect work
 * records (battle_attached_effect_task, battle_attached_effect_tweaked_task, battle_configured_effect_model_task, at +0x2C): its stream word
 * (+0x00) holds battle_model_record_read_chunk_value's 32-bit guest address, so it is a GuestPtr and every
 * later field stays at its retail offset (the decomp's host pointer would move them
 * by 4). The stream {table, duration} and the key table {keys, unused, count} are
 * relocated model data (model_data.c), so their table and keys words are guest
 * addresses too; each is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008.
 *
 * Takes the stream's duration and advances the time by the step, returning 1 at the
 * end. Otherwise moves to the key at or after the time: copies an exact key's
 * value, or interpolates from the previous key; returns 2 when it passed a key,
 * else 0.
 */

int battle_key_animation_step_one_stream(Fn80011984State *state)
{
    Fn80011984Keys *key_info;
    Fn80011984Key *keys;
    int result = 0;

    state->duration_08 = ((Fn80011984Animation *)HOST(state->animation))->duration;
    state->time_18 += state->step_14;
    if (state->time_18 >= (float)state->duration_08) {
        return 1;
    }

    key_info = (Fn80011984Keys *)HOST(((Fn80011984Animation *)HOST(state->animation))->keys);
    keys = (Fn80011984Key *)HOST(key_info->keys);
    while (key_info->count > state->index_0C) {
        if (state->time_18 == (float)keys[state->index_0C].time) {
            battle_vector_copy(&keys[state->index_0C].value.x, &state->value_1C.x);
            break;
        }

        if ((float)keys[state->index_0C].time > state->time_18) {
            float dx = keys[state->index_0C].value.x -
                keys[state->index_0C - 1].value.x;
            float dy = keys[state->index_0C].value.y -
                keys[state->index_0C - 1].value.y;
            float dz = keys[state->index_0C].value.z -
                keys[state->index_0C - 1].value.z;
            state->value_1C.x = keys[state->index_0C - 1].value.x +
                dx * state->time_18 / (float)keys[state->index_0C].time;
            state->value_1C.y = keys[state->index_0C - 1].value.y +
                dy * state->time_18 / (float)keys[state->index_0C].time;
            state->value_1C.z = keys[state->index_0C - 1].value.z +
                dz * state->time_18 / (float)keys[state->index_0C].time;
            break;
        }

        result = 2;
        state->index_0C++;
    }

    return result;
}

/* --- 0x80011B40: step a two-stream key animation record --- */

/*
 * Departure from the decomp: the record is the 0x34-byte retail record battle_camera_path_effect_task embeds in its work record
 * (+0x88): its two stream words (+0x00, +0x04) hold battle_model_record_read_chunk_value's 32-bit guest
 * addresses, so they are GuestPtr and every later field stays at its retail offset.
 * The streams {table, duration} and key tables {keys, unused, count} are relocated
 * model data (model_data.c), so their table and keys words are guest addresses too;
 * each is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008.
 *
 * Takes the first stream's duration and advances the time by the step, returning 1
 * at the end. Otherwise, for each stream, moves to the key at or after the time:
 * copies an exact key's value, or interpolates from the previous key; returns 2
 * when it passed a key, else 0.
 */

int battle_key_animation_step_two_stream(Animation *animation) {
    KeyTable *first_table;
    KeyTable *second_table;
    Key *keys;
    struct { float x, y, z; } delta;
    int result = 0;

    animation->duration = ((KeyStream *)HOST(animation->first))->duration;
    animation->time += animation->step;
    if (animation->time >= (float)animation->duration) {
        return 1;
    }

    first_table = (KeyTable *)HOST(((KeyStream *)HOST(animation->first))->table);
    second_table = (KeyTable *)HOST(((KeyStream *)HOST(animation->second))->table);
    keys = (Key *)HOST(first_table->keys);
    while (first_table->count > animation->first_index) {
        if (animation->time == (float)keys[animation->first_index].time) {
            battle_vector_copy(&keys[animation->first_index].x, animation->first_value);
            break;
        }
        if ((float)keys[animation->first_index].time > animation->time) {
            delta.x = keys[animation->first_index].x -
                keys[animation->first_index - 1].x;
            delta.y = keys[animation->first_index].y -
                keys[animation->first_index - 1].y;
            delta.z = keys[animation->first_index].z -
                keys[animation->first_index - 1].z;
            animation->first_value[0] = keys[animation->first_index - 1].x +
                delta.x * animation->time / (float)keys[animation->first_index].time;
            animation->first_value[1] = keys[animation->first_index - 1].y +
                delta.y * animation->time / (float)keys[animation->first_index].time;
            animation->first_value[2] = keys[animation->first_index - 1].z +
                delta.z * animation->time / (float)keys[animation->first_index].time;
            break;
        }
        result = 2;
        animation->first_index++;
    }

    keys = (Key *)HOST(second_table->keys);
    while (second_table->count > animation->second_index) {
        if (animation->time == (float)keys[animation->second_index].time) {
            battle_vector_copy(&keys[animation->second_index].x, animation->second_value);
            break;
        }
        if ((float)keys[animation->second_index].time > animation->time) {
            delta.x = keys[animation->second_index].x -
                keys[animation->second_index - 1].x;
            delta.y = keys[animation->second_index].y -
                keys[animation->second_index - 1].y;
            delta.z = keys[animation->second_index].z -
                keys[animation->second_index - 1].z;
            animation->second_value[0] = keys[animation->second_index - 1].x +
                delta.x * animation->time / (float)keys[animation->second_index].time;
            animation->second_value[1] = keys[animation->second_index - 1].y +
                delta.y * animation->time / (float)keys[animation->second_index].time;
            animation->second_value[2] = keys[animation->second_index - 1].z +
                delta.z * animation->time / (float)keys[animation->second_index].time;
            break;
        }
        result = 2;
        animation->second_index++;
    }
    return result;
}

/* --- 0x80011E50: adjust a distance at the reference axis boundary --- */

/*
 * battle_camera_axis_boundary_adjust: adjust a distance at the reference axis boundary.
 *
 * Game: projects the chosen horizontal axis on the reference and returns a fixed adjustment when
 *   the point lies beyond it.
 * In: as the decompiled source.
 * Out: the adjustment.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_camera_axis_boundary_adjust(Vec3f_80011694 *point, float *result, int axis_wide)
{ u8 axis = (u8)axis_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f_80011694 origin, direction, projected, rotation;
    float coordinate;
    float distance;
    float adjustment;
    battle_vector_copy(&battle_camera_globals.eye.x, &origin);
    battle_vector_copy_words(battle_camera_globals.angles, &rotation);
    battle_vector_copy(&battle_camera_globals.target.x, &direction);
    battle_vector_copy(point, &projected);
    switch (axis) {
    case 0:
        projected.z = origin.z;
        coordinate = point->x;
        if (coordinate < 0.0f && origin.x <= coordinate) {
            *result = -1.0f;
            return 1;
        }
        if (coordinate > 0.0f && origin.x >= coordinate) {
            *result = -1.0f;
            return 1;
        }
        break;
    case 1:
        projected.x = origin.x;
        coordinate = point->z;
        if (coordinate < 0.0f && origin.z <= coordinate) {
            *result = -1.0f;
            return 1;
        }
        if (coordinate > 0.0f && origin.z >= coordinate) {
            *result = -1.0f;
            return 1;
        }
        break;
    }
    projected.y = origin.y;
    distance = battle_distance_3d(&origin, &projected) - 7.5f;
    if (distance < 0.0f) {
        distance = 0.0001f;
    }
    distance /= 7.5f;
    adjustment = -(1.0f - distance);
    if (adjustment < 0.0001f) {
        *result = 3.0f * adjustment;
        return 1;
    }
    return 0;
}

/* --- 0x80012020: set the non-zero components of the camera shake angles --- */

/*
 * battle_camera_shake_set_angles: set the non-zero components of the camera shake angles.
 *
 * Game: stores each input component that is not 0.0 at battle_camera_globals +0x7C to +0x84.
 * In: three floats.
 * Out: none.
 * Side effects: writes battle_camera_globals.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_shake_set_angles(float *value)
{
    if (value[0] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x7C) = value[0];
    }
    if (value[1] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x80) = value[1];
    }
    if (value[2] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x84) = value[2];
    }
}

/* --- 0x80012078: set the non-zero components of the camera shake eye offset --- */

/*
 * battle_camera_shake_set_offset: set the non-zero components of the camera shake eye offset.
 *
 * Game: stores each input component that is not 0.0 at battle_camera_globals +0x70 to +0x78.
 * In: three floats.
 * Out: none.
 * Side effects: writes battle_camera_globals.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_shake_set_offset(float *value)
{
    if (value[0] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x70) = value[0];
    }
    if (value[1] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x74) = value[1];
    }
    if (value[2] != 0.0f) {
        *(float *)(((unsigned char *)&battle_camera_globals) + 0x78) = value[2];
    }
}

/* --- 0x800120D0: copy the camera block's three words at +0x64 --- */

/* Copies the three-word triple at battle_camera_globals + 0x64 (camera rotation
   published by battle_camera_apply_view_with_shake) into the caller buffer `object`. */
/*
 * battle_camera_copy_state_64: copy the camera block's three words at +0x64.
 *
 * Game: copies battle_camera_globals +0x64 into the caller's buffer.
 * In: the destination.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_copy_state_64(void* object) {
    battle_vector_copy_words(battle_camera_globals.angles, object);
}

/* --- 0x80012100: copies the vector at battle_camera_globals + 0x58 (camera target published by battle_camera_apply_view_with_shake) into arg0[0..2] --- */

/* Copies the vector at battle_camera_globals + 0x58 (camera target published by
   battle_camera_apply_view_with_shake) into arg0[0..2]. */
void battle_camera_copy_target(float *arg0) {
    battle_vector_copy(&battle_camera_globals.target.x, arg0);
}

/* --- 0x80012130: copies the vector at battle_camera_globals + 0x4C (camera eye published by battle_camera_apply_view_with_shake) into arg0[0..2] --- */

/* Copies the vector at battle_camera_globals + 0x4C (camera eye published by
   battle_camera_apply_view_with_shake) into arg0[0..2]. */
void battle_camera_copy_eye(float *arg0) {
    battle_vector_copy(&battle_camera_globals.eye.x, arg0);
}

/* --- 0x80012160: map the battle mode to a result code --- */

/*
 * Departure from the decomp: lbl_80347394 is a pointer global (about 60 units declare it as an object pointer
 * and config/retail_data.json lays it out as a host pointer), so it is declared as
 * one and tested whole instead of through its low 32 bits.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns -1 while lbl_80347394 is set; otherwise maps the battle mode current_battle_phase
 * to 1, 2, 5, 4, 7, 8 or 9 (modes 1, 4, 7, 8, 5, 3, 6) and -1 for modes 0, 2 and
 * unknown values.
 */

/* Maps the battle mode current_battle_phase to a result code (callers compare
   against 5, i.e. mode 7); -1 while lbl_80347394 is set or for modes 0/2
   and unknown values. The switch owns jumptable_802DAFE0. */
s32 battle_mode_result_code(void) {
    if (lbl_80347394 != 0) {
        return -1;
    }

    switch (current_battle_phase) {
    case 1:
        return 1;
    case 4:
        return 2;
    case 7:
        return 5;
    case 8:
        return 4;
    case 5:
        return 7;
    case 3:
        return 8;
    case 6:
        return 9;
    case 0:
    case 2:
    default:
        return -1;
    }
}

/* --- 0x800121D8: battle camera overview mode (escape / end sequence --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout
 * (0x244 bytes, the retail camera body at +0x88): the primary and secondary camera
 * bodies (+0x40, +0x44) are guest addresses, where the decomp's view put host
 * pointers that moved every later field (flags +0x48, the view at +0x4C, +0xC0,
 * +0x110, +0x160, mode +0x19A) by 8 bytes. The camera body's work pointer stays the
 * host pointer at +0x70 that battle_camera_create_target_task (sized for it) and battle_camera_target_mode use.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Builds an overview around the actors like battle_camera_overview, then runs the
 * end-of-battle sequence: shows the result windows (battle_actor_mask_set_low, battle_status_window_reset_forward),
 * waits for the loader claim (battle_state +0x6C) and the result checks
 * (battle_slots_any_masked_state_set, battle_slots_any_state_above_reference) to start battle_stv_start_next_load, battle_opening_status_task or battle_actor_mask_clear_low,
 * keeps the actors faded, and slowly raises the orbiting camera, publishing the
 * view to the camera globals.
 */

static inline int RestoreCameraHeight(f32 distance, Vec3f *position, f32 *height) {
    switch (battle_camera_globals.body.id_112) {
    case 10: case 11:
        if (battle_camera_globals.body.value_88 == distance &&
            battle_camera_globals.body.vector_38.x == position->x &&
            battle_camera_globals.body.vector_38.y == position->y &&
            battle_camera_globals.body.vector_38.z == position->z) {
            *height = battle_camera_globals.body.value_D8;
            return 1;
        }
        break;
    }
    return 0;
}
void battle_camera_overview_mode(Object800121D8 *object) {
    Inner800121D8 *inner = object->inner_24;
    State800121D8 *state = inner->state_6C;
    ActorLoop800121D8 actors;
    switch (state->substate_30) {
    case 0: {
        Vec3f vector;
        f32 second, first;
        if (battle_state.flags & 0x20000) return;
        battle_camera_install_body(2, 0);
        battle_characters_bounding_square(&vector, &first, &second, 0);
        if (first > second) state->distance_0C = first;
        else state->distance_0C = second;
        state->distance_0C = 2.0f * state->distance_0C;
        vector.y = 0.0f;
        battle_vector_copy(&vector, &inner->previous_38);
        if (!RestoreCameraHeight(state->distance_0C, &inner->previous_38, &state->height_08))
            battle_random_camera_angle(&state->height_08);
        state->substate_30 = 1;
        break;
    }
    case 1:
        battle_actor_mask_set_low(); battle_status_window_reset_forward();
        if (battle_slots_any_masked_state_set(2) || battle_slots_any_state_above_reference(2)) state->substate_30 = 4;
        else { battle_members_copy_colours(); state->substate_30 = 6; }
        break;
    case 2:
        actors.index = 0;
        actors.position = &battle_character_tasks[actors.index];
        for (; actors.index < 14; actors.position++, actors.index++) {
            if (*actors.position) {
                ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(*actors.position))->data_4C;
                if (!(data->flags_F0 & 0x80000000)) {
                    data->value_164 = 0.0f;
                    data->flags_1EC |= 0x20000000U;
                }
            }
        }
        break;
    case 3: battle_camera_proximity_speed_limit(-1, -1, 0); break;
    case 4:
        if (!(battle_state.flags & 0x80000000)) {
            if (battle_state.flags & 0x200) return;
            battle_stv_start_next_load(); state->substate_30 = 5;
        }
        break;
    case 5:
        if (!(battle_state.flags & 0x80000000)) {
            Object800121D8 *task = battle_task_node_create_counted(battle_opening_status_task);
            arena_allocate_filled(&task->inner_24, 8, 0);
            state->substate_30 = 2;
        }
        break;
    case 6:
        if (!(battle_state.flags & 0x80000000)) {
            battle_stv_start_next_load(); state->substate_30 = 7;
        }
        break;
    case 7:
        if (!(battle_state.flags & 0x80000000)) {
            battle_actor_mask_clear_low(); state->substate_30 = 3;
        }
        break;
    }
    actors.index = 0;
        actors.position = &battle_character_tasks[actors.index];
        for (; actors.index < 14; actors.position++, actors.index++) {
        if (*actors.position) {
            ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(*actors.position))->data_4C;
            data->value_164 = 0.0f;
            data->flags_1EC |= 0x20000000U;
        }
    }
    switch (state->substate_30) {
    case 3: case 6: case 7: break;
    default: {
        f32 distance = state->distance_0C;
        f32 height = state->height_08;
        battle_camera_globals.body.id_112 = 11;
        battle_camera_globals.body.value_88 = distance;
        battle_vector_copy(&inner->previous_38, &battle_camera_globals.body.vector_38);
        battle_camera_globals.body.value_D8 = height;
        distance = state->distance_0C;
        vector_z_rotate_by_mode(&inner->current_20, 0, 0.0f, state->height_08, distance);
        inner->current_20.x += inner->previous_38.x;
        inner->current_20.z += inner->previous_38.z;
        inner->current_20.y = distance;
        direction_angles_from_a_to_b(&inner->context_2C, &inner->previous_38, &inner->current_20);
        state->height_08 += 1.0f;
        break;
    }
    }
}

/* --- 0x800125A8: target camera (fly-in, orbit) --- */

/*
 * Whole-function asm in the decomp, written from its C reference in
 * the decompiled source and the arithmetic of the asm. The battle camera task's
 * header is the host SkiesTask (task.h): its camera data is slot 0. The camera data
 * and the battle actors keep the views their C units declare (battle_camera_target_task, which
 * runs this unit, and battle_camera_create_target_task, which creates the camera): the camera's work-block
 * pointer follows `u8 pad[0x6C]` (host +0x70), an actor body's data pointer follows
 * `u8 pad[0x4C]` (host +0x50); the work block and the actor data are scalars at their
 * retail offsets. `pad_record_table` is the host table of pad-record pointers
 * (config/retail_data.json); the pad records and the 0x24-byte input records
 * `lbl_8030A6D4` are read at their retail layout.
 * porting rules: "Assembly-owned replacement boundaries" (battle_camera_target_mode) (see
 * docs/override-changes.md); Decision 0009 (task header).
 *
 * Releases the old secondary target when battle_status_window_exists reports it, then
 * battle_selection_pair picks the target and the other actor. A target is valid when it is
 * below 12, present (battle_slot_is_able) and has none of flags 0x800, 0x4000, 0x400
 * (battle_slot_status_bits). State 0 clears the input latch and returns at once on an invalid
 * target, else battle_camera_install_body(2, 0) and state 1. State 1: invalid goes to 6; without
 * orbit mode (battle_party_left_to_act) the target eye/look-at come from battle_character_placement_points at yaw 0
 * (state 2); with it, yaw from battle_random_camera_angle, height 0, the radius twice the larger
 * battle_characters_bounding_square extent and the eye on the circle around the look-at (state 3); the
 * per-frame steps are (target - current) / 10 over 10 frames. States 2 and 3 clear
 * +0x164 and set flag 0x20000000 (+0x1EC) on every present actor without flag
 * 0x80000000 (+0xF0), step the camera while frames remain (input flag 0x100 snaps it
 * to the target), then go to 4 or 5. State 5 keeps the eye on the orbit circle and
 * turns or raises it from the C-stick and triggers (both buttons 0x40 and 0x20 latch
 * and restore the saved yaw). State 4 follows the target (battle_character_placement_points), resets the
 * actors on a target change, and turns the yaw by the C-stick or a trigger, wrapping
 * it into 0..360. State 6 returns to 1 when the target changes. The target indices
 * are stored in the work block on every path but the early state-0 return. Retail
 * reads the C-stick through the GQR5 s16 and the triggers through the GQR3 u16 fast
 * casts (psq_l), exact conversions.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static s32 fn_800125A8_valid(int target_wide)
{
    s8 target = (s8)target_wide; /* skies: narrowed on entry, as on PowerPC */
    if (target >= 12) {
        return 0;
    }
    if (battle_slot_is_able(target) == 0) {
        return 0;
    }
    if (((u32 (*)(s8, u32))battle_slot_status_bits)(target, 0x800) != 0 || ((u32 (*)(s8, u32))battle_slot_status_bits)(target, 0x4000) != 0 ||
        ((u32 (*)(s8, u32))battle_slot_status_bits)(target, 0x400) != 0) {
        return 0;
    }
    return 1;
}

/* Clears +0x164 and sets flag 0x20000000 on every present actor without 0x80000000. */
static void fn_800125A8_reset_actors(void)
{
    s8 i;

    for (i = 0; i < 14; i++) {
        SkiesTask *actor = ((SkiesTask * *)&battle_character_tasks)[i];

        if (actor != 0) {
            Fn800125A8ActorData *data = ((Fn800125A8ActorBody *)actor->slots[0])->data_4C;

            if ((data->flags_F0 & 0x80000000u) == 0) {
                data->value_164 = 0.0f;
                data->flags_1EC |= 0x20000000u;
            }
        }
    }
}

/*
 * battle_camera_target_mode: the battle's pad-controlled target camera (select, fly-in, orbit).
 *
 * Game: the camera that flies in to the selected target at the command menu and lets the
 *   player turn it with the C-stick and triggers; holding A (input flag 0x100) snaps the
 *   fly-in to its end.
 * In: object, the battle camera task (camera data in slot 0, work block at its host
 *   +0x70); reads the pad records (pad_record_table), input records lbl_8030A6D4, orbit mode
 *   battle_party_left_to_act and the battle actors.
 * Out: nothing.
 * Side effects: writes the camera's eye and look-at steps and the target indices in the
 *   work block; clears +0x164 and sets flag 0x20000000 (+0x1EC) on present actors;
 *   draws one random orbit yaw (battle_random_camera_angle, the battle RNG) when orbit mode is on.
 * Confirmed: read from code and the C reference; in a run of the
 *   Antonio battle the port's intro ran 3 frames late and this camera missed the A held at
 *   28588 and did not snap (docs/lessons/boss-intro-load-lag.md, PR #46).
 */
void battle_camera_target_mode(void *object)
{
    Fn800125A8Camera *camera = ((SkiesTask *)object)->slots[0];
    Fn800125A8Work *work = camera->work_6C;
    PadRecord *pad = pad_record_table[0];
    Vec3f bounds;
    Vec3f scratch;
    f32 input = 0.0f;
    f32 lo;
    f32 hi;
    f32 radius;
    f32 step;
    f32 turn;
    s16 target;
    s16 other;
    s32 handled;

    if (battle_status_window_exists(work->other_04) == 1) {
        battle_status_window_clear_activity(work->other_04);
    }
    battle_selection_pair(&target, &other);

    switch (work->state_30) {
    case 0:
        lbl_80346AB4 = 0;
        battle_status_window_reset_forward();
        if (!fn_800125A8_valid((s8)target)) {
            return;
        }
        ((void (*)(u8, void *))battle_camera_install_body)(2, 0);
        /* fall through */
    case 1:
        if (!fn_800125A8_valid((s8)target)) {
            work->state_30 = 6;
            break;
        }
        if (battle_party_left_to_act != 0) {
            battle_random_camera_angle(&work->yaw_08);
            work->height_10 = 0.0f;
            battle_camera_saved_yaw = work->yaw_08;
            battle_characters_bounding_square(&bounds, &lo, &hi, 0);
            work->radius_0C = lo > hi ? lo : hi;
            work->radius_0C = 2.0f * work->radius_0C;
            bounds.y = 0.0f;
            battle_vector_copy(&bounds, &camera->target_look_50);
            radius = work->radius_0C;
            vector_z_rotate_by_mode(&camera->target_eye_44, 0, 0.0f, work->yaw_08, radius);
            camera->target_eye_44.x = camera->target_eye_44.x + camera->target_look_50.x;
            camera->target_eye_44.z = camera->target_eye_44.z + camera->target_look_50.z;
            camera->target_eye_44.y = radius;
            direction_angles_from_a_to_b(&scratch, &camera->target_look_50, &camera->target_eye_44);
            camera->target_eye_44.y = camera->target_eye_44.y + work->height_10;
            work->state_30 = 3;
        } else {
            work->yaw_08 = 0.0f;
            ((s32 (*)(s8, Vec3f *, Vec3f *, f32))battle_character_placement_points)((s8)target, &camera->target_eye_44, &camera->target_look_50, work->yaw_08);
            work->state_30 = 2;
        }
        battle_vector_subtract(&camera->eye_20, &camera->target_eye_44, &work->eye_step_14);
        battle_vector_subtract(&camera->look_38, &camera->target_look_50, &work->look_step_20);
        work->eye_step_14.x = work->eye_step_14.x / 10.0f;
        work->eye_step_14.y = work->eye_step_14.y / 10.0f;
        work->eye_step_14.z = work->eye_step_14.z / 10.0f;
        work->look_step_20.x = work->look_step_20.x / 10.0f;
        work->look_step_20.y = work->look_step_20.y / 10.0f;
        work->look_step_20.z = work->look_step_20.z / 10.0f;
        work->frames_2C = 10;
        /* fall through */
    case 2:
    case 3:
        fn_800125A8_reset_actors();
        if (work->frames_2C != 0) {
            battle_vector_add(&work->eye_step_14, &camera->eye_20);
            battle_vector_add(&work->look_step_20, &camera->look_38);
            direction_angles_from_a_to_b(&camera->orientation_2C, &camera->look_38, &camera->eye_20);
            work->frames_2C = (s16)(work->frames_2C - 1);
            if ((lbl_8030A6D4[(active_pad_index * 0x24 + 0x08) / 4] & 0x100) != 0) {
                battle_vector_copy(&camera->target_look_50, &camera->look_38);
                battle_vector_copy(&camera->target_eye_44, &camera->eye_20);
                direction_angles_from_a_to_b(&camera->orientation_2C, &camera->look_38, &camera->eye_20);
                work->frames_2C = 0;
            }
            break;
        }
        if (work->state_30 == 3) {
            work->state_30 = 5;
        } else if (work->state_30 == 2) {
            work->state_30 = 4;
        }
        /* fall through */
    case 4:
    case 5:
        if (work->state_30 == 5) {
            radius = work->radius_0C;
            vector_z_rotate_by_mode(&camera->eye_20, 0, 0.0f, work->yaw_08, radius);
            camera->eye_20.x = camera->eye_20.x + camera->look_38.x;
            camera->eye_20.z = camera->eye_20.z + camera->look_38.z;
            camera->eye_20.y = radius;
            direction_angles_from_a_to_b(&camera->orientation_2C, &camera->look_38, &camera->eye_20);
            if (battle_party_left_to_act == 0) {
                work->yaw_08 = 0.0f;
                work->state_30 = 4;
            }
            battle_status_window_set_step_gated((s8)other, 2);
            battle_status_window_show_or_hide_gated((s8)other, 1);

            if (lbl_80346AB4 != 0) {
                if (pad->trigger_left == 0 && pad->trigger_right == 0) {
                    lbl_80346AB4 = 0;
                }
            } else if ((pad->held & 0x40) != 0 && (pad->held & 0x20) != 0) {
                work->yaw_08 = battle_camera_saved_yaw;
                work->height_10 = 0.0f;
                lbl_80346AB4 = 1;
            } else {
                handled = 0;
                if (pad->substick_x != 0) {
                    handled = 1;
                    work->yaw_08 = __builtin_fmaf(-5.0f, (f32)pad->substick_x / 44.0f,
                                                  work->yaw_08);
                }
                if (pad->substick_y != 0) {
                    step = 5.0f * ((f32)pad->substick_y / 44.0f);
                    if ((f32)(s32)pad->substick_y < 0.0f) {
                        work->height_10 = work->height_10 + step;
                        if (work->height_10 + camera->eye_20.y < 20.0f) {
                            work->height_10 = work->height_10 - step;
                        }
                    } else if (work->height_10 < 20.0f) {
                        work->height_10 = work->height_10 + step;
                    }
                    handled = 1;
                }
                if (handled == 0) {
                    if ((pad->held & 0x400) != 0) {
                        if (pad->trigger_left != 0) {
                            step = 5.0f * ((f32)pad->trigger_left / 150.0f);
                            if (work->height_10 < 20.0f) {
                                work->height_10 = work->height_10 + step;
                            }
                        } else if (pad->trigger_right != 0) {
                            step = -5.0f * ((f32)pad->trigger_right / 150.0f);
                            work->height_10 = work->height_10 + step;
                            if (work->height_10 + camera->eye_20.y < 20.0f) {
                                work->height_10 = work->height_10 - step;
                            }
                        }
                    } else {
                        turn = 0.0f;
                        if (pad->trigger_left != 0) {
                            turn = 5.0f * ((f32)pad->trigger_left / 150.0f);
                        } else if (pad->trigger_right != 0) {
                            turn = -5.0f * ((f32)pad->trigger_right / 150.0f);
                        }
                        if (turn != 0.0f) {
                            work->yaw_08 = work->yaw_08 + turn;
                        }
                    }
                }
            }
            camera->eye_20.y = camera->eye_20.y + work->height_10;
            direction_angles_from_a_to_b(&camera->orientation_2C, &camera->look_38, &camera->eye_20);
            break;
        }

        ((s32 (*)(s8, Vec3f *, Vec3f *, f32))battle_character_placement_points)((s8)target, &camera->eye_20, &camera->look_38, work->yaw_08);
        direction_angles_from_a_to_b(&camera->orientation_2C, &camera->look_38, &camera->eye_20);
        if (work->target_02 != target) {
            work->yaw_08 = 0.0f;
            fn_800125A8_reset_actors();
        }
        battle_camera_proximity_speed_limit((s8)target, -1, 0);
        if (battle_party_left_to_act != 0) {
            work->state_30 = 1;
        }

        if (lbl_80346AB4 != 0) {
            if (pad->trigger_left == 0 && pad->trigger_right == 0) {
                lbl_80346AB4 = 0;
            }
        } else if ((pad->held & 0x40) != 0 && (pad->held & 0x20) != 0) {
            work->yaw_08 = 0.0f;
            lbl_80346AB4 = 1;
        } else {
            if (pad->substick_x != 0) {
                input = -1.0f * ((f32)pad->substick_x / 44.0f);
            } else if (pad->trigger_left != 0) {
                input = (f32)pad->trigger_left / 150.0f;
            } else if (pad->trigger_right != 0) {
                input = -1.0f * ((f32)pad->trigger_right / 150.0f);
            }
            work->yaw_08 = __builtin_fmaf(3.0f, input, work->yaw_08);
        }

        if (work->yaw_08 < 0.0f) {
            work->yaw_08 = 360.0f + work->yaw_08;
        }
        if (work->yaw_08 >= 360.0f) {
            work->yaw_08 = work->yaw_08 - 360.0f;
        }
        battle_member_apply_model_records((s8)target);
        break;

    case 6:
        if (work->target_02 != target) {
            work->state_30 = 1;
        }
        break;

    default:
        break;
    }

    work->target_02 = target;
    work->other_04 = other;
}

/* --- 0x80012F24: test bit 21 of an object's state flags --- */

/*
 * Departure from the decomp: the battle task keeps its battle object at slot 0, host +0x28 (task.h), where the
 * decomp reads retail +0x24, and the object keeps its state as a host pointer at
 * +0x50 (battle_object.h), where the decomp reads retail +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0009 (task header); Decision 0010.
 *
 * Returns bit 21 (0x00200000) of the state flags +0xEC of the object found by
 * battle_character_find_by_id_or_first(index); the lookup result is not null-checked.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Returns bit 21 (0x00200000) of the state flags +0xEC of the object found
   by battle_character_find_by_id_or_first(index); the lookup result is not null-checked. */
int battle_object_test_state_bit21(int index_wide) {
    signed char index = (signed char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char* first = battle_character_find_by_id_or_first(index);
    unsigned char* second = *(unsigned char**)(first + 0x28);
    unsigned char* third = *(unsigned char**)(second + 0x50);
    unsigned int flags = *(unsigned int*)(third + 0xEC);
    return (flags >> 21) & 1;
}

/* --- 0x80012F58: battle camera behaviour selection --- */

/*
 * Departure from the decomp: the
 * selected battle object is the host battle object (battle_object.h): its handle
 * word (+0x10) is a guest address in the retail model reference, a host registry
 * node (BattleResourceNode, battle_resource.h) whose resource entry table (retail
 * +0x30) is at host +0x38 and is passed to the match call battle_match_table_count as a host
 * pointer; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Picks the camera mode from the acting character's state type and subtype
 * (battle_selection_pair_resolved, battle_character_find_by_id_or_first), restarting the stage when the actor or mode changes.
 * Stage 0 resets every battle character's fade value and sets flag 0x20000000
 * (unless flag 0x80000000), enables the pair (battle_status_window_set_step_gated) and the actor's focus,
 * then waits in stage 1 for the actor's flag 0x02000000 to clear. Stage 2 starts
 * the mode's camera action (battle_camera_action_start_task, battle_status_window_show_or_hide_gated, or the actor's match records
 * for kinds 4, 5 or the type itself, battle_match_table_count); stage 3 and later copy the
 * camera's current and previous positions and context (battle_camera_globals) into the work
 * record.
 */

void battle_camera_select_behaviour(SkiesTask *owner) {
    s16 primary, secondary;
    Work *work = ((Work *)TASK_SLOT0(owner));
    State *state = work->state;
    Actor *actor;
    Data *data;
    s8 mode;
    int changed = battle_selection_pair_resolved(&primary, &secondary);
    if (primary != state->primary) {
        if ((s16)changed) state->stage = 2;
        else state->stage = 0;
    }
    actor = ((Actor * (*)(s8))battle_character_find_by_id_or_first)((s8)primary);
    data = actor->body->data;
    switch (data->type) {
    case 6: mode=0; break;
    case 4: case 8: case 9: mode=2; break;
    case 5: case 10: mode=3; break;
    case 2: case 7: case 12: mode=4; break;
    case 29: {
        u32 supported = battle_route_key_classify(29,data->subtype);
        if (supported) mode=1;
        else mode=5;
        break;
    }
    default: mode=1; break;
    }
    if (mode != state->mode) {
        switch(data->type) {
        case 30:
            switch(data->subtype) {
            case 36: case 37:
                if (state->primary != primary) state->stage=0;
                break;
            }
            break;
        case 2: case 7: case 11:
            if (state->primary != primary) state->stage=0;
            break;
        default: state->stage=0; break;
        }
    }
    switch(state->stage) {
    case 0: {
        ActorLoop actors;
        state->mode=mode;
        battle_status_window_reset_forward();
        actors.index=0;
        actors.position=&((Actor * *)&battle_character_tasks)[actors.index];
        for (; actors.index<14; actors.position++,actors.index++) {
            if (*actors.position) {
                Data *entry=(*actors.position)->body->data;
                if (!(entry->flags & 0x80000000U)) {
                    entry->value=0.0f;
                    entry->flags1EC |= 0x20000000U;
                }
            }
        }
        battle_status_window_set_step_gated((s8)primary,1);
        battle_status_window_set_step_gated((s8)secondary,1);
        if (state->primary != primary) battle_camera_action_start_task((s8)primary,1);
        state->stage=1;
    }
    /* fall through */
    case 1:
        if (!(data->flags & 0x02000000U)) state->stage=2;
        break;
    }
    mode=state->mode;
    state->primary=primary;
    state->secondary=secondary;
    switch(mode) {
    case 0: case 4:
        switch(state->stage) {
        case 2: battle_camera_action_start_task((s8)primary,0); state->stage=3; break;
        case 3:
            battle_vector_copy(&battle_camera_globals.eye,&work->current);
            battle_vector_copy(&battle_camera_globals.target,&work->previous);
            battle_vector_copy_words(battle_camera_globals.angles,work->context);
            break;
        }
        break;
    case 1:
        switch(state->stage) {
        case 2: state->stage=3; battle_status_window_show_or_hide_gated((s8)primary,0); break;
        case 3:
            battle_vector_copy(&battle_camera_globals.eye,&work->current);
            battle_vector_copy(&battle_camera_globals.target,&work->previous);
            battle_vector_copy_words(battle_camera_globals.angles,work->context);
            break;
        }
        break;
    case 2:
        switch(state->stage) {
        case 2:
            if ((s16)battle_match_table_count(((BattleResourceNode *)HOST(actor->body->action))->table_38,4,-1,42,3)==0) battle_camera_action_start_task((s8)primary,0);
            state->stage=3;
            break;
        case 3:
            battle_vector_copy(&battle_camera_globals.eye,&work->current);
            battle_vector_copy(&battle_camera_globals.target,&work->previous);
            battle_vector_copy_words(battle_camera_globals.angles,work->context);
            break;
        }
        battle_status_window_show_or_hide_gated((s8)primary,1);
        break;
    case 3:
        switch(state->stage) {
        case 2:
            if ((s16)battle_match_table_count(((BattleResourceNode *)HOST(actor->body->action))->table_38,5,-1,42,3)==0) battle_camera_action_start_task((s8)primary,0);
            state->stage=3;
            break;
        case 3:
            battle_vector_copy(&battle_camera_globals.eye,&work->current);
            battle_vector_copy(&battle_camera_globals.target,&work->previous);
            battle_vector_copy_words(battle_camera_globals.angles,work->context);
            break;
        }
        break;
    case 5:
        switch(state->stage) {
        case 2:
            if ((s16)battle_match_table_count(((BattleResourceNode *)HOST(actor->body->action))->table_38,data->type,data->subtype,46,3)) {
                state->stage=4;
                break;
            }
            state->stage=3;
            /* fall through */
        case 3:
            battle_status_window_show_or_hide_gated((s8)primary,0);
            /* fall through */
        case 4:
            battle_vector_copy(&battle_camera_globals.eye,&work->current);
            battle_vector_copy(&battle_camera_globals.target,&work->previous);
            battle_vector_copy_words(battle_camera_globals.angles,work->context);
            break;
        }
        break;
    }
}

/* --- 0x80013504: update a vector from two scalars and a delta and pass it on --- */

/*
 * battle_camera_vector_step_and_forward: update a vector from two scalars and a delta and pass it on.
 *
 * Game: calls vector_z_rotate_by_mode on the current vector and forwards the result with its context.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the vector.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_vector_step_and_forward(Vec3f *current, Vec3f *delta, void *context, f32 y,
                 f32 z) {
    ((void (*)(Vec3f *, int, f32, f32, f32))vector_z_rotate_by_mode)(current, 0, 0.0f, z, y);

    current->x += delta->x;
    current->z += delta->z;
    current->y = y;

    direction_angles_from_a_to_b(context, delta, current);
}

/* --- 0x8001359C: derive a vector and scaled largest extent, selector 1 --- */

/*
 * battle_camera_extent_selector_1: derive a vector and scaled largest extent, selector 1.
 *
 * Game: calls battle_characters_bounding_square(1), stores the larger of its two outputs scaled, and returns the
 *   helper's float.
 * In: as the decompiled source.
 * Out: the float.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
f32 battle_camera_extent_selector_1(Vec3f *destination, f32 *magnitude) {
    Vec3f vector;
    f32 second;
    f32 first;
    f32 result;

    result = battle_characters_bounding_square(&vector, &first, &second, 1);

    if (first > second) {
        *magnitude = first;
    } else {
        *magnitude = second;
    }

    *magnitude = 2.0f * *magnitude;
    vector.y = 0.0f;
    battle_vector_copy(&vector, destination);

    return result;
}

/* --- 0x8001363C: derive a vector and scaled largest extent, selector 0 --- */

/*
 * battle_camera_extent_selector_0: derive a vector and scaled largest extent, selector 0.
 *
 * Game: as battle_camera_extent_selector_1 with selector 0.
 * In: as the decompiled source.
 * Out: the float.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
f32 battle_camera_extent_selector_0(Vec3f *destination, f32 *magnitude) {
    Vec3f vector;
    f32 second;
    f32 first;
    f32 result;

    result = battle_characters_bounding_square(&vector, &first, &second, 0);

    if (first > second) {
        *magnitude = first;
    } else {
        *magnitude = second;
    }

    *magnitude = 2.0f * *magnitude;
    vector.y = 0.0f;
    battle_vector_copy(&vector, destination);

    return result;
}

/* --- 0x800136DC: per-frame handler of the battle target camera task --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout
 * (0x244 bytes, the retail camera body at +0x88): the primary and secondary camera
 * bodies (+0x40, +0x44) are guest addresses, where the decomp's view put host
 * pointers that moved every later field (flags +0x48, the view at +0x4C, +0xC0,
 * +0x110, +0x160, mode +0x19A) by 8 bytes. The camera body's work pointer stays the
 * host pointer at +0x70 that battle_camera_create_target_task (sized for it) and battle_camera_target_mode use.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Runs the battle target camera (the secondary camera body created by battle_camera_create_target_task):
 * reacts to the camera globals' flags (+0x48), dispatches the camera modes
 * (battle_camera_target_mode, battle_camera_select_behaviour, battle_camera_idle_drift, battle_camera_overview, battle_camera_overview_mode and others),
 * clears the actors' fade and sets their flag 0x20000000 (+0x1EC) as the modes
 * need, and copies the camera globals' current view (+0x4C, +0x58, +0x64) into the
 * body when no primary body runs.
 */

void battle_camera_target_task(Object800121D8 *object)
{
    ActorLoop800121D8 actors;
    Inner800121D8 *inner = object->inner_24;
    State800121D8 *state = inner->state_6C;

    switch (object->lifecycle_19) {
    case 0: {
        s8 i;
        object->lifecycle_19 = 1;
        for (i = 0; i < 4; i++) {
            ((FlagRecord800136DC *)&lbl_8030A6D4)[i].flags_20 &= 0x7FFFFFFFU;
            if (i == 2) {
                ((FlagRecord800136DC *)&lbl_8030A6D4)[i].flags_20 |= 0x80000000U;
            }
        }
        break;
    }
    case 1: {
        s8 requested;

        if (battle_camera_globals.flags & 0x10000000U) {
            state->mode_00 = 11;
            battle_camera_globals.flags &= 0xEFFFFFFFU;
            battle_camera_globals.flags |= 0x08000000U;
        } else {
            if (lbl_80347394 != 0) {
                requested = -1;
            } else {
                switch ((*(u32 *)&current_battle_phase)) {
                case 1: requested = 1; break;
                case 4: requested = 2; break;
                case 7: requested = 5; break;
                case 8: requested = 4; break;
                case 5: requested = 7; break;
                case 3: requested = 8; break;
                case 6: requested = 9; break;
                default: requested = -1; break;
                }
            }
            state->mode_00 = requested;
        }

        if (battle_camera_globals.flags & 0x20000000U) {
            state->mode_00 = 10;
        }

        if (state->previous_mode_01 != state->mode_00) {
            ((void (*)(s8, s8))battle_mode_history_and_colours)(state->mode_00, 1);
            state->previous_mode_01 = state->mode_00;
            state->substate_30 = 0;
        }

        switch (state->mode_00) {
        case 11:
            battle_camera_setup_sequence_step(object);
            break;
        case 10:
            {
            Vec3f *working;
            Vec3f *previous_again;
            Inner800121D8 *case_inner;
            case_inner = object->inner_24;
            state = case_inner->state_6C;
            switch (state->substate_30) {
            case 0: {
                Vec3f vector;
                f32 second;
                f32 first;
                f32 height;
                working = &case_inner->previous_38;
                battle_characters_bounding_square(&vector, &first, &second, 0);
                if (first > second) {
                    state->distance_0C = first;
                } else {
                    state->distance_0C = second;
                }
                state->distance_0C = 2.0f * state->distance_0C;
                vector.y = 0.0f;
                battle_vector_copy(&vector, working);
                battle_random_camera_angle(&state->height_08);
                height = state->distance_0C;
                {
                    working = &case_inner->current_20;
                    previous_again = &case_inner->previous_38;
                    vector_z_rotate_by_mode(working, 0, 0.0f,
                                state->height_08, height);
                    working->x += previous_again->x;
                    working->z += previous_again->z;
                    working->y = height;
                    direction_angles_from_a_to_b(&case_inner->context_2C, previous_again,
                                working);
                }
                battle_camera_install_body(2, 0);
                state->substate_30 = 1;
                break;
            }
            case 1:
                battle_camera_proximity_speed_limit(-1, -1, 0);
                break;
            }
            {
                f32 saved_distance = state->distance_0C;
                f32 saved_height = state->height_08;
                BattleCameraGlobals *globals = &battle_camera_globals;
                globals->body.id_112 = 11;
                globals->body.value_88 = saved_distance;
                battle_vector_copy(&case_inner->previous_38, &globals->body.vector_38);
                globals->body.value_D8 = saved_height;
            }
            }
            break;
        case 1:
            battle_camera_target_mode(object);
            break;
        case 8:
            state->selected_02 = -1;
            battle_status_window_reset_forward();
            battle_camera_overview(object);
            {
                actors.index = 0;
                actors.position = &battle_character_tasks[actors.index];
                for (; actors.index < 14;
                     actors.position++, actors.index++) {
                    SkiesTask *actor = *actors.position;
                    if (actor != 0) {
                        ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(actor))->data_4C;
                        if (!(data->flags_F0 & 0x80000000U)) {
                            data->value_164 = 0.0f;
                            data->flags_1EC |= 0x20000000U;
                        }
                    }
                }
            }
            battle_camera_proximity_speed_limit(-1, -1, 0);
            break;
        case 7:
            if (!(battle_camera_globals.flags & 0x08000000U)) {
                battle_vector_copy(&battle_camera_globals.eye, &inner->current_20);
                battle_vector_copy(&battle_camera_globals.target, &inner->previous_38);
                battle_vector_copy_words(battle_camera_globals.angles, (u32 *)&inner->context_2C);
            }
            {
                actors.index = 0;
                actors.position = &battle_character_tasks[actors.index];
                for (; actors.index < 14;
                     actors.position++, actors.index++) {
                    SkiesTask *actor = *actors.position;
                    if (actor != 0) {
                        ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(actor))->data_4C;
                        if (!(data->flags_F0 & 0x80000000U)) {
                            data->value_164 = 0.0f;
                            data->flags_1EC |= 0x20000000U;
                        }
                    }
                }
            }
            battle_camera_proximity_speed_limit(-1, -1, 1);
            battle_slots_refresh_unless_suppressed();
            break;
        case 2:
            battle_camera_select_behaviour(object);
            if (battle_camera_globals.primary == 0) {
                battle_camera_proximity_speed_limit(-1, -1, 0);
            }
            break;
        case 5:
            battle_status_window_reset_forward();
            state = object->inner_24->state_6C;
            switch (state->substate_30) {
            case 0:
                if (battle_mld_all_released() == 0) {
                    break;
                }
                state->substate_30 = 1;
                /* fall through */
            case 1:
                state->index_2E = battle_character_pick_random_by_class(1);
                battle_resources_finish_cleanup();
                battle_party_start_turn_poses(state->index_2E);
                state->substate_30 = 2;
                {
                    actors.index = 0;
                    actors.position = &battle_character_tasks[actors.index];
                    for (; actors.index < 14;
                         actors.position++, actors.index++) {
                        SkiesTask *actor = *actors.position;
                        if (actor != 0) {
                            ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(actor))->data_4C;
                            data->value_164 = 0.0f;
                            data->flags_1EC |= 0x20000000U;
                        }
                    }
                }
                /* fall through */
            case 2:
                battle_camera_proximity_speed_limit(state->index_2E, -1, 1);
                break;
            }
            battle_vector_copy(&battle_camera_globals.eye, &inner->current_20);
            battle_vector_copy(&battle_camera_globals.target, &inner->previous_38);
            battle_vector_copy_words(battle_camera_globals.angles, (u32 *)&inner->context_2C);
            break;
        case 4:
            state = object->inner_24->state_6C;
            switch (state->substate_30) {
            case 0:
                battle_status_window_reset_forward();
                state->substate_30 = 1;
                /* fall through */
            case 1:
                break;
            }
            battle_camera_proximity_speed_limit(-1, -1, 0);
            break;
        case 9:
            battle_camera_overview_mode(object);
            break;
        default:
            switch (battle_mode_state) {
            case 5:
                battle_vector_copy(&battle_camera_globals.eye, &inner->current_20);
                battle_vector_copy(&battle_camera_globals.target, &inner->previous_38);
                battle_vector_copy_words(battle_camera_globals.angles, (u32 *)&inner->context_2C);
                battle_camera_proximity_speed_limit(-1, -1, 0);
                battle_status_window_reset_forward();
                break;
            default:
                battle_camera_idle_drift(object);
                break;
            }
            break;
        }

        if (inner->flags_68 & 0x20000000U) {
            object->lifecycle_19 = 2;
        }
        break;
    }
    case 2:
        arena_free_list0_clone(state);
        object->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80013D58: record a mode in the ten-slot history, or pick its display colours --- */

/*
 * battle_mode_history_and_colours: record a mode in the ten-slot history, or pick its display colours.
 *
 * Game: the update path stores mode, flags and actor, shifting out the oldest; a mode-7 entry can
 *   inherit flags from a preceding mode 8. The other path cleans the stored modes and selects the
 *   colours.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the history.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_mode_history_and_colours(int mode_wide, int update_wide)
{ s8 mode = (s8)mode_wide; s8 update = (s8)update_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i, slot;
    if (update != 0)
    {
        for (i = 0; i < 10; ++i)
        {
            if (battle_camera_globals.modes[i] == 0)
            {
                slot = i;
                break;
            }
        }
        if (i == 10)
        {
            for (i = 0; i < 9; ++i)
            {
                battle_camera_globals.modes[i] = battle_camera_globals.modes[i + 1];
                battle_camera_globals.saved_flags[i] = battle_camera_globals.saved_flags[i + 1];
                battle_camera_globals.actors[i] = battle_camera_globals.actors[i + 1];
            }
            slot = i;
        }
        battle_camera_globals.modes[slot] = mode;
        battle_camera_globals.saved_flags[slot] = battle_camera_globals.flags;
        battle_camera_globals.actors[slot] = acting_battle_slot;
        if (slot != 0 && mode == 7)
        {
            if (((int (*)(int))battle_slot_is_able)(battle_camera_globals.actors[slot]) == 0 ||
                battle_character_exists(battle_camera_globals.actors[slot]) == 0)
            {
                if (battle_camera_globals.modes[slot - 1] == 8 &&
                    (battle_camera_globals.saved_flags[slot - 1] & 0x08000000U))
                {
                    battle_camera_globals.flags |= 0x08000000U;
                    battle_camera_globals.saved_flags[slot] |= 0x04000000U;
                }
            }
        }
    }
    else
    {
        debug_text_set_glyph_size(8);
        for (i = 0; i < 10; ++i)
        {
            if (battle_camera_globals.modes[i] > 11 || battle_camera_globals.modes[i] < 0)
                battle_camera_globals.modes[i] = 12;
            switch (battle_camera_globals.modes[i])
            {
            case 11:
                debug_text_set_colour(0x8080FFFF);
                break;
            default:
                if (battle_camera_globals.saved_flags[i] & 0x04000000U)
                    debug_text_set_colour(0xFF80FFFF);
                else
                    debug_text_set_colour(0xFFFFFFFF);
                break;
            }
        }
    }
}

/* --- 0x80013FD0: battle camera: drifting idle motion --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the word at +0x190 is a 32-bit guest address (guest.h); the decomp reads it as an
 * 8-byte pointer, which on the host would also take in the first input word at +0x194.
 * It is only tested against 0. The camera data keeps the views the decomp declares (the
 * work block after `pad[0x6C]` at host +0x70, as battle_camera_create_target_task creates it).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0010.
 *
 * Picks the motion (rotate or rise, by the selector or at random) with a step chosen by
 * the +0x190 word, then rotates the eye around the look-at, lowers it, or rises in
 * counted steps; mode 7 copies the global fallback vectors and context. Publishes the
 * vectors (direction_angles_from_a_to_b) and finishes the frame (battle_status_window_reset_forward).
 */

void battle_camera_idle_drift(SkiesTask *object) {
    Fn80013FD0Inner *inner = ((Fn80013FD0Inner *)TASK_SLOT0(object));
    Fn80013FD0State *state = inner->state_6c;

    if (state->mode_30 != 0) {
        if ((battle_camera_globals.flags & 0x80000000U) != 0) {
            battle_camera_globals.flags &= ~0x80000000U;
            state->mode_30 = 6;
        }
        if ((battle_camera_globals.flags & 0x40000000U) != 0) {
            state->mode_30 = 7;
        }
    }

    switch (state->mode_30) {
    case 0:
        switch (battle_stage_state.stage_number) {
        default:
            if ((game_rand() % 2) != 0) {
                state->mode_30 = 1;
            } else {
                state->mode_30 = 3;
            }
            break;
        case 1:
        case 3:
            state->mode_30 = 1;
            break;
        case 2:
            state->mode_30 = 3;
            break;
        }

        if (battle_state.field_190 != 0) {
            state->step_0c = 1.25f;
        } else {
            state->step_0c = 1.0f;
        }
        break;

    case 1:
        ((void (*)(Vec3f *, int, f32, f32, f32))vector_z_rotate_by_mode)(&inner->vector_20, 0, 0.1f,
                    state->value_08, 110.0f);
        inner->vector_20.y = 80.0f;
        inner->vector_38.x = 0.0f;
        inner->vector_38.y = 60.0f + inner->vector_20.y;
        inner->vector_38.z = 0.0f;
        state->mode_30 = 2;
        state->flags_34 = 0;
        if ((game_rand() % 2) != 0) {
            state->flags_34 |= 1;
        }
        break;

    case 2:
        if ((state->flags_34 & 1) != 0) {
            state->value_08 = 1.5f * state->step_0c +
                              state->value_08;
        } else {
            state->value_08 -= 1.5f * state->step_0c;
        }
        ((void (*)(Vec3f *, int, f32, f32, f32))vector_z_rotate_by_mode)(&inner->vector_20, 0, 0.1f,
                    state->value_08, 110.0f);
        inner->vector_20.y = 80.0f;
        inner->vector_38.y -= state->step_0c;
        if (inner->vector_38.y < 0.0f) {
            inner->vector_38.y = 0.0f;
        }
        break;

    case 3: {
        state->count_2c = 0;
        ((void (*)(Vec3f *, int, f32, f32, f32))vector_z_rotate_by_mode)(&inner->vector_20, 0, 0.1f,
                    state->value_08, (f32)state->count_2c);
        inner->vector_20.y = 80.0f;
        memset(&inner->vector_38, 0, 0xc);
        state->mode_30 = 4;
        state->flags_34 = 0;
        if ((game_rand() % 2) != 0) {
            state->flags_34 |= 1;
        }
        break;
    }

    case 4: {
        if ((state->flags_34 & 1) != 0) {
            state->value_08 = 1.5f * state->step_0c +
                              state->value_08;
        } else {
            state->value_08 -= 1.5f * state->step_0c;
        }
        ((void (*)(Vec3f *, int, f32, f32, f32))vector_z_rotate_by_mode)(&inner->vector_20, 0, 0.1f,
                    state->value_08,
                    (f32)state->count_2c * state->step_0c);
        inner->vector_20.y = 80.0f;
        state->count_2c = state->count_2c + 1;
        if ((f32)state->count_2c * state->step_0c > 110.0f) {
            state->count_2c = state->count_2c - 1;
        }
        break;
    }

    case 7:
        battle_vector_copy(&battle_camera_globals.eye,
                    &inner->vector_20);
        battle_vector_copy(&battle_camera_globals.target,
                    &inner->vector_38);
        battle_vector_copy_words((u32 *)battle_camera_globals.angles,
                    inner->context_2c);
        break;
    }

    direction_angles_from_a_to_b(inner->context_2c, &inner->vector_38,
                &inner->vector_20);
    battle_status_window_reset_forward();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800143A0: advance a two-state camera setup sequence --- */

/*
 * battle_camera_setup_sequence_step: advance a two-state camera setup sequence.
 *
 * Game: state 0 initialises the vector state; states 0 and 1 issue the shared follow-up action.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_setup_sequence_step(SkiesTask *object) {
    Fn800143A0Inner *inner = ((Fn800143A0Inner *)TASK_SLOT0(object));
    Fn800143A0State *state = inner->state_6C;

    switch (state->state_30) {
    case 0: {
        void *source;
        int index = battle_selector_next_usable();

        if (index < 0) {
            index = 0;
        }

        ((void (*)(int, int))battle_camera_install_body)(2, 0);
        source = battle_character_find_by_id_or_first((s8)index);
        battle_status_window_reset_forward();
        battle_actor_stop((s16)index, 1);
        battle_camera_capture_current_and_previous(&inner->current_20, &inner->previous_38, source,
                    0.0f);
        direction_angles_from_a_to_b(&inner->context_2C, &inner->previous_38,
                    &inner->current_20);
        state->state_30 = 1;
    }
    case 1:
        battle_camera_proximity_speed_limit(-1, -1, 0);
        break;
    }
}

/* --- 0x80014474: overview camera --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout (0x244
 * bytes, the retail camera body at +0x88): the primary and secondary camera bodies
 * (+0x40, +0x44) are guest addresses, where the decomp's view put host pointers
 * that moved every later field (flags +0x48, the view at +0x4C, +0xC0, +0x110,
 * +0x160, mode +0x19A) by 8 bytes. The camera body's work pointer stays the host
 * pointer at +0x70 that battle_camera_create_target_task (sized for it) and battle_camera_target_mode use.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Builds an overview around the actors (battle_characters_bounding_square), restoring the saved height
 * for the same view (camera globals +0x19A modes 10/11), steps through its sequence
 * (battle_actor_mask_set_low, battle_status_window_reset_forward, battle_members_copy_colours, the model loader battle_resources_ready), keeps the
 * actors faded (+0x164 cleared, flag 0x20000000 of +0x1EC), and places the camera
 * on the orbit (vector_z_rotate_by_mode), publishing the view to the camera globals (+0xC0,
 * +0x110, +0x160).
 */

/*
 * battle_camera_overview: the battle camera's overview mode (a fixed orbit around the actors).
 *
 * Game: the wide camera that frames all the actors between actions; it keeps the actors
 *   faded and its height from the last overview of the same view.
 * In: object, the camera task (state block via +0x24 -> +0x6C); reads the camera globals
 *   battle_camera_globals (flags +0x48, saved target +0xC0, distance +0x110, height +0x160, mode
 *   +0x19A) and the actors battle_character_tasks.
 * Out: nothing.
 * Side effects: when the saved view (mode 10 or 11, same target and distance) does not
 *   match, draws a random height from the battle RNG (battle_random_camera_angle); writes mode 11, the
 *   distance, target and height back to the camera globals; sets flag 0x20000000 (+0x1EC)
 *   and clears +0x164 on each actor.
 * Confirmed: Dolphin vs port RNG logs on Alfonso's ship: the port's extra height roll here
 *   (call #163) was the first difference, caused upstream by battle_reaction_mode_pick
 *   (docs/lessons/battle-rng-divergence.md).
 */
void battle_camera_overview(Object800121D8 *object) {
    Inner800121D8 *inner = object->inner_24;
    State800121D8 *state = inner->state_6C;
    ActorLoop800121D8 actors;
    f32 distance;
    f32 height;

    switch (state->substate_30) {
    case 0: {
        Vec3f vector;
        f32 second, first;
        if (battle_camera_globals.flags & 0x08000000) {
            battle_camera_globals.flags &= ~0x08000000;
            state->substate_30 = 2;
            break;
        }
        if (battle_resources_ready() != 0) {
            battle_characters_bounding_square(&vector, &first, &second, 0);
            if (first > second) state->distance_0C = first;
            else state->distance_0C = second;
            state->distance_0C = 2.0f * state->distance_0C;
            vector.y = 0.0f;
            battle_vector_copy(&vector, &inner->previous_38);
            if (!RestoreCameraHeight(state->distance_0C, &inner->previous_38, &state->height_08))
                battle_random_camera_angle(&state->height_08);
            distance = state->distance_0C;
            vector_z_rotate_by_mode(&inner->current_20, 0, 0.0f, state->height_08, distance);
            inner->current_20.x += inner->previous_38.x;
            inner->current_20.z += inner->previous_38.z;
            inner->current_20.y = distance;
            direction_angles_from_a_to_b(&inner->context_2C, &inner->previous_38, &inner->current_20);
            battle_camera_install_body(2, 0);
            state->substate_30 = 1;
        } else {
            battle_vector_copy(&battle_camera_globals.eye, &inner->current_20);
            battle_vector_copy(&battle_camera_globals.target, &inner->previous_38);
            battle_vector_copy_words(battle_camera_globals.angles, &inner->context_2C);
            break;
        }
    }
    /* fall through */
    case 1:
        actors.index = 0;
        actors.position = &battle_character_tasks[actors.index];
        for (; actors.index < 14; actors.position++, actors.index++) {
            if (*actors.position) {
                ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(*actors.position))->data_4C;
                data->value_164 = 0.0f;
                data->flags_1EC |= 0x20000000U;
            }
        }
        battle_camera_proximity_speed_limit(-1, -1, 0);
        distance = state->distance_0C;
        height = state->height_08;
        battle_camera_globals.body.id_112 = 11;
        battle_camera_globals.body.value_88 = distance;
        battle_vector_copy(&inner->previous_38, &battle_camera_globals.body.vector_38);
        battle_camera_globals.body.value_D8 = height;
        break;
    case 2:
        actors.index = 0;
        actors.position = &battle_character_tasks[actors.index];
        for (; actors.index < 14; actors.position++, actors.index++) {
            if (*actors.position) {
                ActorData800121D8 *data = ((ActorBody800121D8 *)TASK_SLOT0(*actors.position))->data_4C;
                data->value_164 = 0.0f;
                data->flags_1EC |= 0x20000000U;
            }
        }
        battle_camera_proximity_speed_limit(-1, -1, 0);
        break;
    }
}

/* --- 0x80014784: create the battle target camera task --- */

/*
 * Departure from the decomp: the camera body it allocates (installed as the secondary camera body, run by
 * battle_camera_target_task) holds its work record as a host pointer after `u8 pad[0x6C]`, at
 * host +0x70, as battle_camera_target_task, battle_camera_overview, battle_camera_overview_mode and battle_camera_target_mode read it; the
 * decomp allocated and cleared 0x70 retail bytes, which that pointer overran. The
 * body is allocated and cleared at sizeof(Fn80014784Payload) (0x78). Its first 0x6C
 * bytes keep the retail camera-body layout (battle_camera_apply_body copies them from the
 * primary body).
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0009 (task header); Decision 0010.
 *
 * Without a main battle task, starts a battle_camera_target_task task whose payload is a zeroed
 * camera body with a zeroed 0x38-byte work record, and installs the body as the
 * secondary camera (battle_camera_install_body selector 0).
 */

void battle_camera_create_target_task(void)
{
    if (lbl_80347394 == 0) {
        Fn80014784Node *node = task_set_task(task_layer4, battle_camera_target_task);

        if (node != 0) {
            node->payload_24 = arena_allocate_tracked(sizeof(Fn80014784Payload));
            memset(node->payload_24, 0, sizeof(Fn80014784Payload));
            arena_allocate_filled(&node->payload_24->field_6C, 0x38, 0);
            battle_camera_install_body(0, node->payload_24);
        }
    }
}

/* --- 0x80014808: build the camera view with the shake offsets --- */

/*
 * battle_camera_apply_view_with_shake: applies a battle camera body to the view.
 *
 * Game: every battle camera (the overview, the target and orbit cameras, the action
 *   cameras) ends here once a frame through battle_camera_apply_body: the body's eye (+0x20) and
 *   look-at (+0x38) are published in the camera globals (+0x4C, +0x58), the shake offset
 *   (+0x70) moves the eye and its two angles (+0x7C, +0x80) tilt the turn (+0x2C..+0x34),
 *   and the view is rebuilt from the eye and the turn (camera_reset_view_from_eye), its matrix
 *   copied to `matrix` and the lights moved into view space. The shake is used up.
 * In: camera, the body; matrix, where the view matrix goes.
 * Out: nothing.
 * Side effects: the body's position (+0x00), direction (+0x0C) and angle (+0x18), the
 *   camera globals' published eye, look-at and angles, the current view, the lights.
 * Confirmed: read from code (2026-11-16) for the live battles prototype and seen in its Mac
 *   runs: its follow camera replaces the eye and look-at here (skies_live_battle_camera,
 *   which leaves them alone without --live-battles); the turn from an eye and a look-at is
 *   direction_angles_from_a_to_b's, as the overview camera makes it (battle_camera_overview_mode).
 */
void battle_camera_apply_view_with_shake(Fn80014808Camera *camera, void *matrix)
{
    Vec3f axes[2];
    Vec3f eye;
    Vec3f look;
    s32 rotation[3];

    battle_vector_copy(&camera->eye_20, &eye);
    battle_vector_copy(&camera->target_38, &look);
    rotation[0] = camera->yaw_2C;
    rotation[1] = camera->pitch_30;
    rotation[2] = camera->roll_34;
    /* skies: --live-battles' follow camera may place the eye (src/features/live_battle). */
    if (skies_live_battle_camera(&eye.x, &look.x) != 0) {
        direction_angles_from_a_to_b((Angles *)rotation, (const Vec3f_80011694 *)&look, (const Vec3f_80011694 *)&eye);
        rotation[2] = 0;
    }
    eye.x += battle_camera_globals.shake_offset.x;
    eye.y += battle_camera_globals.shake_offset.y;
    eye.z += battle_camera_globals.shake_offset.z;
    battle_vector_copy(&eye, &battle_camera_globals.eye);
    battle_vector_copy(&look, &battle_camera_globals.target);
    rotation[0] -= (s32)(lbl_80348238 * battle_camera_globals.yaw);
    rotation[1] -= (s32)(lbl_80348238 * battle_camera_globals.pitch);
    battle_vector_copy_words(rotation, battle_camera_globals.angles);
    camera->position_00.x = eye.x;
    camera->position_00.y = eye.y;
    camera->position_00.z = eye.z;
    rotation_turn_fixed_vector(&camera->direction_0C, rotation);
    rotation_turn_fixed_pair(&axes[0], &axes[1], rotation);
    camera->angle_18 = camera_negated_angle_between(&axes[0], &axes[1]);
    camera->direction_0C.x = -camera->direction_0C.x;
    camera->direction_0C.y = -camera->direction_0C.y;
    camera->direction_0C.z = -camera->direction_0C.z;
    camera_reset_view_from_eye(camera);
    render_matrix_copy_current_out(matrix);
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    memset(&battle_camera_globals.shake_offset, 0, 0xC);
    memset(&battle_camera_globals.yaw, 0, 0xC);
}

/* --- 0x800149AC: apply the active battle camera body --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout (0x244 bytes: the
 * camera body copy at +0x88 is the retail 0x17C body battle_camera_action_glide_to_target, battle_camera_action_swing_around_point and
 * battle_camera_action_orbit_resume write): the primary and secondary camera bodies (+0x40, +0x44) are
 * guest addresses, where the decomp's view put host pointers that moved every later
 * field by 8 bytes.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Applies the primary camera body (battle_camera_apply_view_with_shake), copying its first 0x6C bytes into
 * the secondary body when it has flag 0x04000000; without a primary applies the
 * secondary one.
 */

void battle_camera_apply_body(void)
{
    BattleCameraGlobals *globals = &battle_camera_globals;

    if (globals->primary != 0) {
        battle_camera_apply_view_with_shake((Fn800149ACObject *)HOST(globals->primary), globals);
        if (((Fn800149ACObject *)HOST(globals->primary))->flags_68 & 0x04000000) {
            if (battle_camera_globals.secondary != 0) {
                *(Fn800149ACObject *)HOST(battle_camera_globals.secondary) = *(Fn800149ACObject *)HOST(globals->primary);
            }
        }
    } else if (globals->secondary != 0) {
        battle_camera_apply_view_with_shake((Fn800149ACObject *)HOST(globals->secondary), globals);
    }
}

/* --- 0x80014A54: release a battle camera body from its camera slot --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout
 * (0x244 bytes: the camera body copy at +0x88 is the retail 0x17C body battle_camera_action_glide_to_target,
 * battle_camera_action_swing_around_point and battle_camera_action_orbit_resume write): the primary and secondary camera bodies
 * (+0x40, +0x44) are guest addresses, where the decomp's view put host pointers
 * that moved every later field by 8 bytes.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Clears the secondary (selector 0) or primary (selector 1) camera slot when it
 * holds `object` and returns 1; else returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_camera_release_body(int selector_wide, void *object)
{
    u8 selector = (u8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 0;

    switch (selector) {
    case 0:
        if (battle_camera_globals.secondary == GUEST(object)) {
            battle_camera_globals.secondary = 0;
            result = 1;
        }
        break;
    case 1:
        if (battle_camera_globals.primary == GUEST(object)) {
            battle_camera_globals.primary = 0;
            result = 1;
        }
        break;
    }

    return result;
}

/* --- 0x80014AB8: install a battle camera body in a camera slot --- */

/*
 * Departure from the decomp: the battle camera globals battle_camera_globals keep their retail layout (0x244
 * bytes: the camera body copy at +0x88 is the retail 0x17C body battle_camera_action_glide_to_target,
 * battle_camera_action_swing_around_point and battle_camera_action_orbit_resume write): the primary and secondary camera bodies
 * (+0x40, +0x44) are guest addresses, where the decomp's view put host pointers
 * that moved every later field by 8 bytes.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Prepares the body (render_camera_set_defaults). Selector 0 replaces the secondary body, 1 the
 * primary one (clearing the published body copy at +0x88), 2 only ends the current
 * primary; a replaced body gets flag 0x20000000 (+0x68), which ends its task.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_camera_install_body(int selector_wide, Fn800149ACObject *object)
{
    u8 selector = (u8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0) {
        render_camera_set_defaults(object);
    }

    switch (selector) {
    case 0:
        if (battle_camera_globals.secondary != 0) {
            ((Fn800149ACObject *)HOST(battle_camera_globals.secondary))->flags_68 |= 0x20000000U;
        }
        battle_camera_globals.secondary = GUEST(object);
        break;
    case 1:
        if (battle_camera_globals.primary != 0) {
            ((Fn800149ACObject *)HOST(battle_camera_globals.primary))->flags_68 |= 0x20000000U;
        }
        battle_camera_globals.primary = GUEST(object);
        memset(&battle_camera_globals.body, 0, sizeof(battle_camera_globals.body));
        break;
    case 2:
        if (battle_camera_globals.primary != 0) {
            ((Fn800149ACObject *)HOST(battle_camera_globals.primary))->flags_68 |= 0x20000000U;
        }
        break;
    }
}

/* --- 0x80014BA8: send every battle object its missing-capability mask --- */

/*
 * battle_objects_dispatch_missing_capabilities: send every battle object its missing-capability mask.
 *
 * Game: for each present object of the twelve derives the mask from its record and dispatches it.
 * In: none.
 * Out: none.
 * Side effects: as the dispatch helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_objects_dispatch_missing_capabilities(void)
{
    s8 index;

    for (index = 0; index < 12; index++) {
        SkiesTask *root = battle_character_find_by_id(index);

        if (root != 0) {
            s8 object_index = ((Fn80014BA8Child *)TASK_SLOT0(root))->object_4C->index_00;
            u32 flags = battle_members[object_index]->status;
            u16 mask = 0;

            if (!(flags & 0x00000080)) {
                mask |= 0x0001;
            }
            if (!(flags & 0x00000200)) {
                mask |= 0x0020;
            }
            if (!(flags & 0x00000400)) {
                mask |= 0x0008;
            }
            if (!(flags & 0x00000800)) {
                mask |= 0x0010;
            }
            if (!(flags & 0x00004000)) {
                mask |= 0x0004;
            }
            if (!(flags & 0x00040000)) {
                mask |= 0x0100;
            }

            if (mask != 0) {
                battle_status_window_clear_or_latch_mask(object_index, mask, 0);
            }
        }
    }
}

/* --- 0x80014C90: test status bits of a battle slot --- */

/* Returns mask & flags_1C of battle actor battle_members[index], or 0 for
   index >= 12 (negative indices are not rejected). */
/*
 * battle_slot_status_bits: test status bits of a battle slot.
 *
 * Game: returns mask & battle_members[index]->status (+0x1C) for index below 12, else 0.
 * In: slot (8-bit), mask.
 * Out: the masked bits.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
unsigned int battle_slot_status_bits(int index_wide, unsigned int mask) { signed char index = (signed char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 12) {
        /* +0x1C: actor flag word */
        unsigned int flags = *(unsigned int*)((unsigned char*)((void* *)&battle_members)[index] + 0x1C);
        return mask & flags;
    }
    return 0;
}

/* --- 0x80014CC0: test action modes 0x1A..0x1C during battle mode 7 --- */

/*
 * Departure from the decomp: the battle actor is a task whose slot 0 (its battle object) is at host
 * +0x28, as the host header (task.h) has it, where the decomp reads retail +0x24. The
 * battle object keeps its state as a host pointer at +0x50, where the decomp reads
 * retail +0x4C (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0009 (task header); Decision 0010.
 *
 * See the comment above the function.
 */

/* Returns 1 when the actor state mode (+0x24 -> +0x4C -> +0x06, host +0x28 -> +0x50) is
   0x1A..0x1C during battle mode 7 (current_battle_phase), else 0. */
int battle_test_action_modes_in_mode7(void *arg0) {
    void *ptr = ((SkiesTask *)arg0)->slots[0];
    short value = *(short *)((char *)BATTLE_OBJECT_STATE(ptr) + 0x6);

    switch (value) {
    case 0x1a:
    case 0x1b:
    case 0x1c:
        if (current_battle_phase == 7) {
            return 1;
        }
        break;
    }

    return 0;
}

/* --- 0x80014CFC: clears the four low bits (actor slots 0..3) of the actor mask battle_slot_wait_bits --- */

/* Clears the four low bits (actor slots 0..3) of the actor mask battle_slot_wait_bits. */
void battle_actor_mask_clear_low(void) {
    battle_slot_wait_bits = battle_slot_wait_bits & ~0xf;
}

/* --- 0x80014D0C: sets the four low bits (actor slots 0..3) of the actor mask battle_slot_wait_bits --- */

/* Sets the four low bits (actor slots 0..3) of the actor mask battle_slot_wait_bits. */
void battle_actor_mask_set_low(void) {
    battle_slot_wait_bits = battle_slot_wait_bits | 0xf;
}

/* --- 0x80014D1C: swap a battle character's "tk"/"tx" texture --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * texture list words (+0x08, +0x48) are guest addresses in the retail model
 * reference, and the texture lists keep retail layout (8-byte list, 0xC-byte
 * entries whose entry and name words are guest addresses). The 0x29C battle state
 * keeps retail layout, so its records (+0xDC) are a guest address; the state is the
 * host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * For a value below 12, unless the state is in mode 2 (battle_actor_classify_state_record), the secondary
 * texture list has more than one entry and the primary list has a "tk"/"tx" entry
 * (either case): the slot is the value, or for a negative value the current
 * record's +0x0E. A locked party member (flag 0x800, outside the selection screen
 * lbl_80347394) keeps slot 0. Copies secondary entry `slot` into the found entry
 * (battle_texture_list_copy_entry) and records the slot (+0x294).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 fn_80014D1C_has_choices(Fn80014D1CTable *table)
{
    if (table == 0) {
        return 0;
    }
    if (table->entries_00 == 0) {
        return 0;
    }
    if (table->count_04 <= 1) {
        return 0;
    }
    return 1;
}

static inline s16 fn_80014D1C_find(Fn80014D1CTable *names)
{
    s16 i;

    for (i = 0; i < names->count_04; i++) {
        s8 *name = HOST(((Fn80014D1CEntry *)HOST(names->entries_00))[i].name_00);

        if ((name[0] == 't' || name[0] == 'T') &&
            (name[1] == 'k' || name[1] == 'K' ||
             name[1] == 'x' || name[1] == 'X')) {
            return i;
        }
    }
    return -1;
}

void battle_character_swap_texture(SkiesTask *object, int value_wide)
{
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    Fn80014D1CMiddle *middle;
    Fn80014D1CState *state;
    Fn80014D1CTable *table;
    Fn80014D1CTable *names;
    s32 locked;
    s16 index;
    s16 slot;

    if (value >= 12) {
        return;
    }
    middle = ((Fn80014D1CMiddle *)TASK_SLOT0(object));
    state = middle->state_4C;
    if (battle_actor_classify_state_record(state) == 2) {
        return;
    }
    table = HOST(middle->table_48);
    if (!fn_80014D1C_has_choices(table)) {
        return;
    }
    names = HOST(middle->names_08);
    index = fn_80014D1C_find(names);
    if (index < 0) {
        return;
    }
    if (value < 0) {
        slot = ((Fn80014D1CRecord *)HOST(state->records_DC))[state->current_E4].value_0E;
    } else {
        slot = value;
    }
    if (lbl_80347394 == 0) {
        if (state->id_00 < 12) {
            locked = battle_members[state->id_00]->status & 0x800;
        } else {
            locked = 0;
        }
        if (locked && slot == 0) {
            return;
        }
    }
    battle_texture_list_copy_entry(names, index, table, slot);
    state->slot_294 = slot;
}

/* --- 0x80014EC4: decide whether an input's selected object is ready --- */

/*
 * battle_input_selected_object_ready: decide whether an input's selected object is ready.
 *
 * Game: true at once when the selected and own indices match; otherwise by the global readiness
 *   and the indexed lookup.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_input_selected_object_ready(Fn80014EC4Input *input)
{
    SkiesTask *root;
    int result;

    if (input->selected_48 != input->index_00) {
        if (battle_resources_ready() == 0) {
            result = 0;
        } else {
            root = battle_character_find_by_id(input->selected_48);
            if (root != 0) {
                result = ((Fn80014EC4Child *)TASK_SLOT0(root))->object_4C->field_134 != 0;
            } else {
                result = 1;
            }
        }
    } else {
        result = 1;
    }

    return result;
}

/* --- 0x80014F50: test whether an object's slot is active --- */

/*
 * battle_object_slot_active: test whether an object's slot is active.
 *
 * Game: reads the object's slot index and tests the slot record's byte +8 (battle_slots).
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_object_slot_active(SkiesTask *object) {
    switch (battle_slots[((State80014F50 *)TASK_SLOT0(object))->index_4C->slot_00].kind_08) {
    case 0:
        return 0;
    default:
        return 1;
    }
}

/* --- 0x80014F90: dispatch the capability masks of one slot group --- */

/* For state indices 4..11 (arg0 != 0) or 0..3, calls battle_slot_dispatch_missing_capabilities on every
   existing object whose state flags +0x50 lack 0x01000000. */
/*
 * battle_slot_group_dispatch_capabilities: dispatch the capability masks of one slot group.
 *
 * Game: walks slots 4 to 11 when the argument is non-zero, else 0 to 3, calling battle_slot_dispatch_missing_capabilities for
 *   each object without state flag 0x01000000.
 * In: which group.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_group_dispatch_capabilities(int arg0_wide) { unsigned char arg0 = (unsigned char)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    signed char end;
    int start;
    int start_temp;
    int end_temp;

    if (arg0 != 0) {
        start_temp = 4;
        end_temp = 12;
    } else {
        start_temp = 0;
        end_temp = 4;
    }

    start = start_temp;
    end = end_temp;

    while ((signed char)start < end) {
        SkiesTask *obj = battle_character_find_by_id(start);

        if (obj != 0 && !(((UnknownSub *)TASK_SLOT0(obj))->sub->flags & 0x1000000)) {
            battle_slot_dispatch_missing_capabilities(start);
        }

        start++;
    }
}

/* --- 0x80015020: send one slot's object its missing-capability mask --- */

/*
 * battle_slot_dispatch_missing_capabilities: send one slot's object its missing-capability mask.
 *
 * Game: derives a ten-bit mask from the object and its record and dispatches it when non-zero.
 * In: the slot.
 * Out: none.
 * Side effects: as the dispatch helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_dispatch_missing_capabilities(s32 index)
{
    SkiesTask *root;
    Fn80015020Child *child;
    Fn80015020Object *object;
    u32 flags;
    u16 mask = 0;

    root = battle_character_find_by_id(index);
    if (root == 0) {
        return;
    }

    child = ((Fn80015020Child *)TASK_SLOT0(root));
    object = child->object_4C;
    flags = object->flags_44;
    flags &= ~battle_members[object->index_00.signed_value]->status;
    if (flags & 0x00000080) {
        mask |= 0x0001;
    }
    if (flags & 0x00000200) {
        mask |= 0x0020;
    }
    if (flags & 0x00000400) {
        mask |= 0x0008;
    }
    if (flags & 0x00000800) {
        mask |= 0x0010;
    }
    if (flags & 0x00004000) {
        mask |= 0x0004;
    }
    if (flags & 0x00001000) {
        mask |= 0x0040;
    }
    if (flags & 0x00080000) {
        mask |= 0x0080;
    }
    if (flags & 0x00040000) {
        mask |= 0x0100;
    }
    if (flags & 0x00100000) {
        mask |= 0x0200;
    }
    if (flags & 0x00200000) {
        mask |= 0x0400;
    }

    if (mask != 0) {
        battle_status_window_clear_or_latch_mask(object->index_00.signed_value, mask, 0);
    }
}

/* --- 0x80015138: reconcile the capability flags of one slot group --- */

/*
 * battle_slot_group_reconcile_capabilities: reconcile the capability flags of one slot group.
 *
 * Game: for slots 0 to 3 or 4 to 11 compares each object's flags with its record and dispatches
 *   the resulting actions.
 * In: which group.
 * Out: none.
 * Side effects: as the helpers.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_group_reconcile_capabilities(int group_wide)
{ u8 group = (u8)group_wide; /* skies: narrowed on entry, as on PowerPC */
    int start;
    Fn80015138Object *object;
    u16 mask;
    s8 end;
    u32 record_flags;
    int start_temp;
    int end_temp;

    if (group != 0) {
        start_temp = 4;
        end_temp = 12;
    } else {
        start_temp = 0;
        end_temp = 4;
    }

    start = start_temp;
    end = end_temp;

    while ((s8)start < end) {
        SkiesTask *root = battle_character_find_by_id(start);

        if (root != 0) {
            object = ((Fn80015138Child *)TASK_SLOT0(root))->object_4C;
            record_flags = battle_members[object->index_00]->status;
            mask = 0;

            object->flags_44 &= 0x00044E80;
            object->flags_44 &= ~(record_flags & 0x00044E80);

            if (object->flags_44 & 0x00000080) {
                mask |= 0x0001;
            }
            if (object->flags_44 & 0x00000200) {
                mask |= 0x0020;
            }
            if (object->flags_44 & 0x00000400) {
                mask |= 0x0008;
            }
            if (object->flags_44 & 0x00000800) {
                mask |= 0x0010;
            }
            if (object->flags_44 & 0x00004000) {
                mask |= 0x0004;
            }
            if (object->flags_44 & 0x00040000) {
                mask |= 0x0100;
            }

            if (mask != 0) {
                ((void (*)(u8, s32))battle_status_window_show_or_hide_gated)(object->index_00, 1);
                ((void (*)(u8, s32))battle_status_window_set_step_gated)(object->index_00, 8);
                battle_status_window_clear_or_latch_mask(object->index_00, mask, 1);
            }
        }

        start++;
    }
}

/* --- 0x800152A0: copy the members' colour words into their battle states --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h), so its owner task slot (+0x1DC) is a guest address, compared
 * with 0 (a host pointer there would be read at +0x1E0); the state is the battle
 * object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * For each of the 12 battle characters (battle_character_find_by_id) whose state lacks flag
 * 0x01000000 (+0x50) and has an owner task (+0x1DC), copies the member's +0x1C word
 * into the state's +0x44.
 */

void battle_members_copy_colours(void)
{
    s8 index;

    for (index = 0; index < 12; index++) {
        SkiesTask *root = ((SkiesTask * (*)(s8))battle_character_find_by_id)(index);

        if (root != 0 && !(((Fn800152A0Child *)TASK_SLOT0(root))->object_4C->flags_50 & 0x01000000)) {
            root = ((SkiesTask * (*)(s8))battle_character_find_by_id)(index);
            if (root != 0) {
                Fn800152A0Object *object = ((Fn800152A0Child *)TASK_SLOT0(root))->object_4C;

                if (object->field_1DC != 0) {
                    object->field_44 = battle_members[object->index_00]->status;
                }
            }
        }
    }
}

/* --- 0x80015344: copy a member's colour word into its battle state --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so
 * its owner task slot (+0x1DC) is a guest address, compared with 0 (a host pointer
 * there would be read at +0x1E0); the state is the battle object's host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * When the battle character (battle_character_find_by_id) exists and its state has an owner task
 * (+0x1DC), copies the member's +0x1C word into the state's +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_member_copy_colour(int index_wide)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *root = ((SkiesTask * (*)(s8))battle_character_find_by_id)(index);

    if (root != 0) {
        Fn80015344Object *object = ((Fn80015344State *)TASK_SLOT0(root))->object_4C;

        if (object->field_1DC != 0) {
            object->field_44 = battle_members[object->index_00]->status;
        }
    }
}

/* --- 0x800153A0: test a two-word record for present and value above 1 --- */

/* Returns 1 when arg0 is non-null, arg0[0] != 0 and arg0[1] > 1 (unsigned);
   0 otherwise. */
/*
 * record_present_and_above_one: test a two-word record for present and value above 1.
 *
 * Game: returns 0 for null or a zero first word, else whether the second word is above 1.
 * In: the record.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int record_present_and_above_one(u32 *arg0) {
    u32 value;
    u32 one;

    if (arg0 == 0) {
        return 0;
    }
    if (arg0[0] == 0) {
        return 0;
    }

    value = arg0[1];
    one = 1;
    /* Gekko slw yields 0 for the shift by 32 when value == 1, so this is
       value > 1u (the C shift by 32 is undefined behaviour). */
    return (u32)(value << __cntlzw(value ^ one)) >> 31;
}

/* --- 0x800153E0: classify a key through the selector-0x1D table --- */

/*
 * battle_route_key_classify: classify a key through the selector-0x1D table.
 *
 * Game: scans eight-byte records to a negative key; a match gives 1 or 2 by whether its table key
 *   is below 0x127.
 * In: selector, key.
 * Out: 0, 1 or 2.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_route_key_classify(int selector, int key)
{
    int current;
    int index;
    int value;

    index = 0;
    switch ((s16)selector) {
    case 0x1D:
        goto case_1d;
    default:
        goto done;
    }

    goto loop_check;

loop_body:
    if (current == battle_route_key_steps[index].key) {
        value = battle_route_key_steps[(s8)index].key;
        return value >= 0x127 ? 2 : 1;
    }
    index++;

loop_check:
    if (battle_route_key_steps[index].key >= 0) {
        goto loop_body;
    }

done:
    return 0;

case_1d:
    current = (s16)key;
    goto loop_check;
}

/* --- 0x80015460: look up an item id's mapped value --- */

/* Scans the {key, value} table battle_route_key_values (negative key terminates) for
   key - 0xF0 == value and returns the entry value as s16, or 0 when absent. */
/*
 * battle_item_mapped_value: look up an item id's mapped value.
 *
 * Game: scans the pairs of battle_route_key_values for key - 0xF0 equal to the value.
 * In: the id (16-bit).
 * Out: the value, or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_item_mapped_value(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 key;
    int index;

    key = value;
    index = 0;

    while (battle_route_key_values[index].key >= 0) {
        if (key == battle_route_key_values[index].key - 0xF0) {
            return (s16)battle_route_key_values[(s8)index].value;
        }
        index++;
    }

    return 0;
}

/* --- 0x800154BC: test whether a battle object's model is an "MA?1"/"MA?2" model --- */

/*
 * Departure from the decomp: the battle object is the host battle object
 * (battle_object.h): its handle word (+0x10) is a guest address in the retail model
 * reference, a host registry node (BattleResourceNode, battle_resource.h) whose
 * name (retail +0x0C) is at host +0x10.
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Returns 1 when the model name of the task's battle object matches [Mm][Aa]?[12];
 * 0 otherwise or for a null task.
 */

/* The model name (the registry node's name_10, retail +0x0C). */

/* Returns 1 when the object's header name (+0x24 -> +0x10 -> +0xC) matches
   [Mm][Aa]?[12] (byte +0xE ignored); 0 otherwise or for a null root. */

int battle_object_is_ma_model(Fn800154BCRoot* root) {
    Fn800154BCInner* inner;
    s8 value;

    if (root == 0) {
        return 0;
    }

    inner = (Fn800154BCInner *)((BattleResourceNode *)HOST(root->middle->inner))->name_10;
    value = inner->magic0;
    if (value == 'M') {
        goto check_second;
    }
    if (value != 'm') {
        goto fail;
    }

check_second:
    value = inner->magic1;
    if (value == 'A') {
        goto check_third;
    }
    if (value != 'a') {
        goto fail;
    }

check_third:
    value = inner->magic3;
    if (value == '1') {
        goto success;
    }
    if (value != '2') {
        goto fail;
    }

success:
    return 1;

fail:
    return 0;
}

/* --- 0x8001552C: turn two status bits into a mode --- */

/*
 * battle_object_mode_from_status_bits: turn two status bits into a mode.
 *
 * Game: 1 when bit 0x20 is set, else 2 when 0x40 is, else 0.
 * In: the object.
 * Out: 0, 1 or 2.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_object_mode_from_status_bits(Fn8001552CObject *object) {
    u32 flags = object->flags;

    if (flags & 0x20) {
        return 1;
    }

    return (flags & 0x40) ? 2 : 0;
}

/* --- 0x80015554: start the pending-flag task unless bit 0x8000 blocks it --- */

/* Runs battle_camera_request_mode11 (spawn the pending-flag task battle_camera_mode11_task) unless bit
   0x8000 of lbl_803472F4 is set. */
/*
 * battle_pending_flag_task_start_unless_blocked: start the pending-flag task unless bit 0x8000 blocks it.
 *
 * Game: calls battle_camera_request_mode11 when lbl_803472F4 lacks 0x8000.
 * In: none.
 * Out: none.
 * Side effects: may create a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_pending_flag_task_start_unless_blocked(void) {
    if ((lbl_803472F4 & 0x8000) == 0) {
        battle_camera_request_mode11();
    }
}

/* --- 0x80015580: camera mode 11 request --- */

void battle_camera_request_mode11(void) {
    signed char count = 0;

    if (battle_pending_flag_task_allowed() != 0) {
        signed char i;

        for (i = 0; i < 12; i++) {
            SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[i];

            if (entry != 0) {
                u32 flags = ((Fn80015580Middle *)TASK_SLOT0(entry))->inner->flags;

                if ((flags & 0x00100000) != 0 || (flags & 0x00000008) != 0) {
                    count++;
                }
            }
        }

        if (count != 0) {
            Fn80015580Task *task = task_set_task(task_layer4, battle_camera_mode11_task);

            arena_allocate_filled(&task->payload, 0x10, 0);
            battle_camera_globals.flags |= 0x10000000;
        }
    }
}

/* --- 0x80015640: task callback spawned by battle_camera_request_mode11 --- */

/* Task callback spawned by battle_camera_request_mode11. State 1 clears pending flags
   0x00100000/0x8 on the first 12 registry entries and advances each flagged
   entry with battle_character_start_queued_action, then falls into state 2, which finishes the task. */
void battle_camera_mode11_task(Fn80015640Task *task) {
    switch (task->state) {
    case 0:
        /* +0x19: task state; the first frame only advances */
        task->state = 1;
        break;
    case 1:
    {
        signed char i;

        for (i = 0; i < 12; i++) {
            SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[i];

            if (entry != 0) {
                Fn80015580Middle *middle = ((Fn80015580Middle *)TASK_SLOT0(entry));
                u32 flags;
                Fn80015580Inner *inner;

                inner = middle->inner;
                flags = inner->flags;

                if ((flags & 0x00100000) != 0 || (flags & 0x00000008) != 0) {
                    inner->flags &= ~0x00100000;
                    inner->flags &= ~0x00000008;
                    battle_character_start_queued_action(entry);
                }
            }
        }

        task->state = 2;
    }
    case 2:
        /* 0x40 in task flags +0x18: task finished */
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x80015728: test whether the pending-flag transition may run --- */

/*
 * battle_pending_flag_task_allowed: test whether the pending-flag transition may run.
 *
 * Game: false when the resources are not ready, battle_slot_wait_bits is non-zero, bit 0x400 of
 *   battle_state +0x6C is set, no selector entry is usable or the battle mode is 7; then checks
 *   the objects as the decompiled source.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_pending_flag_task_allowed(void) {
    s32 type;
    Fn80015728Inner *inner;
    signed char i;

    if (battle_resources_ready() == 0) {
        return 0;
    }
    if (battle_slot_wait_bits != 0) {
        return 0;
    }
    if ((battle_state.flags & 0x400) != 0) {
        return 0;
    }
    if (battle_selector_next_usable() < 0) {
        return 0;
    }
    if (current_battle_phase == 7) {
        return 0;
    }

    for (i = 0; i < 12; i++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[i];

        if (entry != 0) {
            inner = ((Fn80015728Middle *)TASK_SLOT0(entry))->inner;
            type = inner->type;

            if (type == 0xE && inner->state != 1) {
                return 0;
            }
            if ((inner->flags & 0x40000000) != 0 && type != 0xE) {
                return 0;
            }
        }
    }

    return 1;
}

/* --- 0x80015828: recognise an MA name with version 1 or 2 --- */

/*
 * name_is_ma1_or_ma2: recognise an MA name with version 1 or 2.
 *
 * Game: accepts M or m, A or a, and '1' or '2' at byte 3.
 * In: the name.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 name_is_ma1_or_ma2(const s8 *data)
{
    if ((data[0] == 'M' || data[0] == 'm') &&
        (data[1] == 'A' || data[1] == 'a') &&
        (data[3] == '1' || data[3] == '2')) {
        return 1;
    }
    return 0;
}

/* --- 0x80015880: a battle character's two placement points --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference, a host
 * registry node (BattleResourceNode, battle_resource.h) whose name (retail +0x0C)
 * is at host +0x10. The point table battle_placement_points is declared as the Vec3f_80011694 array it
 * is, not bytes: as bytes it was never swapped to host order, so every placement
 * point was big-endian garbage and the command-input camera was NaN (a black scene).
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008; Decision 0010.
 *
 * Classifies the character's model name (battle_name_classify_six_pairs); a negative class returns 0.
 * Otherwise rotates the class's two point sets from battle_placement_points by the angle
 * (keyframe_ring_sample_by_angle: four points, five for class 1), transforms each by the character
 * (battle_object_local_to_world) into the outputs and returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* 62 points (0x2E8 bytes), declared with their type so the table is swapped. */

int battle_character_placement_points(int index_wide, Vec3f_80011694 *first_output, Vec3f_80011694 *second_output, float angle)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *table = (unsigned char *)battle_placement_points;
    Fn80015880Object *object = ((Fn80015880Object * (*)(s8))battle_character_find_by_id_or_first)(index);
    Vec3f_80011694 first;
    Vec3f_80011694 second;
    s8 category;

    category = ((s8 (*)(const char *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(object->inner_24->value_10))->name_10);

    if (category < 0) {
        return 0;
    }

    switch (category) {
    default:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x90), 4, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0xC0), 4, &second, angle);
        break;
    case 1:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0xF0), 5, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x12C), 5, &second, angle);
        break;
    case 2:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x168), 4, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x198), 4, &second, angle);
        break;
    case 3:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x1C8), 4, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x1F8), 4, &second, angle);
        break;
    case 4:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x228), 4, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x258), 4, &second, angle);
        break;
    case 5:
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x288), 4, &first, angle);
        keyframe_ring_sample_by_angle((Vec3f_80011694 *)(table + 0x2B8), 4, &second, angle);
        break;
    }

    battle_object_local_to_world(&first, first_output, object);
    battle_object_local_to_world(&second, second_output, object);
    return 1;
}
