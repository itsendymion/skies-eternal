/*
 * collision_tests: attaching collision volume lists and testing positions against them..
 */

#include "guest.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct Fn80222C80Node {
    u32 flags_00;
    u8 pad_04[0x28];
    GuestPtr child_2C;
    GuestPtr next_30;
} Fn80222C80Node;

typedef struct Fn80222C80Model {
    u8 pad_00[0x08];
    Fn80222C80Node root_08;
} Fn80222C80Model;

typedef struct Fn80222C80Resource {
    u8 pad_00[0x04];
    GuestPtr owner_04;
    u32 id_08;
    u8 pad_0C[0x04];
    u16 mask_10;
    u16 id_12;
    u8 pad_14[0x04];
    GuestPtr position_18;
    GuestPtr scale_1C;
    GuestPtr rotation_20;
} Fn80222C80Resource;

typedef struct Fn80222C80Bridge {
    u32 object_00;
    GuestPtr tag_04;
} Fn80222C80Bridge;

typedef struct Fn80222C80Source {
    u8 pad_00[0x04];
    u32 id_04;
    u8 pad_08[0x0C];
    GuestPtr bridge_14;
    u8 pad_18[0x0C];
    s8 name_24[0x20];
    u8 position_44[0x18];
    u8 rotation_5C[0x0C];
} Fn80222C80Source;

typedef struct Fn80222C80Owner {
    u8 pad_000[0x38];
    u8 position_38[0x0C];
    u8 rotation_44[0x0C];
    u8 scale_50[0x94];
    GuestPtr model_E4;
    u8 pad_0E8[0xD4];
    GuestPtr resource_1BC;
} Fn80222C80Owner;

typedef s32 (*NodeCallback80222E00)(void *self, void *other);

typedef struct Node8022300C Node8022300C;
typedef s32 (*NodeCallback8022300C)(Node8022300C *, Node8022300C *);

typedef struct Node8022300C {
    unsigned int callback_00 /* guest address: NodeCallback8022300C */;
    unsigned char pad_04[0x10];
    s16 status_14;
    unsigned char pad_16[0x1A];
    unsigned int next_30 /* guest address: Node8022300C * */;
} Node8022300C;

typedef struct Node80223104 {
    unsigned char pad_00[0x12];
    u16 id_12;
    s16 status_14;
    unsigned char pad_16[0x1A];
    unsigned int next_30 /* guest address: struct Node80223104 * */;
} Node80223104;

typedef struct Node80223194 {
    unsigned char pad_00[0x10];
    u16 mask_10;
    u16 id_12;
    s16 status_14;
    unsigned char pad_16[0x1A];
    unsigned int next_30 /* guest address: struct Node80223194 * */;
} Node80223194;

typedef struct Vec3f80223324 {
    f32 x;
    f32 y;
    f32 z;
} Vec3f80223324;

typedef struct Vec3i80223324 {
    s32 x;
    s32 y;
    s32 z;
} Vec3i80223324;

typedef struct Object80223324 {
    unsigned char pad_00[6];
    u16 flags_06;
    unsigned char pad_08[4];
    unsigned int path_0C /* guest address: void * */;
    f32 frame_10;
    unsigned char pad_14[0x14];
    unsigned int position_28 /* guest address: Vec3f80223324 * */;
    unsigned int rotation_2C /* guest address: Vec3i80223324 * */;
    unsigned char pad_30[0x24];
    Vec3f80223324 cached_position_54;
    Vec3i80223324 cached_rotation_60;
} Object80223324;

typedef struct Link802233EC {
    GuestPtr value_00;
    s16 kind_04;
} Link802233EC;

typedef struct Object802233EC {
    unsigned char pad_00[8];
    GuestPtr link_08;
    unsigned char pad_0C[0x10];
    GuestPtr position_1C;
    GuestPtr scale_20;
    GuestPtr rotation_24;
    GuestPtr position2_28;
    GuestPtr rotation2_2C;
} Object802233EC;

typedef struct Object802234D4 {
    unsigned char pad_00[6];
    unsigned short flags_06;
    GuestPtr link_08;
    unsigned char pad_0C[0x10];
    GuestPtr position_1C;
    GuestPtr scale_20;
    GuestPtr rotation_24;
    GuestPtr position2_28;
    GuestPtr rotation2_2C;
    unsigned char pad_30[0x24];
    Vec3f80223324 cached_position_54;
    Vec3i80223324 cached_rotation_60;
} Object802234D4;

typedef struct Transform80223628 {
    unsigned char pad_00[0x1C];
    GuestPtr translation_1C;
    GuestPtr scale_20;
    GuestPtr rotation_24;
    GuestPtr translation2_28;
    GuestPtr rotation2_2C;
    Vec3f80223324 translation_30;
    Vec3f80223324 scale_3C;
    s32 rotation_48[3];
    Vec3f80223324 translation2_54;
    s32 rotation2_60[3];
} Transform80223628;

typedef struct TransformResource {
    u8 pad_00[6];
    u16 flags_06;
    GuestPtr link_08;
    u8 pad_0C[0x10];
    GuestPtr position_1C;
    GuestPtr scale_20;
    GuestPtr rotation_24;
    GuestPtr position2_28;
    GuestPtr rotation2_2C;
    u8 pad_30[2];
    s16 selector_32;
} TransformResource;

typedef struct Vec3u { u32 x, y, z; } Vec3u;

typedef struct Object { char pad_00[0x1C]; unsigned int s0 /* guest address: Vec3f80223324 * */; unsigned int s1 /* guest address: Vec3f80223324 * */; unsigned int s2 /* guest address: Vec3u * */; char pad_28[8]; Vec3f80223324 v0; Vec3f80223324 v1; Vec3u v2; } Object;

typedef struct Object_802239A4 { char pad_00[0x1C]; GuestPtr s0; GuestPtr s1; GuestPtr s2; GuestPtr s3; GuestPtr s4; Vec3f80223324 v0; Vec3f80223324 v1; Vec3u v2; Vec3f80223324 v3; Vec3u v4; } Object_802239A4;

typedef struct CollisionResource80223A34 {
    u8 pad_00[0x6C];
    s16 links_6C[0x10];
    s16 link_count_8C;
    u16 selector_8E;
} CollisionResource80223A34;

typedef struct CollisionPoolEntry80223A34 {
    GuestPtr resources_00;
    u8 pad_04[4];
    u16 selector_08;
    s16 count_0A;
    u8 pad_0C[4];
} CollisionPoolEntry80223A34;

typedef struct CollisionSpec80223A34 {
    u16 selector_00;
    s16 link_count_02;
    u16 links_04[1];
} CollisionSpec80223A34;

typedef struct CollisionObject80223B88 {
    u32 tag_00;
    u32 index_04;
    u8 pad_08[8];
    u8 data_10[1];
} CollisionObject80223B88;

typedef struct ObjectList80223B88 {
    u32 count;
    GuestPtr objects[1];
} ObjectList80223B88;

typedef struct InputRecord80223B88 {
    u8 pad_00[4];
    u32 selector_04;
    u8 pad_08[0x10];
    GuestPtr list_18;
    u8 pad_1C[0x28];
    f32 position_44[3];
    f32 angle_50[3];
    f32 extent_5C[3];
} InputRecord80223B88;

typedef struct Input80223B88 {
    s32 count;
    GuestPtr records;
} Input80223B88;

typedef struct Entry80223B88 {
    GuestPtr data_00;
    s16 kind_04;
    s16 index_06;
} Entry80223B88;

typedef struct Resource80223B88 {
    s32 index_00;
    s16 first_04;
    s16 field_06;
    GuestPtr entries_08;
    s32 field_0C;
    f32 value_10;
    s32 field_14;
    f32 value_18;
    GuestPtr position_1C;
    GuestPtr extent_20;
    GuestPtr angle_24;
    GuestPtr vector_28;
    GuestPtr vector_2C;
    f32 position_30[3];
    f32 extent_3C[3];
    s32 angle_48[3];
    f32 vector_54[3];
    s32 vector_60[3];
    s16 links_6C[0x10];
    s16 link_count_8C;
    u16 selector_8E;
} Resource80223B88;

typedef struct PoolEntry80223B88 {
    GuestPtr resources_00;
    GuestPtr allocation_04;
    u16 selector_08;
    s16 count_0A;
    s16 entry_count_0C;
    s16 field_0E;
} PoolEntry80223B88;

typedef struct GroundRecord80224040 {
    u32 id_00;
    s32 number_04;
    GuestPtr links_08;
    u8 pad_0C[0xC];
    GuestPtr data_18;
    u8 pad_1C[0x4C];
} GroundRecord80224040;

typedef struct GroundBlock80224040 {
    s32 count_00;
    GuestPtr records_04;
} GroundBlock80224040;

typedef struct GroundSpec80224040 {
    u16 number_00;
    s16 link_count_02;
    u16 links_04[16];
} GroundSpec80224040;

typedef struct Fn802241B0Record {
    GuestPtr allocation_00;
    u8 pad_04[4];
    u16 selector_08;
    s16 resource_count_0A;
} Fn802241B0Record;

typedef struct Fn802241B0Result {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    f32 lower_value_0C;
    f32 upper_value_10;
    s16 lower_valid_14;
    s16 upper_valid_16;
    u16 lower_selector_18;
    u16 upper_selector_1A;
    u16 lower_pool_1C;
    u16 lower_resource_1E;
    u16 upper_pool_20;
    u16 upper_resource_22;
} Fn802241B0Result;

typedef struct Fn802241B0State {
    u8 pad_00[0x24];
    u16 selector_24;
    u8 pad_26[0x0A];
    u16 flags_30;
    s16 value_32;
} Fn802241B0State;

typedef struct Fn802241B0Resource {
    u8 pad_00[0x8E];
    u16 selector_8E;
} Fn802241B0Resource;

typedef struct Fn8022436CRecord {
    GuestPtr allocation_00;
    u8 pad_04[4];
    u16 selector_08;
    u8 pad_0A[6];
} Fn8022436CRecord;

typedef struct Fn8022436CResult {
    u8 pad_00[0x14];
    s16 status_14;
    s16 status_16;
    u8 pad_18[0x0C];
} Fn8022436CResult;

typedef struct Fn8022445CResult {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    f32 value_0C;
    s16 valid_10;
    u16 selector_12;
    u16 pool_selector_14;
    u16 resource_selector_16;
    u16 pad_18;
} Fn8022445CResult;

typedef struct Fn8022445CState {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    u8 pad_0C[0x18];
    u16 selector_24;
    u8 pad_26[0x0A];
    u16 flags_30;
    s16 value_32;
} Fn8022445CState;

typedef struct Fn80224588Result {
    u8 pad_00[0x10];
    s16 status_10;
    u8 pad_12[0x06];
} Fn80224588Result;

typedef struct CollisionPoolEntry80224674 {
    GuestPtr resources_00;
    u8 pad_04[6];
    s16 count_0A;
    u8 pad_0C[4];
} CollisionPoolEntry80224674;

typedef struct CollisionRef80224674 {
    u8 pad_00[0x2A];
    u16 resource_selector_2A;
    u8 pad_2C[2];
    s16 slot_2E;
} CollisionRef80224674;

typedef struct State80224768 {
    u8 pad_00[0x24];
    u16 selector_24;
} State80224768;

typedef struct State80224884 {
    u8 pad_00[0x2A];
    u16 selector_2A;
    u8 pad_2C[2];
    s16 resource_index_2E;
    u16 flags_30;
} State80224884;

typedef struct Resource80224884 {
    u8 pad_00[0x6C];
    s16 child_indices_6C[16];
    s16 child_count_8C;
    u16 selector_8E;
} Resource80224884;

typedef struct PoolEntry80224884 {
    GuestPtr allocation_00;
    u8 pad_04[4];
    u16 selector_08;
    s16 resource_count_0A;
    u32 field_0C;
} PoolEntry80224884;

typedef struct Vec3Pair802249CC {
    Vec3f80223324 first;
    Vec3f80223324 second;
} Vec3Pair802249CC;

typedef struct CollisionState802249CC {
    u8 pad_00[0x28];
    u16 pool_selector_28;
    u16 resource_selector_2A;
    s16 pool_index_2C;
    s16 resource_index_2E;
    u16 flags_30;
    u16 pad_32;
} CollisionState802249CC;

typedef struct CollisionPoolScan80224D08 {
    Fn8022436CRecord *entry;
    s32 active;
} CollisionPoolScan80224D08;

typedef struct State80224F28 {
    u8 pad_00[0x24];
    u16 selector_24;
    u8 pad_26[0x0A];
    u16 flags_30;
} State80224F28;

typedef struct CollisionState802250E4 {
    Vec3f80223324 position_00;
    Vec3f80223324 normal_0C;
    Vec3f80223324 offset_18;
    u16 selector_24;
    u8 pad_26[4];
    u16 resource_selector_2A;
    u8 pad_2C[2];
    s16 slot_2E;
    u16 flags_30;
    s16 value_32;
} CollisionState802250E4;

typedef struct Fn802258BCRecord {
    u8 pad_00[0x24];
    s16 field_24;
    s16 field_26;
    s16 field_28;
    s16 field_2A;
    s16 field_2C;
    s16 field_2E;
    s16 field_30;
} Fn802258BCRecord;

typedef struct CollisionRef80225958 {
    u8 pad_00[0x28];
    u16 pool_selector_28;
    u16 resource_selector_2A;
    s16 pool_index_2C;
    s16 slot_2E;
} CollisionRef80225958;

typedef struct CollisionResource80225CAC {
    s32 base_00;
    s16 index_04;
    u8 pad_06[2];
    GuestPtr cursor_08;
    u8 pad_0C[0x82];
    u16 selector_8E;
} CollisionResource80225CAC;

typedef struct CollisionPoolEntry80225CAC {
    GuestPtr resources_00;
    GuestPtr data_04;
    u16 selector_08;
    s16 count_0A;
    s16 limit_0C;
    u8 pad_0E[2];
} CollisionPoolEntry80225CAC;

typedef struct RecordPoolEntry {
    GuestPtr allocation_00;
    GuestPtr resource_04;
    u16 selector_08;
    u16 field_0A;
    u32 field_0C;
} RecordPoolEntry;

typedef struct Fn80225FDCSlot {
    u32 handle_00;
    u8 pad_04[4];
    u16 id_08;
    u8 pad_0A[6];
} Fn80225FDCSlot;

_Static_assert(sizeof(Fn80222C80Node) == 0x34, "Ninja objects keep their retail 0x34 bytes");
_Static_assert(sizeof(Fn80222C80Resource) == 0x24, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(Fn80222C80Resource, id_12) == 0x12, "the id is the retail key's low half, at +0x12");
_Static_assert(sizeof(Fn80222C80Bridge) == 0x8, "chunk lists keep their retail layout");
_Static_assert(sizeof(Fn80222C80Source) == 0x68, "model records are 0x68 bytes");
_Static_assert(__builtin_offsetof(Fn80222C80Owner, model_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Fn80222C80Owner, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(Fn80222C80Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(Link802233EC) == 0x8, "pool entries keep their retail 8 bytes");
_Static_assert(sizeof(Object802233EC) == 0x30, "the resource fields up to +0x30 keep their retail offsets");
_Static_assert(sizeof(Object802234D4) == 0x6C, "the resource keeps its retail offsets");
_Static_assert(sizeof(Transform80223628) == 0x6C, "the resource keeps its retail offsets");
_Static_assert(sizeof(TransformResource) == 0x34, "the resource and the reference keep their retail offsets");
_Static_assert(sizeof(Object_802239A4) == 0x6C, "the resource keeps its retail offsets");
_Static_assert(sizeof(CollisionResource80223A34) == 0x90, "pool resources keep their retail 0x90 bytes");
_Static_assert(sizeof(CollisionPoolEntry80223A34) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(InputRecord80223B88) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(Entry80223B88) == 0x8, "pool entries keep their retail 8 bytes");
_Static_assert(sizeof(Resource80223B88) == 0x90, "pool resources keep their retail 0x90 bytes");
_Static_assert(sizeof(PoolEntry80223B88) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(GroundRecord80224040) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(Fn802241B0State) == 0x34, "collision states are 0x34 bytes");
_Static_assert(sizeof(Fn802241B0Resource) == 0x90, "pool resources keep their retail 0x90 bytes");
_Static_assert(sizeof(Fn8022436CRecord) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(Fn8022445CState) == 0x34, "collision states are 0x34 bytes");
_Static_assert(sizeof(CollisionPoolEntry80224674) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(Resource80224884) == 0x90, "pool resources keep their retail 0x90 bytes");
_Static_assert(sizeof(PoolEntry80224884) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(CollisionResource80225CAC) == 0x90, "pool resources keep their retail 0x90 bytes");
_Static_assert(sizeof(CollisionPoolEntry80225CAC) == 0x10, "pool table entries keep their retail 0x10 bytes");
_Static_assert(sizeof(RecordPoolEntry) == 0x10, "pool table entries keep their retail 0x10 bytes");

extern char lbl_802D95D4[];
extern const char lbl_802D95EC[];
extern char lbl_802D9608[];
extern u16 ground_attribute_ones_codes[10];
extern Fn80225FDCSlot collision_pool_slots[];
extern s32 lbl_803474C0;
extern s32 lbl_803474C4;
extern void *collision_volume_list;
extern s16 collision_pools_registered;
extern s16 collision_pool_count;
extern CollisionPoolEntry80223A34 *collision_pool_table;
extern f32 lbl_8034C5B0;

extern Fn80222C80Resource *collision_list_from_tree(Fn80222C80Node *root);
extern s32 triangle_plane_height_at(f32 x, f32 z, Fn802241B0State *state, f32 *value);
extern u32 model_chunk_find_name(s8 *name);
extern s32 model_probe_map_point(Vec3f80223324 *output, Vec3f80223324 *input, void *node, s16 *selector);
extern void model_probe_store_matrices(void *value);
extern s32 model_probe_segment(void *arg0, void *arg1, void *arg2, void *arg3);
extern s32 model_probe_triangle_at_or_below(void *arg0, void *value, void *state);
extern s32 model_probe_triangle_under(void *arg0, void *value, void *state);
extern s32 ground_grid_nearest_triangle(void *arg0, void *value, void *state);
extern s32 ground_grid_triangle_at_or_below(void *arg0, void *value, void *state);
extern s32 ground_grid_triangle_under(void *arg0, void *value, void *state);
extern u32 model_file_chunk_word4(CollisionObject80223B88 *object);
extern s32 model_file_chunk_kind_and_word4(void *tag);
extern s32 model_file_chunk_kind(CollisionObject80223B88 *object);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0_clone(void *memory);
extern void *arena_allocate_tracked(u32 size);
extern void motion_drive_targets_from_path(void *path, f32 frame, Vec3f80223324 *current, Vec3i80223324 *next);
extern void collision_list_update_world(Fn80222C80Resource *resource);
extern void collision_sorted_list_empty(void);
extern void collision_sorted_node_insert(Fn80222C80Resource *resource);
extern s32 collision_lists_touch(void *source, void *candidate);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_transform_point(void *matrix, Vec3f80223324 *input, Vec3f80223324 *output);
extern s32 render_matrix_invert(void *matrix);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);

Fn80222C80Resource *collision_list_build_attach(Fn80222C80Source *source, Fn80222C80Owner *owner);
void *collision_list_find_touching(int mask_wide, void *source);
void *collision_list_notify_next(void *source, void *after);
Node8022300C *collision_list_touch_notify(Node8022300C *source);
Node80223104 *collision_list_find_touching_id(int id_wide, Node80223104 *excluded);
Node80223194 *collision_list_find_touching_mask(int mask_wide, Node80223194 *excluded);
s32 ground_attribute_code_from_decimal(int value_wide);
void path_object_apply_frame(Object80223324 *object);
void pool_resource_set_matrices(Object802233EC *object);
void pool_resource_moved(Object802234D4 *object);
void resource_carry_point_two(Vec3f80223324 *destination, Vec3f80223324 *source, Transform80223628 *transform);
s32 resource_carry_point(Vec3f80223324 *destination, Vec3f80223324 *source, TransformResource *resource, TransformResource *value);
void *resource_carry_point_resolved(void *destination, void *source, void *value);
void pool_resource_snapshot_pose(Object *o);
void resource_cache_transforms(Object_802239A4 *o);
CollisionResource80223A34 *ground_resource_set_links(u32 pool_selector, CollisionSpec80223A34 *spec);
s16 ground_pool_register(u32 selector, Input80223B88 *input);
s32 collision_chunk_listed_earlier(u8 *record, u32 value, s32 record_count, s32 value_count);
s16 ground_links_wire(s32 pool, GroundBlock80224040 *block);
void ground_pool_scan_heights(Fn802241B0Record *record, Fn802241B0Result *result, s32 count);
s32 ground_heights_above_below(u32 selector, Fn8022436CResult *result, s32 count);
void ground_floor_in_pool(Fn802241B0Record *record, Fn8022445CResult *result, s32 count);
s32 ground_heights_below(u32 selector, Fn80224588Result *result, s32 count);
s32 ground_probe_pool_segment(Vec3f80223324 *out, CollisionRef80224674 *ref, Vec3f80223324 *point, CollisionPoolEntry80224674 *entry);
s32 ground_probe_node_tree(void *arg0, State80224768 *state, void *arg2, Object802233EC *resource);
s32 ground_probe_pool_state(void *arg0, State80224884 *state, void *arg2, PoolEntry80224884 *entry);
s32 ground_probe_linked(void *context, Vec3f80223324 *first, Vec3f80223324 *second, CollisionState802249CC *state);
s32 ground_probe_segment(void *context, Vec3f80223324 *first, Vec3f80223324 *second, CollisionState802249CC *state);
s32 ground_test_position(Object802233EC *resource, void *arg1, State80224F28 *state);
s32 ground_probe_nearest(CollisionPoolEntry80224674 *entry, Vec3f80223324 *point, CollisionState802250E4 *state);
s32 ground_floor_pool_position(PoolEntry80224884 *entry, void *position, State80224884 *state);
int ground_floor_position(void *position, CollisionState802249CC *state);
s32 ground_floor_named_mesh(void *position, CollisionState802249CC *state, u32 pool_selector, int resource_selector_wide);
Fn802258BCRecord* ground_probe_state_new(int first, int second, int third);
void ground_probe_state_init(int first_wide, int second_wide, Fn802258BCRecord* record);
Fn802241B0Resource *collision_reference_resolve(CollisionRef80225958 *ref);
Fn802241B0Resource *collision_resource_find(u32 pool_selector, int resource_selector_wide);
CollisionResource80225CAC *collision_resource_select_entry(u32 pool_selector, int resource_selector_wide, int offset_wide);
s16 collision_pool_find(Fn8022436CRecord* records, int count_wide, int selector_wide);
void collision_pools_release(void);
s16 collision_pool_release(int selector_wide);
void collision_pool_table_reset(void);

/* --- 0x80222C80: build and attach a collision volume list --- */

/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld): the
 * record's +0x14 chunk list {count; items} is a guest address read with HOST(), its
 * first item a chunk whose tag word model_file_chunk_kind_and_word4 returns as an s32 (the NJCM chunk's
 * guest address; the decomp declared a pointer return), and the Ninja object tree's
 * child and sibling links are guest addresses (model_chunk_apply_pof0). the collision volume
 * list collision_list_from_tree allocates keeps its retail layout (a 0x34-byte header at retail
 * offsets, then volumes from +0x34), so the header's owner, transform pointers and
 * list links are guest addresses (guest.h), stored with GUEST(). The owner (a
 * 0x270-byte actor payload) keeps its retail layout too, so its model (+0xE4) and
 * volume list (+0x1BC) slots hold guest addresses; the decomp's 8-byte model pointer
 * put the list slot at host +0x1C0.
 * The name's value is a u32 whose high half is the list's mask and low half its id.
 * Retail stores it with one stw at +0x10, which on the big-endian console puts the
 * mask at +0x10 and the id at +0x12, where every reader takes them as halfwords
 * (collision_list_find_touching_mask, collision_list_find_touching, field_player_volume_push and field_ship_push_out_volumes the mask; collision_list_find_touching_id and
 * ship_stop_find_ahead the id). A host u32 store would put the id at +0x10, so no list built
 * here matched a mask: the field's solid objects (mask 0x4800) never pushed an actor
 * out, and the player walked through closed doors. The halves are stored separately.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Clears the owner's volume list slot, looks the record's name up (model_chunk_find_name) and
 * returns 0 when it is unknown or its high half is zero. With an owner the list is
 * built from the owner model's object tree and points at the owner's position,
 * scale and rotation; without one, when the record's +0x14 list is not empty, from
 * the model its first chunk names, pointing at the record's position and rotation
 * (as scale). The list gets the owner (or 0), the record's key and the name's
 * value, its transform applied (collision_list_update_world) and joins the sorted list
 * (collision_sorted_node_insert); every node of the sibling chain below the root's first child gets
 * flag 8. Returns the list or 0.
 */

static inline void set_node_flags(Fn80222C80Node *n, u32 clear, u32 set) {
    n->flags_00 &= ~clear;
    n->flags_00 |= set;
}

/*
 * collision_list_build_attach: builds a model's collision volume list and attaches it to its owner.
 *
 * Game: gives field objects their solid shapes (people, railings, crates, doors): the list's
 *   mask decides what the volume does, and solid ones (mask 0x4800) push the player out
 *   (field_player_volume_push); a volume's callback is how stepping on a trigger starts a scene.
 * In: source, the field record (name, key, position, rotation; +0x14 chunk list); owner, the
 *   actor (retail-layout 0x270-byte payload: model +0xE4, list slot +0x1BC) or null.
 * Out: the list (retail layout, collision_list_from_tree), or 0 when the record's name is unknown or its
 *   mask is zero.
 * Side effects: clears and then sets the owner's +0x1BC; the list gets the owner, the record's
 *   key, the name's value (mask halfword at +0x10, id at +0x12), its transform (collision_list_update_world)
 *   and joins the sorted volume list (collision_sorted_node_insert); flags the tree's nodes with 8.
 * Confirmed: positions traced each frame against Dolphin: with the value stored as one host
 *   word the mask read back as the id, and Vyse walked through the closed cabin door into the
 *   next scene; after the fix the positions agreed for all 588 frames through both doors (by
 *   PR #44, where the history starts; docs/lessons-learned.md "A word retail stores whole and
 *   others read as halves must be stored as halves"; docs/game/field-collision.md "Object
 *   volumes").
 */
Fn80222C80Resource *collision_list_build_attach(Fn80222C80Source *source, Fn80222C80Owner *owner) {
    u32 key;
    Fn80222C80Resource *resource;
    Fn80222C80Model *model;
    s32 depth;
    Fn80222C80Node *node;

    if (owner != 0) {
        owner->resource_1BC = 0;
    }
    key = model_chunk_find_name(source->name_24);
    if (key == 0xFFFFFFFFU || (key >> 16) == 0) {
        return 0;
    }
    resource = 0;
    if (owner != 0) {
        if (owner->model_E4 != 0) {
            model = (Fn80222C80Model *)HOST(owner->model_E4);
            resource = collision_list_from_tree(&model->root_08);
            owner->resource_1BC = GUEST(resource);
            if (owner->resource_1BC != 0) {
                resource->position_18 = GUEST(owner->position_38);
                resource->scale_1C = GUEST(owner->scale_50);
                resource->rotation_20 = GUEST(owner->rotation_44);
            }
        }
    } else {
        if (((Fn80222C80Bridge *)HOST(source->bridge_14))->object_00 != 0) {
            model = (Fn80222C80Model *)HOST((u32)model_file_chunk_kind_and_word4(HOST(((Fn80222C80Bridge *)HOST(source->bridge_14))->tag_04)));
            if (model != 0) {
                resource = collision_list_from_tree(&model->root_08);
                if (resource != 0) {
                    resource->position_18 = GUEST(source->position_44);
                    resource->scale_1C = GUEST(source->rotation_5C);
                }
            }
        }
    }
    if (resource != 0) {
        if (owner != 0) {
            resource->owner_04 = GUEST(owner);
        } else {
            resource->owner_04 = 0;
        }
        resource->id_08 = source->id_04;
        resource->mask_10 = (u16)(key >> 16); /* retail: stw key, 0x10 (big-endian halves) */
        resource->id_12 = (u16)key;
        collision_list_update_world(resource);
        collision_sorted_node_insert(resource);
        depth = 0;
        for (node = &model->root_08; depth != 1 && node != 0; node = (Fn80222C80Node *)HOST(node->child_2C)) {
            depth++;
        }
        for (; node != 0; node = (Fn80222C80Node *)HOST(node->next_30)) {
            set_node_flags(node, 0, 8);
        }
    }
    return resource;
}

/* --- 0x80222E00: find a touching collision volume list by mask --- */

/*
 * Departure from the decomp: the collision volume list collision_list_from_tree allocates keeps its
 * retail layout (a 0x34-byte header at retail offsets, then volumes from +0x34), so
 * the header's owner, transform pointers and list links are guest addresses
 * (guest.h): the callback at +0 is a retail function address and the next link at
 * +0x30 a guest address, read with HOST(); the head stays a host pointer.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Walks the list from the head for the first node that is not `source`, has a
 * non-negative status, all the mask's bits and volumes touching the source's
 * (collision_lists_touch). Each of the two then runs its callback with the other (or, without
 * one, is marked): a non-zero result sets status bit 0x4000. Returns that node or
 * 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline NodeCallback80222E00 GetCallback(void *node)
{
    return (NodeCallback80222E00)HOST(*(GuestPtr *)((u8 *)node + 0x00));
}

static inline u16 GetMask(void *node)
{
    return *(u16 *)((u8 *)node + 0x10);
}

static inline s16 *GetStatus(void *node)
{
    return (s16 *)((u8 *)node + 0x14);
}

static inline void *GetNext(void *node)
{
    return HOST(*(GuestPtr *)((u8 *)node + 0x30));
}

/*
 * collision_list_find_touching: finds the first collision volume list that touches a given one and has a mask.
 *
 * Game: the "am I inside something" test. On the world map the ship may not hold a position
 *   where its volume overlaps a solid volume (mask 0x4800; field_ship_may_hold); other callers test
 *   the field's volumes the same way (field_ship_settle_position, landing_spot_find, route_actor_probe_move).
 * In: mask (16 bits; every bit must be in the list's mask at +0x10); source, the list to test
 *   (its volumes against each candidate's, collision_lists_touch). Walks the lists from collision_volume_list.
 * Out: the first other list with a non-negative status (+0x14), all the mask's bits and a
 *   touching volume, or 0.
 * Side effects: the two lists' callbacks (+0x00, retail function addresses) run with each
 *   other; a list without a callback is marked; a nonzero callback result sets status bit
 *   0x4000. A callback can start a scene (a trigger).
 * Confirmed: read from code for the world map's stopping rules (PR #88;
 *   docs/game/world-map.md "What stops the ship"); the mask it tests depends on collision_list_build_attach
 *   storing the mask halfword at +0x10 (docs/lessons-learned.md "A word retail stores whole
 *   and others read as halves").
 */
void *collision_list_find_touching(int mask_wide, void *source)
{
    u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    void *candidate = collision_volume_list;

    while (candidate != 0) {
        if (candidate != source && *GetStatus(candidate) >= 0 &&
            mask == (mask & GetMask(candidate)) &&
            collision_lists_touch(source, candidate) == 1) {
            NodeCallback80222E00 callback = GetCallback(source);

            if (callback != 0) {
                if (callback(source, candidate) != 0) {
                    *GetStatus(source) |= 0x4000;
                }
            } else {
                *GetStatus(source) |= 0x4000;
            }

            callback = GetCallback(candidate);
            if (callback != 0) {
                if (callback(candidate, source) != 0) {
                    *GetStatus(candidate) |= 0x4000;
                }
            } else {
                *GetStatus(candidate) |= 0x4000;
            }
            return candidate;
        }
        candidate = GetNext(candidate);
    }
    return 0;
}

/* --- 0x80222F14: find and notify the next touching collision volume list --- */

/*
 * Departure from the decomp: the collision volume list collision_list_from_tree allocates keeps its
 * retail layout (a 0x34-byte header at retail offsets, then volumes from +0x34), so
 * the header's owner, transform pointers and list links are guest addresses
 * (guest.h): the callback at +0 is a retail function address and the next link at
 * +0x30 a guest address, read with HOST(); the head stays a host pointer.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * As collision_list_find_touching without the mask, starting after `after`.
 */

void *collision_list_notify_next(void *source, void *after)
{
    void *candidate = GetNext(after);

    while (candidate != 0) {
        if (candidate != source && *GetStatus(candidate) >= 0 &&
            collision_lists_touch(source, candidate) == 1) {
            NodeCallback80222E00 callback = GetCallback(source);

            if (callback != 0) {
                if (callback(source, candidate) != 0) {
                    *GetStatus(source) |= 0x4000;
                }
            } else {
                *GetStatus(source) |= 0x4000;
            }

            callback = GetCallback(candidate);
            if (callback != 0) {
                if (callback(candidate, source) != 0) {
                    *GetStatus(candidate) |= 0x4000;
                }
            } else {
                *GetStatus(candidate) |= 0x4000;
            }
            return candidate;
        }
        candidate = GetNext(candidate);
    }
    return 0;
}

/* --- 0x8022300C: find a collision list touching this one and tell both --- */

/*
 * collision_list_touch_notify: find a collision list touching this one and tell both.
 *
 * Game: walks the lists (head collision_volume_list) for the first live one that touches the source, calls
 *   each side's callback with the other and sets status bit 0x4000 where the callback accepts or
 *   is absent.
 * In: the source list.
 * Out: the other list, or 0.
 * Side effects: writes both status words; runs callbacks.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
Node8022300C *collision_list_touch_notify(Node8022300C *source)
{
    Node8022300C *candidate = (*(Node8022300C * *)&collision_volume_list);

    while (candidate != 0) {
        if (candidate != source && candidate->status_14 >= 0 &&
            collision_lists_touch(source, candidate) == 1) {
            if (source->callback_00 != 0) {
                if (((NodeCallback8022300C)skies_host_address(source->callback_00))(source, candidate) != 0) {
                    source->status_14 |= 0x4000;
                }
            } else {
                source->status_14 |= 0x4000;
            }

            if (candidate->callback_00 != 0) {
                if (((NodeCallback8022300C)skies_host_address(candidate->callback_00))(candidate, source) != 0) {
                    candidate->status_14 |= 0x4000;
                }
            } else {
                candidate->status_14 |= 0x4000;
            }
            return candidate;
        }
        candidate = ((Node8022300C *)skies_host_address(candidate->next_30));
    }
    return 0;
}

/* --- 0x80223104: find a touching collision list by id --- */

/*
 * collision_list_find_touching_id: find a touching collision list by id.
 *
 * Game: the first live list with this id (+0x12) that touches the given one.
 * In: id, the list to test against.
 * Out: the list, or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
Node80223104 *collision_list_find_touching_id(int id_wide, Node80223104 *excluded)
{ u16 id = (u16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    Node80223104 *candidate = (*(Node80223104 * *)&collision_volume_list);

    while (candidate != 0) {
        if (candidate != excluded && candidate->status_14 >= 0 &&
            id == candidate->id_12 && collision_lists_touch(excluded, candidate) == 1) {
            return candidate;
        }
        candidate = ((struct Node80223104 *)skies_host_address(candidate->next_30));
    }
    return 0;
}

/* --- 0x80223194: find a touching collision list by mask --- */

/*
 * collision_list_find_touching_mask: find a touching collision list by mask.
 *
 * Game: the first live list whose mask (+0x10) has all the asked bits and that touches the given
 *   one.
 * In: mask, the list to test against.
 * Out: the list, or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
Node80223194 *collision_list_find_touching_mask(int mask_wide, Node80223194 *excluded)
{ u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    Node80223194 *candidate = (*(Node80223194 * *)&collision_volume_list);

    while (candidate != 0) {
        if (candidate != excluded && candidate->status_14 >= 0 &&
            mask == (mask & candidate->mask_10) &&
            collision_lists_touch(excluded, candidate) == 1) {
            return candidate;
        }
        candidate = ((struct Node80223194 *)skies_host_address(candidate->next_30));
    }
    return 0;
}

/* --- 0x80223228: pack a decimal ground attribute into its code --- */

static u16 ground_attribute_thousands_codes[14] = {
    0x0000, 0x8000, 0x8200, 0x8400, 0x8600, 0x8800, 0x8A00, 0x8C00, 0x8E00, 0x9000,
    0x0000, 0x0000, 0x0000, 0x0000,
};

static u16 ground_attribute_hundreds_codes[8] = {
    0x0000, 0x0010, 0x0020, 0x0030, 0x0040, 0x0050, 0x0060, 0x0000,
};

static u16 ground_attribute_tens_codes[12] = {
    0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0008, 0x0009, 0x0000, 0x0000,
};

/* Digit glyph code tables for the ones, tens, hundreds and thousands place;
 * translation-unit-local in retail (one section base). */

/*
 * ground_attribute_code_from_decimal: pack a decimal ground attribute into its code.
 *
 * Game: looks each decimal digit up in a table per place (ones, tens, hundreds, thousands) and
 *   combines the codes.
 * In: the decimal value.
 * Out: the code.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 ground_attribute_code_from_decimal(int value_wide)
{ u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 result;

    result = ground_attribute_ones_codes[value % 10];
    if (value / 10 == 0) {
        return result;
    }
    result |= ground_attribute_tens_codes[(value / 10) % 10];
    if (value / 100 == 0) {
        return result;
    }
    result |= ground_attribute_hundreds_codes[(value / 100) % 10];
    if (value / 1000 == 0) {
        return result;
    }
    result += ground_attribute_thousands_codes[(value / 1000) % 10];
    return result;
}

/* --- 0x80223324: set an object's pose from its path and flag a move --- */

/*
 * path_object_apply_frame: set an object's pose from its path and flag a move.
 *
 * Game: evaluates the path (+0x0C) at the frame (+0x10) into the position and rotation it points
 *   at, and sets flag 2 (+0x06) when either differs from the cached pose. The doors call it.
 * In: the object.
 * Out: none.
 * Side effects: writes the pose and the flag.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_object_apply_frame(Object80223324 *object)
{
    if (object->path_0C != 0) {
        f32 frame = object->frame_10;

        motion_drive_targets_from_path(((void *)skies_host_address(object->path_0C)), frame, ((Vec3f80223324 *)skies_host_address(object->position_28)),
                    ((Vec3i80223324 *)skies_host_address(object->rotation_2C)));

        if (((Vec3f80223324 *)skies_host_address(object->position_28))->x != object->cached_position_54.x ||
            ((Vec3f80223324 *)skies_host_address(object->position_28))->y != object->cached_position_54.y ||
            ((Vec3f80223324 *)skies_host_address(object->position_28))->z != object->cached_position_54.z) {
            object->flags_06 |= 2;
        } else if (((Vec3i80223324 *)skies_host_address(object->rotation_2C))->x != object->cached_rotation_60.x ||
                   ((Vec3i80223324 *)skies_host_address(object->rotation_2C))->y != object->cached_rotation_60.y ||
                   ((Vec3i80223324 *)skies_host_address(object->rotation_2C))->z != object->cached_rotation_60.z) {
            object->flags_06 |= 2;
        }
    }
}

/* --- 0x802233EC: set a pool resource's matrices --- */

/*
 * Departure from the decomp: the 0x90-byte pool resource keeps its retail layout (ground_pool_register;
 * other units index it by retail stride and offsets), so its entry and transform
 * pointers are guest addresses (guest.h), read with HOST(); the entry it selects is
 * 8 bytes {body; s16 kind; s16 index} with the chunk body as a guest address.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * With a node tree entry it applies the resource's transforms and stores each node
 * mesh's matrix (model_probe_store_matrices); then it caches all five transform components
 * (resource_cache_transforms).
 */

/*
 * pool_resource_set_matrices: sets a pooled resource's node matrices and caches its transforms.
 *
 * Game: positions a model from the ground pool platform_actor_task fills (docs/lessons-learned.md);
 *   inferred field scenery.
 * In: object, the 0x90-byte pool resource (retail layout; entry and transform words as guest
 *   addresses).
 * Out: nothing.
 * Side effects: stores each node mesh's matrix (model_probe_store_matrices); caches the five transform
 *   components (resource_cache_transforms).
 * Confirmed: platform_actor_task once stored host pointers that this function read as guest words
 *   (commit fe36d57; docs/lessons-learned.md, "Decide per object whether it is retail-layout or
 *   host-layout"). Read from code.
 */
void pool_resource_set_matrices(Object802233EC *object)
{
    Link802233EC *link = (Link802233EC *)HOST(object->link_08);

    if (link != 0 && link->kind_04 == 2) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(object->position_1C))->x, ((Vec3f80223324 *)HOST(object->position_1C))->y,
                    ((Vec3f80223324 *)HOST(object->position_1C))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(object->rotation_24))->x, ((Vec3i80223324 *)HOST(object->rotation_24))->y,
                    ((Vec3i80223324 *)HOST(object->rotation_24))->z);
        render_matrix_scale(0, ((Vec3f80223324 *)HOST(object->scale_20))->x, ((Vec3f80223324 *)HOST(object->scale_20))->y,
                    ((Vec3f80223324 *)HOST(object->scale_20))->z);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(object->position2_28))->x, ((Vec3f80223324 *)HOST(object->position2_28))->y,
                    ((Vec3f80223324 *)HOST(object->position2_28))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(object->rotation2_2C))->x, ((Vec3i80223324 *)HOST(object->rotation2_2C))->y,
                    ((Vec3i80223324 *)HOST(object->rotation2_2C))->z);
        model_probe_store_matrices(HOST(link->value_00));
        render_matrix_pop();
    }
    resource_cache_transforms(object);
}

/* --- 0x802234D4: update a resource after it moved --- */

/*
 * Departure from the decomp: the
 * 0x90-byte pool resource keeps its retail layout (ground_pool_register; other units index
 * it by retail stride and offsets), so its entry and transform pointers are guest
 * addresses (guest.h), read with HOST(); the entry it selects is 8 bytes {body; s16
 * kind; s16 index} with the chunk body as a guest address.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Does nothing without update flags. With flag 4 and a node tree entry it applies
 * the resource's transforms and stores each node mesh's matrix (model_probe_store_matrices); flag
 * 1 caches the first transform (pool_resource_snapshot_pose), flag 2 the second; then the flags are
 * cleared.
 */

void pool_resource_moved(Object802234D4 *object)
{
    Link802233EC *link;

    if (object->flags_06 == 0) {
        return;
    }

    link = (Link802233EC *)HOST(object->link_08);
    if (link != 0 && (object->flags_06 & 4) != 0 && link->kind_04 == 2) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(object->position_1C))->x, ((Vec3f80223324 *)HOST(object->position_1C))->y,
                    ((Vec3f80223324 *)HOST(object->position_1C))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(object->rotation_24))->x, ((Vec3i80223324 *)HOST(object->rotation_24))->y,
                    ((Vec3i80223324 *)HOST(object->rotation_24))->z);
        render_matrix_scale(0, ((Vec3f80223324 *)HOST(object->scale_20))->x, ((Vec3f80223324 *)HOST(object->scale_20))->y,
                    ((Vec3f80223324 *)HOST(object->scale_20))->z);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(object->position2_28))->x, ((Vec3f80223324 *)HOST(object->position2_28))->y,
                    ((Vec3f80223324 *)HOST(object->position2_28))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(object->rotation2_2C))->x, ((Vec3i80223324 *)HOST(object->rotation2_2C))->y,
                    ((Vec3i80223324 *)HOST(object->rotation2_2C))->z);
        model_probe_store_matrices(HOST(link->value_00));
        render_matrix_pop();
    }

    if ((object->flags_06 & 1) != 0) {
        pool_resource_snapshot_pose(object);
    }

    if ((object->flags_06 & 2) != 0) {
        {
            Vec3f80223324 *source = (Vec3f80223324 *)HOST(object->position2_28);

            object->cached_position_54.x = source->x;
            object->cached_position_54.y = source->y;
            object->cached_position_54.z = source->z;
        }
        {
            Vec3i80223324 *source = (Vec3i80223324 *)HOST(object->rotation2_2C);

            object->cached_rotation_60.x = source->x;
            object->cached_rotation_60.y = source->y;
            object->cached_rotation_60.z = source->z;
        }
    }
    object->flags_06 = 0;
}

/* --- 0x80223628: carry a point through a resource's two transforms --- */

/*
 * Departure from the decomp: the 0x90-byte pool resource keeps its retail layout (ground_pool_register;
 * other units index it by retail stride and offsets), so its entry and transform
 * pointers are guest addresses (guest.h), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Builds a matrix from the cached transforms (+0x30..+0x6C) and maps the source
 * through it, then a matrix from the current ones (the five pointers at +0x1C) and
 * maps the result into the destination.
 */

void resource_carry_point_two(Vec3f80223324 *destination,
                 Vec3f80223324 *source,
                 Transform80223628 *transform)
{
    Vec3f80223324 transformed;
    unsigned char matrix[0x40];

    render_matrix_set_identity(matrix);
    render_matrix_translate(matrix, transform->translation_30.x,
                transform->translation_30.y, transform->translation_30.z);
    render_matrix_rotate_yxz(matrix, transform->rotation_48[0],
                transform->rotation_48[1], transform->rotation_48[2]);
    render_matrix_scale(matrix, transform->scale_3C.x,
                transform->scale_3C.y, transform->scale_3C.z);
    render_matrix_translate(matrix, transform->translation2_54.x,
                transform->translation2_54.y,
                transform->translation2_54.z);
    render_matrix_rotate_yxz(matrix, transform->rotation2_60[0],
                transform->rotation2_60[1], transform->rotation2_60[2]);
    render_matrix_invert(matrix);
    render_matrix_transform_point(matrix, source, &transformed);

    render_matrix_set_identity(matrix);
    render_matrix_translate(matrix, ((Vec3f80223324 *)HOST(transform->translation_1C))->x,
                ((Vec3f80223324 *)HOST(transform->translation_1C))->y,
                ((Vec3f80223324 *)HOST(transform->translation_1C))->z);
    render_matrix_rotate_yxz(matrix, ((s32 *)HOST(transform->rotation_24))[0],
                ((s32 *)HOST(transform->rotation_24))[1], ((s32 *)HOST(transform->rotation_24))[2]);
    render_matrix_scale(matrix, ((Vec3f80223324 *)HOST(transform->scale_20))->x,
                ((Vec3f80223324 *)HOST(transform->scale_20))->y, ((Vec3f80223324 *)HOST(transform->scale_20))->z);
    render_matrix_translate(matrix, ((Vec3f80223324 *)HOST(transform->translation2_28))->x,
                ((Vec3f80223324 *)HOST(transform->translation2_28))->y,
                ((Vec3f80223324 *)HOST(transform->translation2_28))->z);
    render_matrix_rotate_yxz(matrix, ((s32 *)HOST(transform->rotation2_2C))[0],
                ((s32 *)HOST(transform->rotation2_2C))[1], ((s32 *)HOST(transform->rotation2_2C))[2]);
    render_matrix_transform_point(matrix, &transformed, destination);
}

/* --- 0x8022377C: carry a point through a resource --- */

/*
 * Departure from the decomp: the
 * 0x90-byte pool resource keeps its retail layout (ground_pool_register; other units index
 * it by retail stride and offsets), so its entry and transform pointers are guest
 * addresses (guest.h), read with HOST(); the entry it selects is 8 bytes {body; s16
 * kind; s16 index} with the chunk body as a guest address. `value` is the caller's
 * collision reference, whose +0x32 selector this struct reaches at the same offset.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Copies the source to the destination, then for a resource with update flags: with
 * flag 4 and a node tree entry it applies the resource's transforms and maps the
 * point through the node with the reference's selector (model_probe_map_point); otherwise
 * with flag 1 or 2 through the resource's two transforms (resource_carry_point_two). Returns 1
 * when it mapped the point.
 */

s32 resource_carry_point(Vec3f80223324 *destination, Vec3f80223324 *source,
                TransformResource *resource, TransformResource *value)
{
    Link802233EC *link;
    s16 selector[26];
    s32 result = 0;

    if (destination != source) {
        destination->x = source->x;
        destination->y = source->y;
        destination->z = source->z;
    }

    if (resource->flags_06 != 0) {
        link = (Link802233EC *)HOST(resource->link_08);
        if (link != 0) {
            if ((resource->flags_06 & 4) != 0 && link->kind_04 == 2) {
                selector[25] = value->selector_32;

                render_matrix_push();
                light_bank1_to_view_space();
                light_bank2_to_view_space();
                render_matrix_set_identity(0);
                render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position_1C))->x,
                            ((Vec3f80223324 *)HOST(resource->position_1C))->y, ((Vec3f80223324 *)HOST(resource->position_1C))->z);
                render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation_24))->x,
                            ((Vec3i80223324 *)HOST(resource->rotation_24))->y, ((Vec3i80223324 *)HOST(resource->rotation_24))->z);
                render_matrix_scale(0, ((Vec3f80223324 *)HOST(resource->scale_20))->x,
                            ((Vec3f80223324 *)HOST(resource->scale_20))->y, ((Vec3f80223324 *)HOST(resource->scale_20))->z);
                render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position2_28))->x,
                            ((Vec3f80223324 *)HOST(resource->position2_28))->y, ((Vec3f80223324 *)HOST(resource->position2_28))->z);
                render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->x,
                            ((Vec3i80223324 *)HOST(resource->rotation2_2C))->y, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->z);
                model_probe_map_point(destination, source, HOST(link->value_00), selector);
                render_matrix_pop();
                result = 1;
            } else if ((resource->flags_06 & 3) != 0) {
                resource_carry_point_two(destination, source, resource);
                result = 1;
            }
        }
    }

    return result;
}

/* --- 0x802238E4: carry a point with a collision reference --- */

/*
 * resource_carry_point_resolved: carry a point with a collision reference.
 *
 * Game: resolves the reference and calls resource_carry_point with it.
 * In: destination, source, reference.
 * Out: the callee's answer, or 0 when unresolved.
 * Side effects: as resource_carry_point.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *resource_carry_point_resolved(void *destination, void *source, void *value)
{
    void *resolved = collision_reference_resolve(value);

    if (resolved != 0) {
        return ((void * (*)(void *, void *, void *, void *))resource_carry_point)(destination, source, resolved, value);
    }
    return 0;
}

/* --- 0x8022394C: remember a pool resource's pose --- */

/*
 * pool_resource_snapshot_pose: remember a pool resource's pose.
 *
 * Game: copies the vectors +0x1C, +0x20 and +0x24 point at into +0x30, +0x3C and +0x48.
 * In: the resource.
 * Out: none.
 * Side effects: writes the resource.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void pool_resource_snapshot_pose(Object *o)
{
    { Vec3f80223324 *s = ((Vec3f80223324 *)skies_host_address(o->s0)); o->v0.x=s->x; o->v0.y=s->y; o->v0.z=s->z; }
    { Vec3f80223324 *s = ((Vec3f80223324 *)skies_host_address(o->s1)); o->v1.x=s->x; o->v1.y=s->y; o->v1.z=s->z; }
    { Vec3u *s = ((Vec3u *)skies_host_address(o->s2)); o->v2.x=s->x; o->v2.y=s->y; o->v2.z=s->z; }
}

/* --- 0x802239A4: cache a resource's transforms --- */

/*
 * Departure from the decomp: the
 * 0x90-byte pool resource keeps its retail layout (ground_pool_register; other units index
 * it by retail stride and offsets), so its entry and transform pointers are guest
 * addresses (guest.h), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Copies the five transform components the resource points at (+0x1C..+0x2C) into
 * its cache at +0x30.
 */

void resource_cache_transforms(Object_802239A4 *o)
{
    Vec3f80223324 *s0=(Vec3f80223324 *)HOST(o->s0); o->v0.x=s0->x; o->v0.y=s0->y; o->v0.z=s0->z;
    { Vec3f80223324 *s=(Vec3f80223324 *)HOST(o->s1); o->v1.x=s->x; o->v1.y=s->y; o->v1.z=s->z; }
    { Vec3f80223324 *s=(Vec3f80223324 *)HOST(o->s3); o->v3.x=s->x; o->v3.y=s->y; o->v3.z=s->z; }
    { Vec3u *s=(Vec3u *)HOST(o->s2); o->v2.x=s->x; o->v2.y=s->y; o->v2.z=s->z; }
    { Vec3u *s=(Vec3u *)HOST(o->s4); o->v4.x=s->x; o->v4.y=s->y; o->v4.z=s->z; }
}

/* --- 0x80223A34: set a ground resource's links --- */

/*
 * Departure from the decomp: the
 * collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries) and
 * the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the pool entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the pool by selector (collision_pool_find) and in it the resource whose key is the
 * spec's; reports and returns 0 when there is none. Each linked key's resource slot
 * is stored in the resource's links (-1, reported, when missing), the link count
 * set, and the resource returned.
 */

static inline s16 fn_80223A34_find_ground(CollisionResource80223A34 *resource, s32 count, CollisionSpec80223A34 *spec)
{
    s32 slot;
    u16 ground;

    ground = spec->selector_00;
    for (slot = 0; slot < count; resource++, slot++) {
        if (resource->selector_8E == ground) {
            return slot;
        }
    }
    return -1;
}

static inline s16 fn_80223A34_find_link(CollisionResource80223A34 *resource, s32 count, CollisionSpec80223A34 *spec, s32 index)
{
    u16 link;
    s32 slot;

    link = spec->links_04[index];
    for (slot = 0; slot < count; resource++, slot++) {
        if (resource->selector_8E == link) {
            return slot;
        }
    }
    return -1;
}

CollisionResource80223A34 *ground_resource_set_links(u32 pool_selector, CollisionSpec80223A34 *spec)
{
    CollisionPoolEntry80223A34 *entry;
    s32 i;
    CollisionResource80223A34 *resource;
    s32 slot;
    s16 link;

    slot = collision_pool_find(collision_pool_table, collision_pool_count, pool_selector);
    if (slot < 0) {
        return 0;
    }
    entry = &collision_pool_table[slot];
    slot = fn_80223A34_find_ground((CollisionResource80223A34 *)HOST(entry->resources_00), entry->count_0A, spec);
    if (slot < 0) {
        debug_print_compiled_out("False Ground No:%d");
        return 0;
    }
    resource = &((CollisionResource80223A34 *)HOST(entry->resources_00))[slot];
    for (i = 0; i < spec->link_count_02; i++) {
        link = fn_80223A34_find_link((CollisionResource80223A34 *)HOST(entry->resources_00), entry->count_0A, spec, i);
        resource->links_6C[i] = link;
        if (link < 0) {
            debug_print_compiled_out("False GrdLink (%d:%d)", spec->selector_00, spec->links_04[i]);
        }
    }
    resource->link_count_8C = spec->link_count_02;
    return resource;
}

/* --- 0x80223B88: register a collision ground pool --- */

/*
 * Departure from the decomp: the
 * model file's header and records keep their retail layout, so the record list,
 * each record's +0x18 chunk list and its items are guest addresses (model_load_relocate_mld),
 * read with HOST(); and the collision pool table (collision_pool_slots through
 * collision_pool_table, 0x10-byte entries) and the block ground_pool_register allocates for each
 * pool (8-byte entries, 0x1C-byte specials, 0x90-byte resources) keep their retail
 * layout, which the pool units index by retail strides and offsets, so their
 * pointer slots hold guest addresses (guest.h): the entries' data, the resources'
 * entry and transform pointers and the pool entry's two pointers are stored with
 * GUEST(). model_file_chunk_word4 returns the chunk's +4 word as a u32, compared with
 * 0xFFFFFFFF. collision_chunk_listed_earlier takes the chunk's guest address, as the lists hold it.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Counts the unique non-null chunks of the records' +0x18 lists (collision_chunk_listed_earlier),
 * marks resolved GOBJ/GRND chunks (kinds 5 and 7) with +4 = -1 and reports other
 * kinds; returns -1 when there are none. Allocates the unique entries, a 0x1C-byte
 * special per other chunk and a 0x90-byte resource per record with chunks in one
 * block (arena_allocate_tracked; 0 on failure). Each still-unassigned chunk gets index
 * 0x80000000|n in +4 and an entry {body, kind 2 for GOBJ or 1, n}; each record a
 * resource from its first chunk's index with its position, extent, angles (degrees
 * to binary angle units), zeroed second transform and the record key. The pool
 * registers in the first free slot of the table unless its selector is already
 * there; a pool that finds no slot is freed. Returns the slot.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 register_pool(PoolEntry80223B88 *registration)
{
    s32 first_empty;
    PoolEntry80223B88 *entry;
    s32 i;
    first_empty = -1;
    entry = (*(PoolEntry80223B88 * *)&collision_pool_table);
    for (i = 0; i < collision_pool_count; entry++, i++) {
        if (entry->resources_00 != 0) {
            if (registration->selector_08 == entry->selector_08) {
                break;
            }
        } else if (first_empty < 0) {
            first_empty = i;
        }
    }
    if (first_empty != -1) {
        (*(PoolEntry80223B88 * *)&collision_pool_table)[first_empty] = *registration;
        collision_pools_registered++;
    }
    return first_empty;
}

static inline void *allocate_records(int unique_wide, s32 other, int rows_wide)
{
    s16 unique = (s16)unique_wide; s16 rows = (s16)rows_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 size;
    size = unique * sizeof(Entry80223B88);
    size += other * 0x1Cu;
    size += rows * sizeof(Resource80223B88);
    return arena_allocate_tracked(size);
}

static inline void fill_pool(PoolEntry80223B88 *pool, u32 selector, Input80223B88 *input,
                             InputRecord80223B88 *base, Entry80223B88 *allocation, int rows_wide, int unique_wide,
                             s32 other)
{
    s16 rows = (s16)rows_wide; s16 unique = (s16)unique_wide; /* skies: narrowed on entry, as on PowerPC */
    Resource80223B88 *output;
    s32 nonnull;
    s32 j;
    s32 i;
    s16 index;
    Entry80223B88 *cursor;
    Entry80223B88 *scratch;
    InputRecord80223B88 *record;
    GuestPtr *object;
    ObjectList80223B88 *list;
    s32 type;
    output = (Resource80223B88 *)((u8 *)&allocation[unique] + other * 0x1C);
    pool->count_0A = rows;
    pool->allocation_04 = GUEST(allocation);
    pool->resources_00 = GUEST(output);
    pool->entry_count_0C = unique;
    pool->field_0E = 0;
    index = 0;
    pool->selector_08 = selector;
    record = base;
    for (i = 0, scratch = allocation; i < input->count; record++, i++) {
        list = (ObjectList80223B88 *)HOST(record->list_18);
        if (list->count != 0) {
            nonnull = 0;
            cursor = scratch;
            for (j = 0, object = list->objects; j < (s32)list->count; object++, j++) {
                if (*object != 0) {
                    nonnull++;
                    if (model_file_chunk_word4((CollisionObject80223B88 *)HOST(*object)) == 0xFFFFFFFF) {
                        CollisionObject80223B88 *current;
                        s16 kind;
                        type = model_file_chunk_kind((CollisionObject80223B88 *)HOST(*object));
                        current = (CollisionObject80223B88 *)HOST(*object);
                        current->index_04 = 0x80000000 | index;
                        cursor->data_00 = GUEST(current->data_10);
                        cursor->index_06 = index;
                        kind = 1;
                        if ((s16)type == 5) {
                            kind = 2;
                        }
                        cursor->kind_04 = kind;
                        cursor++;
                        scratch++;
                        index++;
                    }
                }
            }
            if (nonnull != 0) {
                u16 first = model_file_chunk_word4((CollisionObject80223B88 *)HOST(list->objects[0]));
                output->first_04 = first;
                output->index_00 = (s16)first;
                output->field_06 = 0;
                output->field_14 = 0;
                output->field_0C = 0;
                output->value_18 = 0.0f;
                output->value_10 = 0.0f;
                output->entries_08 = GUEST(&allocation[output->first_04]);
                output->position_1C = GUEST(output->position_30);
                output->extent_20 = GUEST(output->extent_3C);
                output->angle_24 = GUEST(output->angle_48);
                output->vector_28 = GUEST(output->vector_54);
                output->vector_2C = GUEST(output->vector_60);
                output->position_30[0] = record->position_44[0];
                output->position_30[1] = record->position_44[1];
                output->position_30[2] = record->position_44[2];
                output->extent_3C[0] = record->extent_5C[0];
                output->extent_3C[1] = record->extent_5C[1];
                output->extent_3C[2] = record->extent_5C[2];
                output->angle_48[0] = (s32)(182.04445f * record->angle_50[0]);
                output->angle_48[1] = (s32)(182.04445f * record->angle_50[1]);
                output->angle_48[2] = (s32)(182.04445f * record->angle_50[2]);
                ((s32 *)HOST(output->vector_2C))[0] = ((s32 *)HOST(output->vector_2C))[1] = ((s32 *)HOST(output->vector_2C))[2] = 0;
                ((f32 *)HOST(output->vector_28))[0] = ((f32 *)HOST(output->vector_28))[1] = ((f32 *)HOST(output->vector_28))[2] = 0.0f;
                output->selector_8E = record->selector_04;
                output->link_count_8C = 0;
                output++;
            }
        }
    }
}

s16 ground_pool_register(u32 selector, Input80223B88 *input)
{
    PoolEntry80223B88 registration;
    void *memory;
    s16 type;
    s16 result;
    Entry80223B88 *allocation;
    s32 i;
    s32 nonnull_count;
    ObjectList80223B88 *list;
    GuestPtr *object;
    s32 j;
    s32 special_count;
    InputRecord80223B88 *record;
    InputRecord80223B88 *base;
    s16 group_count;
    s16 unique_count;
    group_count = 0;
    unique_count = 0;
    special_count = 0;

    base = (InputRecord80223B88 *)HOST(input->records);
    record = base;
    for (i = 0; i < input->count; record++, i++) {
        list = (ObjectList80223B88 *)HOST(record->list_18);
        if (list->count != 0) {
            object = list->objects;
            nonnull_count = 0;
            for (j = 0; j < (s32)list->count; object++, j++) {
                if (*object != 0) {
                    nonnull_count++;
                    if (((s32 (*)(InputRecord80223B88 *, GuestPtr, s32, s32))collision_chunk_listed_earlier)(base, *object, i + 1, j) == 0) {
                        unique_count++;
                        type = model_file_chunk_kind((CollisionObject80223B88 *)HOST(*object));
                        if (type != 5 && type != 7) {
                            debug_print_compiled_out(lbl_802D95EC, base->selector_04, j);
                        } else {
                            special_count++;
                            ((CollisionObject80223B88 *)HOST(*object))->index_04 = 0xFFFFFFFF;
                        }
                    }
                }
            }
            if (nonnull_count != 0) {
                group_count++;
            }
        }
    }
    if (group_count == 0 && unique_count == 0) {
        return -1;
    }
    special_count = unique_count - special_count;
    memory = allocate_records(unique_count, special_count, group_count);
    if (memory == 0) {
        return 0;
    }
    allocation = memory;
    fill_pool(&registration, selector, input, base, allocation, group_count, unique_count, special_count);
    result = register_pool(&registration);
    if (result < 0) {
        arena_free_list0_clone(HOST(registration.allocation_04));
    }
    return result;
}

/* --- 0x80223FB4: whether a collision chunk is listed earlier --- */

/*
 * Departure from the decomp: each 0x68-byte record's +0x18 chunk list slot holds a guest address
 * (model_load_relocate_mld relocates it so), read as 4 bytes and converted (guest.h) instead of
 * through a u32 ** load of 8 bytes. `value` is the chunk's guest address, as the
 * lists hold it.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Scans the +0x18 lists of the first record_count - 1 records whole and the first
 * value_count items of the last for `value`; returns 1 when found, else 0.
 */

s32 collision_chunk_listed_earlier(u8 *record, u32 value,
                s32 record_count, s32 value_count)
{
    s32 i;
    s32 value_remaining;
    u32 *values;

    for (i = 0; i < record_count - 1; i++) {
        values = (u32 *)HOST(*(GuestPtr *)(record + 0x18));
        if ((value_remaining = *values) != 0) {
            values++;
            do {
                if (value == *values) {
                    return 1;
                }
                values++;
            } while (--value_remaining > 0);
        }
        record += 0x68;
    }

    values = (u32 *)HOST(*(GuestPtr *)(record + 0x18));
    value_remaining = *values;
    if (*values != 0) {
        values++;
        while (value_count > 0) {
            if (value == *values) {
                return 1;
            }
            values++;
            value_count--;
        }
    }
    return 0;
}

/* --- 0x80224040: wire the ground links of a loaded model file --- */

/*
 * Departure from the decomp: the file's header and 0x68-byte records keep their retail layout, so the
 * record list, each record's +0x08 id list and its +0x18 chunk list are guest
 * addresses (model_load_relocate_mld), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Registers the file's collision pool (ground_pool_register). When that succeeds, every
 * record with links (+0x08 list) and collision chunks gets a link spec: its key,
 * then the key of each linked record found by id (an id is normally its own index,
 * else the table is scanned); more than 16 links are reported, and an id not found
 * is reported and ends the list there. ground_resource_set_links applies each spec. Returns
 * ground_pool_register's result.
 */

/* One ground record of a loaded collision block. links_08 is a count-prefixed
   list: word 0 is the link count, the following words are record ids. */

/* The link spec read by ground_resource_set_links. */

/* Looks a record up by id: ids are normally their own index, otherwise the
   whole table is scanned. Ids at or beyond the record count are never found. */
static inline GroundRecord80224040 *find_record(GroundBlock80224040 *block, u32 id)
{
    GroundRecord80224040 *records;
    s32 count;

    if (block->count_00 > id) {
        records = (GroundRecord80224040 *)HOST(block->records_04);
        if (id != records[id].id_00) {
            for (count = block->count_00; count > 0; count--) {
                if (id == records->id_00) {
                    return records;
                }
                records++;
            }
        } else {
            records += id;
            return records;
        }
    }
    return 0;
}

s16 ground_links_wire(s32 pool, GroundBlock80224040 *block)
{
    GroundRecord80224040 *record;
    u32 *links;
    u32 id;
    u32 *ids;
    s16 result;
    s32 i;
    s32 j;
    GroundSpec80224040 spec;
    GroundRecord80224040 *records;

    result = ground_pool_register(pool, block);
    records = (GroundRecord80224040 *)HOST(block->records_04);
    if (result >= 0) {
        record = records;
        for (i = 0; i < block->count_00; record++, i++) {
            links = (u32 *)HOST(record->links_08);
            if (links[0] == 0 || *(u32 *)HOST(record->data_18) == 0) {
                continue;
            }
            spec.number_00 = record->number_04;
            spec.link_count_02 = links[0];
            if (spec.link_count_02 > 16) {
                debug_print_compiled_out(lbl_802D9608, (u16)record->number_04);
            }
            ids = &links[1];
            j = 0;
            do {
                GroundRecord80224040 *target;

                id = *ids;
                target = find_record(block, id);
                if (target != 0) {
                    spec.links_04[j] = target->number_04;
                } else {
                    debug_print_compiled_out(lbl_802D95D4, spec.number_00, id & 0x7FFFFFFF);
                    spec.link_count_02 = j;
                    break;
                }
                ids++;
                j++;
            } while (j < (s32)links[0]);
            ground_resource_set_links(pool, &spec);
        }
    }
    return result;
}

/* --- 0x802241B0: scan a pool for ground heights --- */

/*
 * Departure from the decomp: the
 * collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries) and
 * the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the entry's resources slot is read with HOST(). The query state also
 * gets the halfword at +0x32 that the node tree tests store (model_probe_triangle_under,
 * model_probe_triangle_at_or_below); retail's 0x32-byte state has stack padding there.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * For each result (0x24 bytes) every resource of the pool (stride 0x90) is tried
 * (ground_test_position) and its height at the point (triangle_plane_height_at) kept as the nearest above
 * and the nearest below, with the triangle's selector, the resource key and the
 * pool selector.
 */

void ground_pool_scan_heights(Fn802241B0Record *record, Fn802241B0Result *result,
                 s32 count)
{
    Fn802241B0Resource *resource;
    Fn802241B0Result *current;
    Fn802241B0State state;
    s32 upper_valid;
    s32 lower_valid;
    s32 resource_count;
    u16 pool_selector;
    f32 upper_distance;
    f32 lower_distance;

    state.flags_30 = 0;
    pool_selector = record->selector_08;
    current = result;

    do {
        lower_valid = current->lower_valid_14;
        resource = (Fn802241B0Resource *)HOST(record->allocation_00);
        if (lower_valid != 0) {
            lower_distance = current->lower_value_0C - current->y_04;
        }
        upper_valid = current->upper_valid_16;
        if (upper_valid != 0) {
            upper_distance = current->y_04 - current->upper_value_10;
        }
        resource_count = record->resource_count_0A;
        while (resource_count > 0) {
            f32 value;

            if (ground_test_position(resource, current, &state) != 0 &&
                triangle_plane_height_at(current->x_00, current->z_08, &state, &value) != 0) {
                f32 distance;

                distance = current->y_04 - value;
                if (lbl_8034C5B0 <= distance) {
                    if (upper_valid == 0) {
                        current->upper_value_10 = value;
                        upper_distance = distance;
                        upper_valid = 1;
                        current->upper_valid_16 = 1;
                        current->upper_selector_1A = state.selector_24;
                        current->upper_resource_22 = resource->selector_8E;
                        current->upper_pool_20 = pool_selector;
                    } else if (upper_distance > distance) {
                        current->upper_value_10 = value;
                        upper_distance = distance;
                        current->upper_selector_1A = state.selector_24;
                        current->upper_resource_22 = resource->selector_8E;
                        current->upper_pool_20 = pool_selector;
                    }
                } else {
                    distance = -distance;
                    if (lower_valid == 0) {
                        current->lower_value_0C = value;
                        lower_distance = distance;
                        lower_valid = 1;
                        current->lower_valid_14 = 1;
                        current->lower_selector_18 = state.selector_24;
                        current->lower_resource_1E = resource->selector_8E;
                        current->lower_pool_1C = pool_selector;
                    } else if (lower_distance > distance) {
                        current->lower_value_0C = value;
                        lower_distance = distance;
                        current->lower_selector_18 = state.selector_24;
                        current->lower_resource_1E = resource->selector_8E;
                        current->lower_pool_1C = pool_selector;
                    }
                }
            }
            resource = (Fn802241B0Resource *)((u8 *)resource + 0x90);
            resource_count--;
        }
        count--;
        current = (Fn802241B0Result *)((u8 *)current + 0x24);
    } while (count > 0);
}

/* --- 0x8022436C: query the ground heights above and below points --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's first slot is 4 bytes, compared with 0 as retail
 * does.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Clears the results' two valid flags, then runs ground_pool_scan_heights over every used pool
 * (selector 0xFFFF; as many as the pool count) or over the first used pool with the
 * selector. Returns 1 when a pool was queried.
 */

s32 ground_heights_above_below(u32 selector, Fn8022436CResult *result, s32 count)
{
    Fn8022436CRecord *record;
    s32 active;
    s32 found;
    Fn8022436CResult *cursor;
    s32 remaining;

    cursor = result;
    remaining = count;

    if (remaining <= 0) {
        return 0;
    }
    do {
        cursor->status_16 = 0;
        remaining--;
        cursor->status_14 = 0;
        cursor++;
    } while (remaining > 0);

    selector = (u16)selector;
    record = (*(Fn8022436CRecord * *)&collision_pool_table);
    active = collision_pools_registered;
    found = 0;

    if (selector == 0xFFFF) {
        do {
            if (record->allocation_00 != 0) {
                ground_pool_scan_heights(record, result, count);
                found = 1;
                active--;
            }
            record++;
        } while (active > 0);
    } else {
        do {
            if (record->allocation_00 != 0 &&
                selector == record->selector_08) {
                ground_pool_scan_heights(record, result, count);
                found = 1;
                break;
            }
            record++;
        } while (active > 0);
    }

    return found;
}

/* --- 0x8022445C: nearest floor below points in one pool --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's resources slot is read with HOST(). The query
 * state also gets the halfword at +0x32 that the node tree tests store
 * (model_probe_triangle_under, model_probe_triangle_at_or_below); retail's 0x32-byte state has stack padding there.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * For each result (0x18 bytes) every resource of the pool (stride 0x90) is tried
 * (ground_test_position) and the nearest height below the point (triangle_plane_height_at) kept, with the
 * triangle's selector, the resource key and the pool selector.
 */

/*
 * ground_floor_in_pool: for each point, finds the nearest floor below it in one collision pool.
 *
 * Game: the batch ground-height query (through ground_heights_below) that field units use to put
 *   things on the ground (callers include camera_node_can_stand, camera_follow_step, script_cmd_place_facing); unlike
 *   the player's floor query (ground_floor_pool_position) it keeps the nearest floor below, not the first.
 * In: record, the pool's table entry (meshes slot a guest address, selector +0x08, mesh count
 *   +0x0A); result, count 0x18-byte results (point x/y/z +0x00..+0x08, height +0x0C, valid
 *   +0x10; an already-valid result is a bound to beat).
 * Out: nothing.
 * Side effects: for each result that finds a closer floor below its point, writes the height
 *   (+0x0C), valid = 1 (+0x10), the triangle's selector (+0x12), the pool selector (+0x14) and
 *   the mesh's key (+0x16): every result is 0x18 bytes, which the caller's buffers must be.
 * Confirmed: read from code; the port's result blocks were once 4 bytes smaller than what this
 *   writes (PR #49; docs/lessons-learned.md "A callee that copies a whole record overruns a
 *   caller's shorter local").
 */
void ground_floor_in_pool(Fn802241B0Record *record, Fn8022445CResult *result,
                 s32 count)
{
    Fn802241B0Resource *resource;
    Fn8022445CResult *current;
    Fn8022445CState state;
    s32 result_valid;
    s32 resource_count;
    u16 pool_selector;
    f32 best_distance;
    f32 value;

    state.flags_30 = 1;
    pool_selector = record->selector_08;
    current = result;

    do {
        resource = (Fn802241B0Resource *)HOST(record->allocation_00);
        result_valid = current->valid_10;
        if (result_valid != 0) {
            best_distance = current->y_04 - current->value_0C;
        }
        resource_count = record->resource_count_0A;
        while (resource_count > 0) {
            if (ground_test_position(resource, current, &state) != 0 &&
                triangle_plane_height_at(current->x_00, current->z_08, &state, &value) != 0 &&
                current->y_04 > value) {
                f32 distance;

                distance = current->y_04 - value;
                if (result_valid == 0) {
                    current->value_0C = value;
                    result_valid = 1;
                    best_distance = distance;
                    current->valid_10 = 1;
                    current->selector_12 = state.selector_24;
                    current->resource_selector_16 = resource->selector_8E;
                    current->pool_selector_14 = pool_selector;
                } else if (best_distance > distance) {
                    current->value_0C = value;
                    best_distance = distance;
                    current->selector_12 = state.selector_24;
                    current->resource_selector_16 = resource->selector_8E;
                    current->pool_selector_14 = pool_selector;
                }
            }
            resource = (Fn802241B0Resource *)((u8 *)resource + 0x90);
            resource_count--;
        }
        current = (Fn8022445CResult *)((u8 *)current + 0x18);
        count--;
    } while (count > 0);
}

/* --- 0x80224588: query the ground heights below points --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries)
 * and the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the entry's first slot is 4 bytes, compared with 0 as retail does.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Clears the results' valid flags, then runs ground_floor_in_pool over every used pool
 * (selector 0xFFFF; as many as the pool count) or over the first used pool with the
 * selector. Returns 1 when a pool was queried.
 */

s32 ground_heights_below(u32 selector, Fn80224588Result *result, s32 count)
{
    Fn80224588Result *cursor;
    Fn8022436CRecord *record;
    s32 active;
    s32 found;
    s32 remaining;

    cursor = result;
    remaining = count;
    if (remaining <= 0) {
        return 0;
    }
    do {
        remaining--;
        cursor->status_10 = 0;
        cursor++;
    } while (remaining > 0);

    selector = (u16)selector;
    record = (*(Fn8022436CRecord * *)&collision_pool_table);
    active = collision_pools_registered;
    found = 0;

    if (selector == 0xFFFF) {
        do {
            if (record->allocation_00 != 0) {
                ground_floor_in_pool(record, result, count);
                found = 1;
                active--;
            }
            record++;
        } while (active > 0);
    } else {
        do {
            if (record->allocation_00 != 0 &&
                selector == record->selector_08) {
                ground_floor_in_pool(record, result, count);
                found = 1;
                break;
            }
            record++;
        } while (active > 0);
    }

    return found;
}

/* --- 0x80224674: probe a segment against a pool's resources --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table,
 * 0x10-byte entries) and the block ground_pool_register allocates for each pool (8-byte
 * entries, 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which
 * the pool units index by retail strides and offsets, so their pointer slots hold
 * guest addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Tries every resource of the pool (ground_probe_node_tree) and keeps the hit nearest the
 * point in `out`, with its slot and key in the reference. Returns the last
 * resource's result.
 */

s32 ground_probe_pool_segment(Vec3f80223324 *out, CollisionRef80224674 *ref, Vec3f80223324 *point, CollisionPoolEntry80224674 *entry)
{
    Fn802241B0Resource *resource = (Fn802241B0Resource *)HOST(entry->resources_00);
    Vec3f80223324 hit;
    f32 best;
    f32 distance;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 result = 0;
    s32 slot;
    s32 hits = 0;

    for (slot = 0; slot < entry->count_0A; slot++) {
        result = ground_probe_node_tree(&hit, ref, point, resource);
        if (result == 1) {
            dx = point->x - hit.x;
            dy = point->y - hit.y;
            dz = point->z - hit.z;
            distance = dx * dx + dy * dy + dz * dz;
            if (hits == 0 || best > distance) {
                ref->slot_2E = slot;
                best = distance;
                ref->resource_selector_2A = resource->selector_8E;
                out->x = hit.x;
                out->y = hit.y;
                out->z = hit.z;
            }
            hits++;
        }
        resource++;
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80224768: probe a segment against a resource's node tree --- */

/*
 * Departure from the decomp: the 0x90-byte pool resource keeps its retail layout (ground_pool_register;
 * other units index it by retail stride and offsets), so its entry and transform
 * pointers are guest addresses (guest.h), read with HOST(); the entry it selects is
 * 8 bytes {body; s16 kind; s16 index} with the chunk body as a guest address.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * A resource whose entry is a node tree (kind 2) applies its two transforms to the
 * matrix stack and probes the tree (model_probe_segment); a hit advances the state's
 * triangle selector (ground_attribute_code_from_decimal). Anything else returns 0.
 */

s32 ground_probe_node_tree(void *arg0, State80224768 *state, void *arg2,
                Object802233EC *resource)
{
    Link802233EC *link;
    s32 result;

    link = (Link802233EC *)HOST(resource->link_08);
    if (link == 0) {
        return 0;
    }

    if (link->kind_04 == 2) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position_1C))->x,
                    ((Vec3f80223324 *)HOST(resource->position_1C))->y, ((Vec3f80223324 *)HOST(resource->position_1C))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation_24))->x,
                    ((Vec3i80223324 *)HOST(resource->rotation_24))->y, ((Vec3i80223324 *)HOST(resource->rotation_24))->z);
        render_matrix_scale(0, ((Vec3f80223324 *)HOST(resource->scale_20))->x,
                    ((Vec3f80223324 *)HOST(resource->scale_20))->y, ((Vec3f80223324 *)HOST(resource->scale_20))->z);
        render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position2_28))->x,
                    ((Vec3f80223324 *)HOST(resource->position2_28))->y, ((Vec3f80223324 *)HOST(resource->position2_28))->z);
        render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->x,
                    ((Vec3i80223324 *)HOST(resource->rotation2_2C))->y, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->z);
        result = model_probe_segment(arg0, arg2, HOST(link->value_00), state);
        render_matrix_pop();
        if (result != 0) {
            state->selector_24 = ((u16 (*)(u16))ground_attribute_code_from_decimal)(state->selector_24);
        }
    } else {
        result = 0;
    }

    return result;
}

/* --- 0x80224884: probe a pool for the state's resource and its links --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table,
 * 0x10-byte entries) and the block ground_pool_register allocates for each pool (8-byte
 * entries, 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which
 * the pool units index by retail strides and offsets, so their pointer slots hold
 * guest addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Without a resource key every resource is probed (ground_probe_pool_segment). Otherwise the
 * key's index is found when unknown and that resource probed (ground_probe_node_tree); on a
 * miss, unless flag 2 is set, its linked resources are probed and a hit becomes the
 * state's resource.
 */

s32 ground_probe_pool_state(void *arg0, State80224884 *state, void *arg2,
                PoolEntry80224884 *entry)
{
    Resource80224884 *resource;
    s32 result;
    s32 index;
    s16 selected_index;
    s16 resolved_index;
    s16 child_index;
    s32 child;

    if (state->selector_2A == 0xFFFF) {
        result = ground_probe_pool_segment(arg0, state, arg2, entry);
    } else {
        if (state->resource_index_2E < 0) {
            Resource80224884 *cursor;

            index = 0;
            cursor = (Resource80224884 *)HOST(entry->allocation_00);
            for (; index < entry->resource_count_0A; index++) {
                if (cursor->selector_8E == state->selector_2A) {
                    resolved_index = (s16)index;
                    goto index_done;
                }
                cursor++;
            }
            resolved_index = -1;
        index_done:
            state->resource_index_2E = resolved_index;
        }

        selected_index = state->resource_index_2E;
        if (selected_index < 0) {
            result = 0;
        } else {
            resource = &((Resource80224884 *)HOST(entry->allocation_00))[selected_index];
            result = ground_probe_node_tree(arg0, state, arg2, resource);
        }

        if (result == 0 && state->resource_index_2E >= 0 &&
            (state->flags_30 & 2) == 0) {
            child = 0;
            while (child < resource->child_count_8C) {
                child_index = resource->child_indices_6C[child];
                result = ground_probe_node_tree(arg0, state, arg2,
                                     &((Resource80224884 *)HOST(entry->allocation_00))[child_index]);
                if (result != 0) {
                    state->selector_2A = ((Resource80224884 *)HOST(entry->allocation_00))[child_index].selector_8E;
                    state->resource_index_2E = child_index;
                    break;
                }
                child++;
            }
        }
    }

    return result;
}

/* --- 0x802249CC: probe a segment against a resource's linked resources --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table,
 * 0x10-byte entries) and the block ground_pool_register allocates for each pool (8-byte
 * entries, 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which
 * the pool units index by retail strides and offsets, so their pointer slots hold
 * guest addresses (guest.h): the entry's resources slot is read with HOST(); and
 * the result retail leaves unset on one path is defined (below).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Works on a copy of the caller's collision state and needs both selectors. The
 * pool is found by selector (or taken by index), the resource by key when its index
 * is unknown, and each of its linked resources is tried (ground_probe_node_tree) until one
 * hits, which becomes the state's resource. The state is copied back on a hit.
 * Retail leaves the result unset when either selector is 0xFFFF and returns the
 * first argument's register (the hit pointer, non-null in actor_push_out_walls, its caller),
 * so the state is copied back unchanged and the call reports a hit; the override
 * returns context != 0 to match.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 fn_802249CC_find(CollisionPoolEntry80223A34 *entry, int selector_wide)
{
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    CollisionResource80223A34 *resource = (CollisionResource80223A34 *)HOST(entry->resources_00);
    s32 count = entry->count_0A;
    s32 slot;

    for (slot = 0; slot < count; resource++, slot++) {
        if (resource->selector_8E == selector) {
            return slot;
        }
    }
    return -1;
}

static inline s32 fn_802249CC_resolve(void *context, CollisionState802249CC *local,
                                      Vec3f80223324 *positions,
                                      CollisionPoolEntry80223A34 *entry)
{
    s32 result = 0;

    if (local->resource_index_2E < 0) {
        local->resource_index_2E = fn_802249CC_find(entry, local->resource_selector_2A);
    }
    if (local->resource_index_2E >= 0) {
        CollisionResource80223A34 *base = &((CollisionResource80223A34 *)HOST(entry->resources_00))[local->resource_index_2E];
        s16 link;
        s32 n;

        for (n = 0; n < base->link_count_8C; n++) {
            link = base->links_6C[n];
            result = ground_probe_node_tree(context, local, positions, &((CollisionResource80223A34 *)HOST(entry->resources_00))[link]);
            if (result != 0) {
                local->resource_selector_2A = ((CollisionResource80223A34 *)HOST(entry->resources_00))[link].selector_8E;
                local->resource_index_2E = link;
                break;
            }
        }
    }
    return result;
}

s32 ground_probe_linked(void *context, Vec3f80223324 *first,
                Vec3f80223324 *second, CollisionState802249CC *state)
{
    CollisionState802249CC local;
    Vec3Pair802249CC positions;
    CollisionPoolEntry80223A34 *entry;
    s32 active;
    s32 index;
    s32 result = context != 0; /* retail: r3, the first argument */

    index = 0;
    local = *state;
    entry = collision_pool_table;
    active = collision_pools_registered;
    positions.first.x = first->x;
    positions.first.y = first->y;
    positions.first.z = first->z;
    positions.second.x = second->x;
    positions.second.y = second->y;
    positions.second.z = second->z;

    if (local.pool_selector_28 != 0xFFFF && local.resource_selector_2A != 0xFFFF) {
        if (local.pool_index_2C < 0) {
            result = 0;
            do {
                if (entry->resources_00 != 0) {
                    if (entry->selector_08 == local.pool_selector_28) {
                        local.pool_index_2C = index;
                        local.resource_index_2E = -1;
                        result = fn_802249CC_resolve(context, &local, &positions.first, entry);
                        break;
                    }
                    active--;
                }
                index++;
                entry++;
            } while (active > 0);
        } else {
            result = fn_802249CC_resolve(context, &local, &positions.first,
                                         &entry[local.pool_index_2C]);
        }
    }

    if (result != 0) {
        *state = local;
    }
    return result;
}

/* --- 0x80224D08: probe a segment against the collision pools --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's first slot is 4 bytes, compared with 0 as retail
 * does.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Works on a copy of the caller's collision state. With pool selector 0xFFFF every
 * used pool is tried (ground_probe_pool_state) until one hits, which records its selector and
 * index; with a known selector and no index the matching used pool is found and
 * tried; with an index that pool is tried. The state is copied back on a hit, and
 * the result returned.
 */

s32 ground_probe_segment(void *context, Vec3f80223324 *first,
                Vec3f80223324 *second, CollisionState802249CC *state)
{
    CollisionState802249CC local;
    Vec3Pair802249CC positions;
    CollisionPoolScan80224D08 scan;
    s32 index;
    s16 invalid;
    s32 result;

    index = 0;
    local = *state;
    positions.first.x = first->x;
    positions.first.y = first->y;
    positions.first.z = first->z;
    positions.second.x = second->x;
    positions.second.y = second->y;
    positions.second.z = second->z;
    scan.entry = (*(Fn8022436CRecord * *)&collision_pool_table);
    scan.active = collision_pools_registered;

    if (local.pool_selector_28 == 0xFFFF) {
        result = 0;
        invalid = -1;
        do {
            if (scan.entry->allocation_00 != 0) {
                local.resource_index_2E = invalid;
                result = ground_probe_pool_state(context, &local, &positions.first,
                                     scan.entry);
                if (result != 0) {
                    local.pool_selector_28 = scan.entry->selector_08;
                    local.pool_index_2C = index;
                    break;
                }
                scan.active--;
            }
            index++;
            scan.entry++;
        } while (scan.active > 0);
    } else if (local.pool_index_2C < 0) {
        result = 0;
        do {
            if (scan.entry->allocation_00 != 0) {
                if (scan.entry->selector_08 == local.pool_selector_28) {
                    local.pool_index_2C = index;
                    local.resource_index_2E = -1;
                    result = ground_probe_pool_state(context, &local, &positions.first,
                                         scan.entry);
                    break;
                }
                scan.active--;
            }
            index++;
            scan.entry++;
        } while (scan.active > 0);
    } else {
        result = ground_probe_pool_state(context, &local, &positions.first,
                            &(*(Fn8022436CRecord * *)&collision_pool_table)[local.pool_index_2C]);
    }

    if (result != 0) {
        *state = local;
    }
    return result;
}

/* --- 0x80224F28: test a position against a resource --- */

/*
 * Departure from the decomp: the
 * 0x90-byte pool resource keeps its retail layout (ground_pool_register; other units index
 * it by retail stride and offsets), so its entry and transform pointers are guest
 * addresses (guest.h), read with HOST(); the entry it selects is 8 bytes {body; s16
 * kind; s16 index} with the chunk body as a guest address.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Applies the resource's two transforms to the matrix stack and tests its entry by
 * kind and the state flags: a grid (kind 1) with ground_grid_triangle_at_or_below (flag 1), ground_grid_nearest_triangle
 * (flag 4) or ground_grid_triangle_under, a node tree (kind 2) with model_probe_triangle_under or, with flag 1,
 * model_probe_triangle_at_or_below. A hit advances the state's triangle selector (ground_attribute_code_from_decimal).
 */

s32 ground_test_position(Object802233EC *resource, void *arg1,
                State80224F28 *state)
{
    Link802233EC *link;
    s32 result;

    link = (Link802233EC *)HOST(resource->link_08);
    if (link == 0) {
        return 0;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position_1C))->x,
                ((Vec3f80223324 *)HOST(resource->position_1C))->y, ((Vec3f80223324 *)HOST(resource->position_1C))->z);
    render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation_24))->x,
                ((Vec3i80223324 *)HOST(resource->rotation_24))->y, ((Vec3i80223324 *)HOST(resource->rotation_24))->z);
    render_matrix_scale(0, ((Vec3f80223324 *)HOST(resource->scale_20))->x,
                ((Vec3f80223324 *)HOST(resource->scale_20))->y, ((Vec3f80223324 *)HOST(resource->scale_20))->z);
    render_matrix_translate(0, ((Vec3f80223324 *)HOST(resource->position2_28))->x,
                ((Vec3f80223324 *)HOST(resource->position2_28))->y, ((Vec3f80223324 *)HOST(resource->position2_28))->z);
    render_matrix_rotate_yxz(0, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->x,
                ((Vec3i80223324 *)HOST(resource->rotation2_2C))->y, ((Vec3i80223324 *)HOST(resource->rotation2_2C))->z);

    switch (link->kind_04) {
    case 1:
        if ((state->flags_30 & 1) != 0) {
            result = ground_grid_triangle_at_or_below(arg1, HOST(link->value_00), state);
        } else if ((state->flags_30 & 4) != 0) {
            result = ground_grid_nearest_triangle(arg1, HOST(link->value_00), state);
        } else {
            result = ground_grid_triangle_under(arg1, HOST(link->value_00), state);
        }
        break;
    case 2:
        if ((state->flags_30 & 1) == 0) {
            result = model_probe_triangle_under(arg1, HOST(link->value_00), state);
        } else {
            result = model_probe_triangle_at_or_below(arg1, HOST(link->value_00), state);
        }
        break;
    default:
        result = 0;
        break;
    }

    render_matrix_pop();
    if (result != 0) {
        state->selector_24 = ((u16 (*)(u16))ground_attribute_code_from_decimal)(state->selector_24);
    }
    return result;
}

/* --- 0x802250E4: nearest-hit probe over a pool --- */

/*
 * Departure from the decomp: the
 * collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries) and
 * the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * With state flag 1 every resource is tried (ground_test_position) on a working state and
 * the hit whose height (triangle_plane_height_at) is nearest below the point wins: its triangle,
 * key, slot and value go to the state and its height to the point's y. Without it
 * the first resource hit wins and sets the point's y. Returns whether one hit.
 */

s32 ground_probe_nearest(CollisionPoolEntry80224674 *entry, Vec3f80223324 *point, CollisionState802250E4 *state)
{
    Fn802241B0Resource *resource = (Fn802241B0Resource *)HOST(entry->resources_00);
    s32 result = 0;
    s32 slot;
    CollisionState802250E4 work;
    Vec3f80223324 probe;
    f32 height;
    f32 best;
    f32 delta;

    if ((state->flags_30 & 1) != 0) {
        work.flags_30 = 1;
        probe.x = point->x;
        probe.y = point->y;
        probe.z = point->z;
        for (slot = 0; slot < entry->count_0A; slot++) {
            if (ground_test_position(resource, &probe, &work) != 0) {
                triangle_plane_height_at(probe.x, probe.z, &work, &height);
                if (result != 0) {
                    if (0.0f <= (delta = probe.y - height) && best > delta) {
                        best = delta;
                        state->position_00 = work.position_00;
                        state->normal_0C = work.normal_0C;
                        state->offset_18 = work.offset_18;
                        state->selector_24 = work.selector_24;
                        state->resource_selector_2A = resource->selector_8E;
                        state->slot_2E = slot;
                        state->value_32 = work.value_32;
                        point->y = height;
                    }
                } else {
                    if (0.0f <= (best = probe.y - height)) {
                        result = 1;
                        state->position_00 = work.position_00;
                        state->normal_0C = work.normal_0C;
                        state->offset_18 = work.offset_18;
                        state->selector_24 = work.selector_24;
                        state->resource_selector_2A = resource->selector_8E;
                        state->slot_2E = slot;
                        state->value_32 = work.value_32;
                        point->y = height;
                    }
                }
            }
            resource++;
        }
    } else {
        for (slot = 0; slot < entry->count_0A; slot++) {
            result = ground_test_position(resource, point, state);
            if (result == 1) {
                triangle_plane_height_at(point->x, point->z, state, &point->y);
                state->slot_2E = slot;
                state->resource_selector_2A = resource->selector_8E;
                break;
            }
            resource++;
        }
    }
    return result;
}

/* --- 0x80225330: floor under a position in one pool --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Without a resource key every resource is tried (ground_probe_nearest). Otherwise the key's
 * index is found when unknown and that resource tried (ground_test_position); on a miss,
 * unless flag 2 is set, its linked resources are tried and a hit becomes the
 * state's resource. A hit returns the height from the hit triangle (triangle_plane_height_at)
 * into the position's y.
 */

/*
 * ground_floor_pool_position: finds the floor under a position in one collision pool's meshes.
 *
 * Game: the field's floor query for one pool: it keeps a character on the mesh he stands on,
 *   so a bridge stays a bridge over the ground below it (Pirate Isle's bridge at height 65
 *   over the ground at 12.5; its boardwalk at 48 over the road).
 * In: entry, the pool's table entry (retail layout, resources slot a guest address);
 *   position (x, y, z; y is the height to search down from); state, the collision state
 *   (resource selector +0x2A, resource index +0x2E, flags +0x30).
 * Out: nonzero on a hit, 0 when no mesh has a floor there.
 * Side effects: on a hit writes the floor height into position's y (triangle_plane_height_at) and, when a
 *   neighbour answered, moves the state to that mesh; caches a resolved index in the state.
 *   Without a resource key it tries every mesh in order and returns the first floor, not the
 *   nearest; with one it tries that mesh, then, unless flag 2, its up to 16 neighbours (mesh
 *   record +0x6C, count +0x8C).
 * Confirmed: the autopilot's pathfinding on Pirate Isle asked every mesh at once and got the
 *   ground 55 units under the bridge; navprobe listed each mesh's floor (PR #87;
 *   docs/lessons/pathfinding-collision.md; docs/game/field-collision.md "Meshes and their
 *   neighbours").
 */
s32 ground_floor_pool_position(PoolEntry80224884 *entry, void *position,
                State80224884 *state)
{
    Resource80224884 *resource;
    s32 result;
    s32 index;
    s16 selected_index;
    s16 resolved_index;
    s16 child_index;
    s32 child;

    if (state->selector_2A == 0xFFFF) {
        return ground_probe_nearest(entry, position, state);
    } else {
        if (state->resource_index_2E < 0) {
            Resource80224884 *cursor;

            index = 0;
            cursor = (Resource80224884 *)HOST(entry->allocation_00);
            for (; index < entry->resource_count_0A; index++) {
                if (cursor->selector_8E == state->selector_2A) {
                    resolved_index = (s16)index;
                    goto index_done;
                }
                cursor++;
            }
            resolved_index = -1;
        index_done:
            state->resource_index_2E = resolved_index;
        }

        selected_index = state->resource_index_2E;
        if (selected_index < 0) {
            result = 0;
        } else {
            resource = &((Resource80224884 *)HOST(entry->allocation_00))[selected_index];
            result = ground_test_position(resource, position, state);
        }

        if (result == 0) {
            if (state->resource_index_2E >= 0 &&
                (state->flags_30 & 2) == 0) {
                child = 0;
                while (child < resource->child_count_8C) {
                    child_index = resource->child_indices_6C[child];
                    result = ground_test_position(
                        &((Resource80224884 *)HOST(entry->allocation_00))[child_index], position, state);
                    if (result != 0) {
                        state->selector_2A =
                            ((Resource80224884 *)HOST(entry->allocation_00))[child_index].selector_8E;
                        state->resource_index_2E = child_index;
                        break;
                    }
                    child++;
                }
                if (result == 0) {
                    return 0;
                }
                goto collision_found;
            }
        }

        if (result == 0) {
            return 0;
        }

    collision_found:
        return ((s32 (*)(State80224884 *, void *, float, float))triangle_plane_height_at)(state, (u8 *)position + 4,
                           *(float *)position,
                           *(float *)((u8 *)position + 8));
    }
}

/* --- 0x802254A0: floor under a position across the pools --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table,
 * 0x10-byte entries) and the block ground_pool_register allocates for each pool (8-byte
 * entries, 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which
 * the pool units index by retail strides and offsets, so their pointer slots hold
 * guest addresses (guest.h): the entry's first slot is 4 bytes, compared with 0 as
 * retail does.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Works on a copy of the caller's collision state. With pool selector 0xFFFF every
 * used pool is tried (ground_floor_pool_position) until one hits, which records its selector and
 * index; with a known selector and no index the matching used pool is found and
 * tried; with an index that pool is tried when it is used. The state is copied back
 * on a hit, and the result returned.
 */

/*
 * ground_floor_position: finds the floor under a position across the collision pools.
 *
 * Game: the field's floor query: where a character stands and whether a step has ground under
 *   it. The port's autopilot (src/devtools/navigate.c) asks it the way the player does.
 * In: position (x, y, z); state, the caller's collision state (pool selector +0x28, mesh
 *   selector +0x2A, pool index +0x2C, mesh index +0x2E, flags +0x30). Pool selector 0xFFFF
 *   and index -1 mean "any". Reads the pool table collision_pool_table (count collision_pools_registered).
 * Out: nonzero on a hit (ground_floor_pool_position's result), 0 otherwise.
 * Side effects: works on a copy of the state and copies it back on a hit, with the pool's
 *   selector and index (and the mesh ground_floor_pool_position moved to); position's y gets the floor
 *   height. With "any" pool it returns the first pool and mesh with a floor, not the nearest.
 * Confirmed: the pathfinding work on Pirate Isle (2026-10-09): asked about every pool and mesh
 *   it answered with the ground under the bridge; carrying the player's selectors fixed it
 *   (PR #87; docs/lessons/pathfinding-collision.md; docs/game/field-collision.md).
 */
int ground_floor_position(void *position, CollisionState802249CC *state)
{
    s16 invalid;
    CollisionState802249CC local;
    int active;
    Fn8022436CRecord *entry;
    s16 index;
    int result;

    index = 0;
    local = *state;
    entry = (*(Fn8022436CRecord * *)&collision_pool_table);
    active = collision_pools_registered;
    if (local.pool_selector_28 == 0xFFFF) {
        result = 0;
        invalid = -1;
        do {
            if (entry->allocation_00 != 0) {
                local.resource_index_2E = invalid;
                result = ground_floor_pool_position(entry, position, &local);
                if (result != 0) {
                    local.pool_selector_28 = entry->selector_08;
                    local.pool_index_2C = index;
                    break;
                }
                active--;
            }
            index++;
            entry++;
        } while (active > 0);
    } else if (local.pool_index_2C < 0) {
        result = 0;
        do {
            if (entry->allocation_00 != 0) {
                if (entry->selector_08 == local.pool_selector_28) {
                    local.pool_index_2C = index;
                    local.resource_index_2E = -1;
                    result = ground_floor_pool_position(entry, position, &local);
                    break;
                }
                active--;
            }
            index++;
            entry++;
        } while (active > 0);
    } else {
        entry += local.pool_index_2C;
        if (entry->allocation_00 != 0) {
            result = ground_floor_pool_position(entry, position, &local);
        } else {
            result = 0;
        }
    }

    if (result != 0) {
        *state = local;
    }
    return result;
}

/* --- 0x802256A0: floor under a position on a named mesh --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table,
 * 0x10-byte entries) and the block ground_pool_register allocates for each pool (8-byte
 * entries, 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which
 * the pool units index by retail strides and offsets, so their pointer slots hold
 * guest addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Searches every used pool (selector 0xFFFF) or the first used pool with the
 * selector for the resource key and tests the position against that resource
 * (ground_test_position). On a hit the height comes from the hit triangle (triangle_plane_height_at) into
 * the position's y, and the state takes the hit with the selectors and indices.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 find_resource_index(PoolEntry80224884 *entry,
                                      int resource_selector_wide)
{
    u16 resource_selector = (u16)resource_selector_wide; /* skies: narrowed on entry, as on PowerPC */
    Fn802241B0Resource *cursor;
    s32 index;

    index = 0;
    cursor = (Fn802241B0Resource *)HOST(entry->allocation_00);
    for (; index < entry->resource_count_0A; index++) {
        if (cursor->selector_8E == resource_selector) {
            return (s16)index;
        }
        cursor++;
    }
    return -1;
}

/*
 * ground_floor_named_mesh: finds the floor under a position on one named collision mesh.
 *
 * Game: asks a specific mesh for a surface; on the world map the ship's position test
 *   (sky_surface_probe, from field_ship_may_hold) looks straight up and down for a sky surface on the two
 *   collision meshes floor_mesh_id_pair names, and a refusal stops the ship. Field units (actor
 *   movement, player_ship_dock_motion and others) use it the same way.
 * In: position (x, y, z); state, the caller's 0x34-byte collision state (flags +0x30 read);
 *   pool_selector (0xFFFF = the first pool that has the mesh) and resource_selector (the
 *   mesh key, 16 bits). Reads the pool table collision_pool_table (count collision_pools_registered).
 * Out: nonzero on a hit, else 0.
 * Side effects: on a hit writes the floor height into position's y (triangle_plane_height_at) and copies
 *   the whole 0x34-byte state into *state, with the selectors and indices; a caller's state
 *   must be the full 0x34 bytes.
 * Confirmed: an ASan run stopped on the world map (~34500) with a 52-byte memcpy into
 *   sky_surface_probe's 0x32-byte local (and field_ship_may_hold's); the locals now have the full size (PR
 *   #46; docs/lessons-learned.md "A callee that copies a whole record overruns a caller's
 *   shorter local"; docs/game/world-map.md "What stops the ship").
 */
s32 ground_floor_named_mesh(void *position, CollisionState802249CC *state,
                u32 pool_selector, int resource_selector_wide)
{
    u16 resource_selector = (u16)resource_selector_wide; /* skies: narrowed on entry, as on PowerPC */
    CollisionState802249CC local;
    PoolEntry80224884 *entry;
    Fn802241B0Resource *allocation;
    s16 pool_index;
    s16 resource_index;
    s32 result;
    s32 active;

    result = 0;
    pool_index = 0;
    local.flags_30 = state->flags_30;
    entry = (*(PoolEntry80224884 * *)&collision_pool_table);
    active = collision_pools_registered;

    if ((u16)pool_selector == 0xFFFF) {
        do {
            allocation = (Fn802241B0Resource *)HOST(entry->allocation_00);
            if (allocation != 0) {
                resource_index = find_resource_index(entry,
                                                      resource_selector);
                if (resource_index >= 0) {
                    result = ground_test_position(&allocation[resource_index],
                                         position, &local);
                    if (result != 0) {
                        pool_selector = entry->selector_08;
                    }
                    break;
                }
                active--;
            }
            pool_index++;
            entry++;
        } while (active > 0);
    } else {
        do {
            allocation = (Fn802241B0Resource *)HOST(entry->allocation_00);
            if (allocation != 0 &&
                (u16)pool_selector == entry->selector_08) {
                resource_index = find_resource_index(entry,
                                                      resource_selector);
                if (resource_index >= 0) {
                    result = ground_test_position(&allocation[resource_index],
                                         position, &local);
                }
                break;
            }
            pool_index++;
            entry++;
        } while (active > 0);
    }

    if (result != 0) {
        ((s32 (*)(CollisionState802249CC *, void *, float, float))triangle_plane_height_at)(&local, (u8 *)position + 4,
                    *(float *)position,
                    *(float *)((u8 *)position + 8));
        *state = local;
        state->resource_selector_2A = resource_selector;
        state->pool_selector_28 = pool_selector;
        state->pool_index_2C = pool_index;
        state->resource_index_2E = resource_index;
    }
    return result;
}

/* --- 0x802258BC: allocate a ground probe state --- */

/*
 * ground_probe_state_new: allocate a ground probe state.
 *
 * Game: allocates the 0x34-byte record ground probes keep their last floor in, with the two
 *   selectors and a flags word; the indices start at -1.
 * In: two selectors, flags.
 * Out: the record, or 0.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
Fn802258BCRecord* ground_probe_state_new(int first, int second, int third) {
    Fn802258BCRecord* record = arena_allocate_tracked(0x34);

    if (record != 0) {
        record->field_26 = 0;
        record->field_24 = 0;
        record->field_2A = second;
        record->field_28 = first;
        record->field_2E = -1;
        record->field_2C = -1;
        record->field_30 = third;
    }

    return record;
}

/* --- 0x80225930: initialise a ground probe state in place --- */

/*
 * ground_probe_state_init: initialise a ground probe state in place.
 *
 * Game: as ground_probe_state_new for a caller's record, with flags 0.
 * In: two selectors, the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ground_probe_state_init(int first_wide, int second_wide, Fn802258BCRecord* record) { s16 first = (s16)first_wide; s16 second = (s16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    record->field_26 = 0;
    record->field_24 = 0;
    record->field_2A = second;
    record->field_28 = first;
    record->field_2E = -1;
    record->field_2C = -1;
    record->field_30 = 0;
}

/* --- 0x80225958: resolve a collision reference to its resource --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * With a pool index: the pool must still be used with the same selector (else the
 * index is cleared), then the cached resource slot must still carry the reference's
 * key, or the key is searched and the slot cached. Without one: an explicit pool
 * selector is found (collision_pool_find) and searched, and selector 0xFFFF searches every
 * used pool and records the pool found. Returns the resource or 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 fn_80225958_find(CollisionPoolEntry80223A34 *entry, int selector_wide)
{
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    Fn802241B0Resource *resource;
    s32 slot;

    resource = (Fn802241B0Resource *)HOST(entry->resources_00);
    for (slot = 0; slot < entry->count_0A; resource++, slot++) {
        if (resource->selector_8E == selector) {
            return slot;
        }
    }
    return -1;
}

Fn802241B0Resource *collision_reference_resolve(CollisionRef80225958 *ref)
{
    CollisionPoolEntry80223A34 *table = collision_pool_table;
    CollisionPoolEntry80223A34 *entry = table;
    Fn802241B0Resource *resource = 0;
    u16 selector;
    s16 index;
    s32 pool;
    s32 slot;
    s32 i;

    index = ref->pool_index_2C;
    if (index >= 0) {
        entry += index;
        if (entry->resources_00 != 0 && entry->selector_08 == ref->pool_selector_28) {
            if (ref->slot_2E >= 0) {
                resource = &((Fn802241B0Resource *)HOST(entry->resources_00))[ref->slot_2E];
                if (resource->selector_8E != ref->resource_selector_2A) {
                    resource = 0;
                }
            } else {
                slot = fn_80225958_find(entry, ref->resource_selector_2A);
                if (slot >= 0) {
                    resource = &((Fn802241B0Resource *)HOST(entry->resources_00))[slot];
                    ref->slot_2E = slot;
                }
            }
        } else {
            ref->pool_index_2C = -1;
        }
    } else {
        selector = ref->resource_selector_2A;
        if (ref->pool_selector_28 != 0xFFFF) {
            pool = collision_pool_find(table, collision_pool_count, ref->pool_selector_28);
            if (pool >= 0) {
                entry += pool;
                slot = fn_80225958_find(entry, selector);
                if (slot >= 0) {
                    resource = &((Fn802241B0Resource *)HOST(entry->resources_00))[slot];
                    ref->pool_index_2C = pool;
                    ref->slot_2E = slot;
                }
            }
        } else {
            for (i = 0; i < collision_pool_count; i++) {
                if (entry->resources_00 != 0) {
                    slot = fn_80225958_find(entry, selector);
                    if (slot >= 0) {
                        resource = &((Fn802241B0Resource *)HOST(entry->resources_00))[slot];
                        ref->pool_selector_28 = entry->selector_08;
                        ref->pool_index_2C = i;
                        ref->slot_2E = slot;
                        break;
                    }
                }
                entry++;
            }
        }
    }
    return resource;
}

/* --- 0x80225B74: find a collision resource by pool and key --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte
 * entries) and the block ground_pool_register allocates for each pool (8-byte entries,
 * 0x1C-byte specials, 0x90-byte resources) keep their retail layout, which the pool
 * units index by retail strides and offsets, so their pointer slots hold guest
 * addresses (guest.h): the entry's resources slot is read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * An explicit pool selector is found (collision_pool_find) and searched for the key;
 * selector 0xFFFF searches every used pool in order. Returns the resource or 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 fn_80225B74_find(CollisionPoolEntry80223A34 *entry, int selector_wide)
{
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    Fn802241B0Resource *resource;
    s32 slot;

    resource = (Fn802241B0Resource *)HOST(entry->resources_00);
    for (slot = 0; slot < entry->count_0A; resource++, slot++) {
        if (resource->selector_8E == selector) {
            return slot;
        }
    }
    return -1;
}

Fn802241B0Resource *collision_resource_find(u32 pool_selector, int resource_selector_wide)
{
    u16 resource_selector = (u16)resource_selector_wide; /* skies: narrowed on entry, as on PowerPC */
    CollisionPoolEntry80223A34 *entry = collision_pool_table;
    s32 slot;
    s32 i;

    if ((u16)pool_selector != 0xFFFF) {
        slot = collision_pool_find(entry, collision_pool_count, pool_selector);
        if (slot >= 0) {
            entry += slot;
            slot = fn_80225B74_find(entry, resource_selector);
            if (slot >= 0) {
                return &((Fn802241B0Resource *)HOST(entry->resources_00))[slot];
            }
        }
    } else {
        for (i = 0; i < collision_pool_count; i++) {
            if (entry->resources_00 != 0) {
                slot = fn_80225B74_find(entry, resource_selector);
                if (slot >= 0) {
                    return &((Fn802241B0Resource *)HOST(entry->resources_00))[slot];
                }
            }
            entry++;
        }
    }
    return 0;
}

/* --- 0x80225CAC: select a collision resource's entry --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries)
 * and the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the entry's resources and entries slots are read with HOST(), and the
 * resource's entry slot is stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the resource as collision_resource_find does. A non-negative offset from the resource's
 * first entry selects that entry when it is below the pool's entry count (else the
 * result is 0); a negative offset clears the selection (index -1, no entry).
 * Returns the resource or 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 fn_80225CAC_find(CollisionPoolEntry80225CAC *entry, int selector_wide)
{
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    CollisionResource80225CAC *resource;
    s32 slot;

    resource = (CollisionResource80225CAC *)HOST(entry->resources_00);
    for (slot = 0; slot < entry->count_0A; resource++, slot++) {
        if (resource->selector_8E == selector) {
            return slot;
        }
    }
    return -1;
}

CollisionResource80225CAC *collision_resource_select_entry(u32 pool_selector, int resource_selector_wide, int offset_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    u16 resource_selector = (u16)resource_selector_wide;
    s16 offset = (s16)offset_wide;
    CollisionPoolEntry80225CAC *entry = (*(CollisionPoolEntry80225CAC * *)&collision_pool_table);
    CollisionResource80225CAC *resource = 0;
    s32 slot;
    s32 i;
    s32 index;

    if ((u16)pool_selector != 0xFFFF) {
        slot = collision_pool_find(entry, collision_pool_count, pool_selector);
        if (slot >= 0) {
            entry += slot;
            slot = fn_80225CAC_find(entry, resource_selector);
            if (slot >= 0) {
                resource = &((CollisionResource80225CAC *)HOST(entry->resources_00))[slot];
            }
        }
    } else {
        for (i = 0; i < collision_pool_count; i++) {
            if (entry->resources_00 != 0) {
                slot = fn_80225CAC_find(entry, resource_selector);
                if (slot >= 0) {
                    resource = &((CollisionResource80225CAC *)HOST(entry->resources_00))[slot];
                    break;
                }
            }
            entry++;
        }
    }
    if (resource != 0) {
        if (offset >= 0) {
            index = resource->base_00 + offset;
            if (index < entry->limit_0C) {
                resource->index_04 = index;
                resource->cursor_08 = GUEST((u8 *)HOST(entry->data_04) + index * 8);
            } else {
                resource = 0;
            }
        } else {
            resource->index_04 = -1;
            resource->cursor_08 = 0;
        }
    }
    return resource;
}

/* --- 0x80225E58: find a collision pool by selector --- */

/*
 * Departure from the decomp: the
 * collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries) and
 * the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the entry's first slot is 4 bytes, compared with 0 as retail does.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Returns the index of the first used entry (non-zero first slot) whose selector
 * matches, or of the first used entry for selector 0xFFFF; -1 when there is none.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s16 collision_pool_find(Fn8022436CRecord* records, int count_wide, int selector_wide) {
    s16 count = (s16)count_wide; u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    int index;

    if (selector != 0xFFFF) {
        for (index = 0; index < count; index++) {
            if (records->allocation_00 != 0 &&
                records->selector_08 == selector) {
                return index;
            }
            records++;
        }
    } else {
        for (index = 0; index < count; index++) {
            if (records->allocation_00 != 0) {
                return index;
            }
            records++;
        }
    }

    return -1;
}

/* --- 0x80225EDC: release every collision pool --- */

/*
 * Departure from the decomp: the
 * collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries) and
 * the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the block to free is read from the entry's +4 slot with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Frees the block of every used entry, clears its first slot and sets its selector
 * to 0xFFFF, then zeroes the pool count.
 */

void collision_pools_release(void)
{
    RecordPoolEntry* entry;
    int index;

    for (index = 0; index < collision_pool_count; index++) {
        entry = &(*(RecordPoolEntry* *)&collision_pool_table)[index];

        if (entry->allocation_00 != 0) {
            arena_free_list0_clone(HOST(entry->resource_04));
            entry->allocation_00 = 0;
            entry->selector_08 = 0xFFFF;
        }
    }

    collision_pools_registered = 0;
}

/* --- 0x80225F58: release a collision pool by selector --- */

/*
 * Departure from the decomp: the collision pool table (collision_pool_slots through collision_pool_table, 0x10-byte entries)
 * and the block ground_pool_register allocates for each pool (8-byte entries, 0x1C-byte
 * specials, 0x90-byte resources) keep their retail layout, which the pool units
 * index by retail strides and offsets, so their pointer slots hold guest addresses
 * (guest.h): the block to free is read from the entry's +4 slot with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the pool by selector (collision_pool_find); when found, frees its block, clears the
 * entry's first slot, sets its selector to 0xFFFF and decrements the pool count.
 * Returns the index or -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s16 collision_pool_release(int selector_wide)
{
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    RecordPoolEntry* entry;
    s16 index;

    index = ((s16 (*)(RecordPoolEntry *, s16, u16))collision_pool_find)((*(RecordPoolEntry* *)&collision_pool_table), collision_pool_count, selector);

    if (index >= 0) {
        entry = &(*(RecordPoolEntry* *)&collision_pool_table)[index];

        arena_free_list0_clone(HOST(entry->resource_04));
        entry->allocation_00 = 0;
        entry->selector_08 = 0xFFFF;
        collision_pools_registered--;
    }

    return index;
}

/* --- 0x80225FDC: reset the collision pool table --- */

static inline void reset_pool_table(void)
{
    s32 i;

    lbl_803474C4 = 0;
    lbl_803474C0 = 0;
    (*(Fn80225FDCSlot * *)&collision_pool_table) = collision_pool_slots;
    collision_pool_count = 8;
    for (i = 0; i < collision_pool_count; i++) {
        (*(Fn80225FDCSlot * *)&collision_pool_table)[i].handle_00 = 0;
        (*(Fn80225FDCSlot * *)&collision_pool_table)[i].id_08 = 0xFFFF;
    }
    collision_pools_registered = 0;
    collision_sorted_list_empty();
}

/*
 * collision_pool_table_reset: reset the collision pool table.
 *
 * Game: clears the two counters, points the table at the static eight slots, empties them and
 *   empties the sorted list.
 * In: none.
 * Out: none.
 * Side effects: writes the pool globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void collision_pool_table_reset(void)
{
    reset_pool_table();
}
