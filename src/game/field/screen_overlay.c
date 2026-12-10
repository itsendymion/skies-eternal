/*
 * screen_overlay: screen-overlay actors.
 */

#include "guest.h"

typedef unsigned char u8;

typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef float f32;

typedef struct Fn800D59CCAllocation {
    f32 *positions;
    u32 *colors;
    s16 *texcoords;
    s32 count;
} Fn800D59CCAllocation;

typedef struct Fn800D59CCEntry {
    u32 resource;
    f32 depth;
} Fn800D59CCEntry;

typedef struct Fn800D59CCTable {
    u16 pad_02;
    u16 flags;
} Fn800D59CCTable;

typedef struct Fn800D59CCState {
    u8 pad_00[0x1c];
    f32 channels[4];
    u8 pad_2c[0x15c];
    u32 flags_188;
    u8 pad_18c[0x74];
    s16 index_200;
    u8 pad_202[0x3a];
    u32 resource_23c;
    u8 pad_240[0x20];
    GuestPtr table_260;
    u8 pad_264[4];
    GuestPtr allocation_268;
} Fn800D59CCState;

typedef struct Fn800D59CCTexturedVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} Fn800D59CCTexturedVertex;

typedef struct Fn800D59CCFlatVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} Fn800D59CCFlatVertex;

typedef struct Fn800D5CF4Entry {
    u8 z;
    u8 y;
    u8 x;
    u8 pad_00;
    s32 frame;
} Fn800D5CF4Entry;

typedef struct Fn800D5CF4Table {
    u8 pad_00[4];
    s16 count;
    u16 mode;
    Fn800D5CF4Entry entries[1];
} Fn800D5CF4Table;

typedef struct Fn800D5CF4State {
    u8 pad_00[0x20];
    float current_x_20;
    float current_y_24;
    float current_z_28;
    u8 pad_2C[0x1D8];
    s16 index_204;
    s16 frame_206;
    u8 pad_208[0x48];
    float target_x_250;
    float target_y_254;
    float target_z_258;
    u8 pad_25C[8];
    GuestPtr table_264;
} Fn800D5CF4State;

typedef struct Fn800D5E78Table {
    u8 count;
    u8 pad_02;
    u16 mode;
    u8 entries[1];
} Fn800D5E78Table;

typedef struct Fn800D5E78State {
    u8 pad_00[0x1C];
    float current_1C;
    u8 pad_20[0x1DC];
    s16 index_1FC;
    s16 frame_1FE;
    u8 pad_200[0x4C];
    float target_24C;
    u8 pad_250[0x0C];
    GuestPtr table_25C;
} Fn800D5E78State;

typedef struct Fn800D5F94Entry {
    s16 resource;
    s16 frame;
    u32 word_04;
} Fn800D5F94Entry;

typedef struct Fn800D5F94Table {
    s16 count;
    u16 mode;
    Fn800D5F94Entry entries[1];
} Fn800D5F94Table;

typedef struct Fn800D5F94Resource {
    u8 pad_00[0x0C];
    GuestPtr value;
} Fn800D5F94Resource;

typedef struct Fn800D5F94Slot {
    u8 pad_00[8];
    GuestPtr resource;
} Fn800D5F94Slot;

typedef struct Fn800D5F94State {
    u8 pad_000[0x100];
    GuestPtr root;
    u8 pad_104[0xFC];
    s16 index;
    s16 frame;
    u8 pad_204[0x38];
    s32 value;
    u8 pad_240[0x20];
    GuestPtr table;
} Fn800D5F94State;

typedef struct Fn800D6088Allocation {
    void* first_00;
    void* second_04;
    u16* values_08;
    int count_0C;
    float floats_10[8];
    u16 second_30[8];
    u16 values_40[8];
} Fn800D6088Allocation;

typedef struct Fn800D6088Owner {
    char pad_00[0x268];
    GuestPtr allocation_268;
} Fn800D6088Owner;

typedef struct Fn800D6138Record {
    u8 value_03;
    u8 value_02;
    u8 value_01;
    u8 pad_00;
    short count_06;
    u16 flags_04;
    u8 value_0B;
    u8 value_0A;
    u8 value_09;
    u8 pad_08;
    u32 value_0C;
} Fn800D6138Record;

typedef struct Fn800D6138State {
    u8 pad_000[0x20];
    f32 value_020;
    f32 value_024;
    f32 value_028;
    u8 pad_02C[0x8];
    u32 mode_034;
    u8 pad_038[0x150];
    u32 flags_188;
    u8 pad_18C[0x78];
    short active_204;
    u16 value_206;
    u8 pad_208[0x48];
    f32 value_250;
    f32 value_254;
    f32 value_258;
    u8 pad_25C[0x8];
    GuestPtr record_264;
} Fn800D6138State;

typedef struct Fn800D6240Record {
    u8 count_03;
    u8 height_02;
    char pad_00[0x2];
    s16 intensity_06;
    s16 value_04;
} Fn800D6240Record;

typedef struct Fn800D6240State {
    char pad_000[0x1C];
    f32 height_01C;
    char pad_020[0x168];
    u32 flags_188;
    char pad_18C[0x70];
    s16 active_1FC;
    s16 value_1FE;
    char pad_200[0x4C];
    f32 intensity_24C;
    char pad_250[0xC];
    GuestPtr record_25C;
} Fn800D6240State;

typedef struct Fn800D62DCEntry {
    s16 resource_index_02;
    s16 field_00;
    u32 field_04;
} Fn800D62DCEntry;

typedef struct Fn800D62DCRecord {
    s16 count_02;
    u16 flags_00;
    Fn800D62DCEntry entries_04[1];
} Fn800D62DCRecord;

typedef struct Fn800D62DCResource {
    char pad_00[0xC];
    GuestPtr value_0C;
} Fn800D62DCResource;

typedef struct Fn800D62DCResourceEntry {
    char pad_00[0x8];
    GuestPtr resource_08;
} Fn800D62DCResourceEntry;

typedef struct Fn800D62DCState {
    char pad_000[0x34];
    int mode_034;
    char pad_038[0xC8];
    GuestPtr resources_100;
    char pad_104[0x84];
    u32 flags_188;
    char pad_18C[0x74];
    s16 active_200;
    s16 count_202;
    char pad_204[0x38];
    u32 resource_value_23C;
    char pad_240[0x20];
    GuestPtr record_260;
} Fn800D62DCState;

typedef struct Fn800D6390ResourceEntry {
    u8 pad_00[0x20];
    GuestPtr field_20;
} Fn800D6390ResourceEntry;

typedef struct Fn800D6390State {
    u8 pad_000[0x1C];
    float value_01C;
    float value_020;
    float value_024;
    float value_028;
    u8 pad_02C[0xD4];
    GuestPtr resource_100;
    u8 pad_104[0x84];
    u32 flags_188;
    u8 pad_18C[0x3C];
    GuestPtr entry_1C8;
    u8 pad_1CC[0x9C];
    GuestPtr allocation_268;
} Fn800D6390State;

typedef struct Fn800D6390Object {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[6];
    float value_020;
    Fn800D6390State *state_24;
} Fn800D6390Object;

typedef struct Fn800D6580Vec {
    f32 x;
    f32 y;
    f32 z;
} Fn800D6580Vec;

typedef struct Fn800D6580Context {
    char pad_00[0x38];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
} Fn800D6580Context;

typedef struct Fn800D6580Node {
    char pad_00[0x04];
    unsigned int link_04 /* guest address: struct Fn800D6580Node * */;
    char pad_08[0x0E];
    s16 rank_16;
    unsigned int position_18 /* guest address: Fn800D6580Vec * */;
} Fn800D6580Node;

_Static_assert(__builtin_offsetof(Fn800D59CCState, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D59CCState, index_200) == 0x200, "actor +0x200 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D59CCState, resource_23c) == 0x23C, "actor texture id is retail +0x23C");
_Static_assert(__builtin_offsetof(Fn800D59CCState, table_260) == 0x260, "actor frame table slot is retail +0x260");
_Static_assert(__builtin_offsetof(Fn800D59CCState, allocation_268) == 0x268, "actor quad slot is retail +0x268");
_Static_assert(sizeof(Fn800D59CCState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D5CF4Table, mode) == 0x06 && __builtin_offsetof(Fn800D5CF4Table, entries) == 0x08 &&
                   __builtin_offsetof(Fn800D5CF4Entry, x) == 0x02,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in the host-order table");
_Static_assert(__builtin_offsetof(Fn800D5CF4State, index_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5CF4State, target_x_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5CF4State, table_264) == 0x264, "actor colour table slot is retail +0x264");
_Static_assert(sizeof(Fn800D5CF4State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D5E78Table, mode) == 0x02 && __builtin_offsetof(Fn800D5E78Table, entries) == 0x04,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in the host-order table");
_Static_assert(__builtin_offsetof(Fn800D5E78State, index_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5E78State, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5E78State, table_25C) == 0x25C, "actor alpha table slot is retail +0x25C");
_Static_assert(sizeof(Fn800D5E78State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D5F94Table, mode) == 0x02 && __builtin_offsetof(Fn800D5F94Entry, frame) == 0x02,
               "retail halfwords sit at offset ^ 2 in the host-order table");
_Static_assert(sizeof(Fn800D5F94Slot) == 0xC, "texture name records are 12 bytes");
_Static_assert(__builtin_offsetof(Fn800D5F94Resource, value) == 0x0C, "cache record +0x0C keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5F94State, root) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Fn800D5F94State, index) == 0x200, "actor +0x200 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D5F94State, value) == 0x23C, "actor texture id is retail +0x23C");
_Static_assert(__builtin_offsetof(Fn800D5F94State, table) == 0x260, "actor texture table slot is retail +0x260");
_Static_assert(sizeof(Fn800D5F94State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6088Owner, allocation_268) == 0x268, "actor quad slot is retail +0x268");
_Static_assert(sizeof(Fn800D6088Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6138Record, value_01) == 0x02 &&
                   __builtin_offsetof(Fn800D6138Record, flags_04) == 0x06 &&
                   __builtin_offsetof(Fn800D6138Record, value_09) == 0x0A &&
                   __builtin_offsetof(Fn800D6138Record, value_0C) == 0x0C,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(Fn800D6138State, mode_034) == 0x34, "actor +0x34 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6138State, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6138State, active_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6138State, value_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6138State, record_264) == 0x264, "actor colour table slot is retail +0x264");
_Static_assert(sizeof(Fn800D6138State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6240Record, height_02) == 0x01 &&
                   __builtin_offsetof(Fn800D6240Record, value_04) == 0x06,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(Fn800D6240State, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6240State, active_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6240State, intensity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6240State, record_25C) == 0x25C, "actor alpha table slot is retail +0x25C");
_Static_assert(sizeof(Fn800D6240State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D62DCRecord, flags_00) == 0x02 &&
                   __builtin_offsetof(Fn800D62DCRecord, entries_04) == 0x04 && sizeof(Fn800D62DCEntry) == 8,
               "retail halfwords sit at offset ^ 2 in the host-order table");
_Static_assert(sizeof(Fn800D62DCResourceEntry) == 0xC, "texture name records are 12 bytes");
_Static_assert(__builtin_offsetof(Fn800D62DCResource, value_0C) == 0x0C, "cache record +0x0C keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D62DCState, resources_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Fn800D62DCState, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D62DCState, active_200) == 0x200, "actor +0x200 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D62DCState, resource_value_23C) == 0x23C, "actor texture id is retail +0x23C");
_Static_assert(__builtin_offsetof(Fn800D62DCState, record_260) == 0x260, "actor texture table slot is retail +0x260");
_Static_assert(sizeof(Fn800D62DCState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6390ResourceEntry, field_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(Fn800D6390State, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Fn800D6390State, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(Fn800D6390State, entry_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Fn800D6390State, allocation_268) == 0x268, "actor quad slot is retail +0x268");
_Static_assert(sizeof(Fn800D6390State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Fn800D6390Object, status_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Fn800D6390Object, value_020) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(Fn800D6390Object, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern s32 lbl_802B1590[4];
extern char overlay_actor_commands[];
extern Fn800D59CCFlatVertex coloured_strip_vertices[4];
extern Fn800D59CCTexturedVertex sprite_vertices[4];
extern Fn800D6580Context *player_actor;
extern float lbl_803494F0;

extern void route_task_release_models(Fn800D6390Object *object);
extern int object_textures_register(Fn800D6390State *state);
extern void object_commands_dispatch(Fn800D6390Object *object, void *resource, int mode);
extern int actor_poll_sync_record(Fn800D6390State *state);
extern void draw_context_copy_current(void *context);
extern int draw_context_pop(void *destination);
extern int draw_context_push(void *context);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list0(void *allocation);
extern void* arena_allocate_list0(int size);
extern void primitive_coloured_strip_2d(void *vertices, s32 count, s32 mode);
extern void primitive_textured_strip_2d(void *vertices, s32 count, s32 mode);
extern void render_set_texture_filter(s32 value);
extern void render_texture_bind_by_key(u32 resource);

void overlay_actor_draw_quad(Fn800D59CCState *state);
u8 overlay_step_colour_table(Fn800D5CF4State* state);
u8 overlay_step_alpha_table(Fn800D5E78State* state);
u8 overlay_step_texture_table(Fn800D5F94State *state);
void overlay_allocate_quad(Fn800D6088Owner* owner);
int overlay_attach_colour_table(void* context, Fn800D6138State* state, Fn800D6138Record* record, int index);
int overlay_attach_alpha_table(void *context, Fn800D6240State *state, Fn800D6240Record *record, int index);
int overlay_attach_texture_table(void* context, Fn800D62DCState* state, Fn800D62DCRecord* record, int index);
void overlay_actor_task(Fn800D6390Object *object);
void route_nodes_order_by_distance(Fn800D6580Node *first, Fn800D6580Node *second);

/* --- 0x800D59CC: draw a screen-overlay actor's quad --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its frame table
 * (+0x260) and quad (+0x268) slots hold guest addresses (guest.h); the quad
 * (overlay_allocate_quad's block) keeps its host view. The +0x23C texture id is a u32, passed
 * as the u32 that render_texture_bind_by_key's override takes. The colour word is packed from the
 * four channel bytes (alpha first) rather than read through them, which on a
 * little-endian host put the alpha in blue. The frame table is a command payload in the
 * record's parameter list (overlay_attach_texture_table), in host order by words (model_data.c), so its
 * flags halfword (retail +0x00) is read at host +0x02, where the word's conversion
 * puts it.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); "Packed color conversion and equality contracts"; Decision
 * 0008 and Decision 0009 (actor layout).
 *
 * Skips a fully transparent overlay. With flag 1 (textured), returns without a
 * texture id, binds it and takes the depth from the frame table's current entry;
 * otherwise uses the default depth untextured. Colours the quad from +0x1C..+0x28,
 * sets the colour mask from +0x2C..+0x34 and draws the quad's four corners.
 */

/* skies: host order by words; retail {u16 flags; s16 count} at +0x00/+0x02 are at
 * host +0x02/+0x00. */

/*
 * overlay_actor_draw_quad: draws a screen-overlay actor's quad.
 *
 * Game: full-screen or screen-space overlays placed by field records (the actor's quad,
 *   overlay_allocate_quad's block), faded and optionally textured.
 * In: the actor (0x270-byte payload): colour channels +0x1C..+0x28, colour mask +0x2C..+0x34,
 *   texture id +0x23C, frame table +0x260 (flags halfword), quad +0x268.
 * Out: nothing.
 * Side effects: skips a fully transparent overlay; with flag 1 binds the texture
 *   (render_texture_bind_by_key) and takes the depth from the frame table's entry; sets the colour mask and
 *   draws the quad's four corners in the packed ARGB colour.
 * Confirmed: read from code; found by the caller sweep from the quad emitters in the third
 *   round of the colour hunt; docs/lessons/argb-colour-producers.md.
 */
void overlay_actor_draw_quad(Fn800D59CCState *state) {
    Fn800D59CCAllocation *allocation;
    u8 indices[4];
    s32 index_words[4];
    u32 color;
    f32 depth;
    s32 mode;
    s32 textured;
    s32 i;

    index_words[0] = lbl_802B1590[0];
    index_words[1] = lbl_802B1590[1];
    index_words[2] = lbl_802B1590[2];
    index_words[3] = lbl_802B1590[3];

    if (0.0f >= state->channels[0]) {
        return;
    }

    allocation = (Fn800D59CCAllocation *)HOST(state->allocation_268);

    if ((state->flags_188 & 1) != 0) {
        Fn800D59CCEntry *entry;
        if (state->resource_23c == 0xFFFFFFFF) return;
        entry = (Fn800D59CCEntry *)((Fn800D59CCTable *)HOST(state->table_260) + 1);
        entry += state->index_200;
        render_texture_bind_by_key(state->resource_23c);
        depth = screen_depth_map_range(entry->depth);
        mode = (((Fn800D59CCTable *)HOST(state->table_260))->flags & 0x4000) == 0;
        textured = 1;
    } else {
        depth = screen_depth_map_range(-1.0f);
        mode = 1;
        textured = 0;
    }

    indices[0] = (u8)state->channels[0];
    indices[1] = (u8)state->channels[1];
    indices[2] = (u8)state->channels[2];
    indices[3] = (u8)state->channels[3];
    /* skies: retail reads the four bytes (alpha, red, green, blue) as one word; build
     * that word, since the host's view of the bytes puts the alpha in blue. */
    color = (u32)indices[0] << 24 | (u32)indices[1] << 16 | (u32)indices[2] << 8 | indices[3];
    {
        u32 *colors = allocation->colors;
        colors[0] = color;
        colors[1] = color;
        colors[2] = color;
        colors[3] = color;
    }

    {
        u32 context[10];
        draw_context_copy_current(context);
        context[7] = *(u32 *)((u8 *)state + 0x30);
        context[8] = *(u32 *)((u8 *)state + 0x34);
        context[9] = *(u32 *)((u8 *)state + 0x2c);
        draw_context_push(context);
    }

    if (textured != 0) render_set_texture_filter(0x2000);
    if (textured != 0) {
        Fn800D59CCTexturedVertex *vertex = sprite_vertices;
        for (i = 0; i < 4; i++) {
            s32 index_value = index_words[i];
            vertex->x = allocation->positions[index_value * 2];
            vertex->y = allocation->positions[index_value * 2 + 1];
            vertex->z = depth;
            vertex->u = (f32)allocation->texcoords[index_value * 2] *
                        0.003921569f;
            vertex->v = (f32)allocation->texcoords[index_value * 2 + 1] *
                        0.003921569f;
            vertex->color = allocation->colors[index_value];
            vertex++;
        }
        primitive_textured_strip_2d(sprite_vertices, 4, mode);
    } else {
        Fn800D59CCFlatVertex *vertex = coloured_strip_vertices;
        for (i = 0; i < 4; i++) {
            s32 index_value = index_words[i];
            vertex[i].x = allocation->positions[index_value * 2];
            vertex[i].y = allocation->positions[index_value * 2 + 1];
            vertex[i].z = depth;
            vertex[i].color = allocation->colors[index_value];
        }
        primitive_coloured_strip_2d(coloured_strip_vertices, 4, mode);
    }

    draw_context_pop(0);
}

/* --- 0x800D5CF4: step an overlay actor's colour table --- */

#define TABLE_800D5CF4(state) ((Fn800D5CF4Table*)HOST((state)->table_264))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its colour
 * table slot (+0x264) holds a guest address (guest.h), read through HOST(). The table
 * is a command payload in the record's parameter list (overlay_attach_colour_table), in host order by
 * words (model_data.c), so its bytes and halfwords are declared where each word's
 * conversion puts them (bytes at offset ^ 3, halfwords at offset ^ 2).
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * On the last frame of an entry takes its target colour and moves to the next entry
 * (holding, wrapping or holding by the table's mode, which it returns at the end);
 * otherwise eases the colour (+0x20..+0x28) toward the target.
 */

/* skies: host order by words; retail bytes +0x01/+0x02/+0x03 are at host
 * +0x02/+0x01/+0x00. */

/* skies: retail {u16 mode; s16 count} at +0x04/+0x06 are at host +0x06/+0x04. */

u8 overlay_step_colour_table(Fn800D5CF4State* state) {
    Fn800D5CF4Entry* entry;
    u8 result = 0;

    if (state->frame_206 <= 1) {
        state->current_x_20 = state->target_x_250;
        state->current_y_24 = state->target_y_254;
        state->current_z_28 = state->target_z_258;
        entry = TABLE_800D5CF4(state)->entries;
        state->index_204 = state->index_204 + 1;
        if (TABLE_800D5CF4(state)->count <= state->index_204) {
            result = (u8)TABLE_800D5CF4(state)->mode;
            switch (result) {
            case 1:
                state->index_204 = TABLE_800D5CF4(state)->count - 1;
                break;
            case 2:
                state->index_204 = 0;
                break;
            case 3:
                state->index_204 = TABLE_800D5CF4(state)->count - 1;
                break;
            }
        }

        entry += state->index_204;
        state->target_x_250 = (float)entry->x;
        state->target_y_254 = (float)entry->y;
        state->target_z_258 = (float)entry->z;
        state->frame_206 = entry->frame;
    } else {
        float frame = (float)state->frame_206;
        state->current_x_20 += (state->target_x_250 - state->current_x_20) / frame;
        state->current_y_24 += (state->target_y_254 - state->current_y_24) / frame;
        state->current_z_28 += (state->target_z_258 - state->current_z_28) / frame;
        state->frame_206 = state->frame_206 - 1;
    }

    return result;
}

/* --- 0x800D5E78: step an overlay actor's alpha table --- */

#define TABLE_800D5E78(state) ((Fn800D5E78Table*)HOST((state)->table_25C))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its alpha
 * table slot (+0x25C) holds a guest address (guest.h), read through HOST(). The table
 * is a command payload in the record's parameter list (overlay_attach_alpha_table), in host order by
 * words (model_data.c), so its bytes and halfwords are read where each word's
 * conversion puts them (bytes at offset ^ 3, halfwords at offset ^ 2).
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * On the last frame of an entry takes its target alpha and moves to the next entry
 * (by the table's mode, which it returns at the end); otherwise eases the alpha
 * (+0x1C) toward the target.
 */

/* skies: host order by words; retail {u16 mode; u8; u8 count} at +0x00/+0x02/+0x03
 * are at host +0x02/+0x01/+0x00. */

u8 overlay_step_alpha_table(Fn800D5E78State* state) {
    u8* entry;
    u8 result = 0;

    if (state->frame_1FE <= 1) {
        state->current_1C = state->target_24C;
        entry = TABLE_800D5E78(state)->entries;
        state->index_1FC = state->index_1FC + 1;
        if (state->index_1FC >= (s16)TABLE_800D5E78(state)->count) {
            result = (u8)TABLE_800D5E78(state)->mode;
            switch (result) {
            case 1:
                state->index_1FC = TABLE_800D5E78(state)->count - 1;
                break;
            case 2:
                state->index_1FC = 0;
                break;
            case 3:
                state->index_1FC = TABLE_800D5E78(state)->count - 1;
                break;
            }
        }

        entry += state->index_1FC << 2;
        /* skies: an entry's retail {s16 frame; s16 alpha} are at host +0x02/+0x00. */
        state->target_24C = (float)(*(s16*)(entry + 0) & 0xFF);
        state->frame_1FE = *(s16*)(entry + 2);
    } else {
        state->current_1C +=
            (state->target_24C - state->current_1C) / (float)state->frame_1FE;
        state->frame_1FE = state->frame_1FE - 1;
    }

    return result;
}

/* --- 0x800D5F94: step an overlay actor's texture table --- */

#define TABLE_800D5F94(state) ((Fn800D5F94Table *)HOST((state)->table))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its texture
 * list (+0x100) and texture table (+0x260) slots hold guest addresses (guest.h).
 * The texture list, its 12-byte name records and their cache records keep their
 * retail layout (texture_cache_register_list): the list's entry word, the record's resource word
 * and the cache record's +0x0C word are guest addresses too. +0x23C is the u32
 * texture id. The table is a command payload in the record's parameter list
 * (overlay_attach_texture_table), in host order by words (model_data.c), so its halfwords are declared
 * where each word's conversion puts them (offset ^ 2).
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * On the last frame of an entry moves to the next entry (by the table's mode, which
 * it returns at the end), takes its frame count and, for a texture index, the id of
 * that texture's cache record (-1 for none).
 */

/* skies: host order by words; retail {s16 frame; s16 resource} at +0x00/+0x02 are
 * at host +0x02/+0x00. */

/* skies: retail {u16 mode; s16 count} at +0x00/+0x02 are at host +0x02/+0x00. */

u8 overlay_step_texture_table(Fn800D5F94State *state)
{
    Fn800D5F94Entry *entry;
    u8 result = 0;

    if (state->frame <= 1) {
        Fn800D5F94Entry *resourceEntry;

        entry = TABLE_800D5F94(state)->entries;
        state->index = state->index + 1;
        if (TABLE_800D5F94(state)->count <= state->index) {
            result = (u8)TABLE_800D5F94(state)->mode;
            switch (result) {
            case 1:
                state->index = TABLE_800D5F94(state)->count - 1;
                break;
            case 2:
                state->index = 0;
                break;
            case 3:
                state->index = TABLE_800D5F94(state)->count - 1;
                break;
            }
        }

        state->frame = entry[state->index].frame;
        resourceEntry = TABLE_800D5F94(state)->entries;
        resourceEntry += state->index;
        if (resourceEntry->resource >= 0) {
            s16 resource = resourceEntry->resource;
            u8 *root = (u8 *)HOST(*(GuestPtr *)HOST(state->root));
            Fn800D5F94Resource *object =
                (Fn800D5F94Resource *)HOST(((Fn800D5F94Slot *)(root + resource * 12))->resource);
            state->value = *(s32 *)HOST(object->value);
        } else {
            state->value = -1;
        }
    } else {
        state->frame = state->frame - 1;
    }

    return result;
}

/* --- 0x800D6088: allocate an overlay actor's quad --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its quad slot
 * (+0x268) holds a guest address (guest.h). The quad keeps its host view, whose
 * three array pointers and count take 0x1C bytes: retail's arrays at
 * +0x10/+0x30/+0x40 would overlap the pointers, so the arrays are the view's own
 * members and the block is allocated at the view's size (0x60) instead of 0x50.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (actor layout).
 *
 * Points the quad at its corner positions (the unit square from +-1), colours and
 * texture coordinates (0/255), four corners.
 */

void overlay_allocate_quad(Fn800D6088Owner* owner) {
    Fn800D6088Allocation* allocation = arena_allocate_list0(sizeof(Fn800D6088Allocation));

    owner->allocation_268 = GUEST(allocation);
    if (allocation != 0) {
        float* first = allocation->floats_10;
        u16* second = allocation->second_30;
        u16* values = allocation->values_40;

        allocation->first_00 = first;
        allocation->second_04 = second;
        allocation->values_08 = values;
        allocation->count_0C = 4;
        first[1] = 0.0f;
        first[0] = 0.0f;
        values[1] = 0;
        values[0] = 0;
        first[2] = 0.0f;
        first[3] = 480.0f;
        values[2] = 0;
        values[3] = 255;
        first[4] = 640.0f;
        first[5] = 480.0f;
        values[5] = 255;
        values[4] = 255;
        first[6] = 640.0f;
        first[7] = 0.0f;
        values[6] = 255;
        values[7] = 0;
    }
}

/* --- 0x800D6138: screen-overlay command 4 of overlay_actor_commands: attach the colour table --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail
 * layout, so its colour table slot (+0x264) holds a guest address (guest.h): the
 * command payload, which lies in the field record's parameter list (MEM1 file data),
 * is stored with GUEST(), as overlay_step_colour_table reads it. The decomp's 8-byte pointer store
 * would overwrite the quad slot +0x268. The payload is in host order by words
 * (model_data.c), so its bytes and halfwords are declared where each word's conversion
 * puts them (bytes at offset ^ 3, halfwords at offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the command length matches a two-word header plus `count` two-word entries,
 * stores the table at +0x264, starts at entry 0, sets the mode word +0x34 to 6 (10
 * with flag 0x8000), takes the current colour (+0x20..+0x28) from the header's bytes
 * +0x01..+0x03 and the target colour (+0x250..+0x258) and frame count (+0x206) from
 * entry 0, sets flag 4 at +0x188 and returns 1; otherwise returns 0.
 */

/* skies: host order by words; retail bytes +0x00..+0x03 (and +0x08..+0x0B) are at
 * host +0x03..+0x00 (and +0x0B..+0x08), retail halfwords +0x04/+0x06 at host
 * +0x06/+0x04. */

int overlay_attach_colour_table(void* context, Fn800D6138State* state,
                Fn800D6138Record* record, int index) {
    short requested = index;
    int result = 0;
    int mode;

    index = ((record->count_06 - 1) * 8 + 0x10) / 4;
    if (index == requested) {
        state->record_264 = GUEST(record);
        state->active_204 = 0;
        mode = 6;
        if ((record->flags_04 & 0x8000) != 0) {
            mode = 10;
        }
        state->mode_034 = mode;
        state->value_020 = (f32)record->value_01;
        state->value_024 = (f32)record->value_02;
        state->value_028 = (f32)record->value_03;
        state->value_250 = (f32)record->value_09;
        state->value_254 = (f32)record->value_0A;
        state->value_258 = (f32)record->value_0B;
        state->value_206 = record->value_0C;
        state->flags_188 |= 4;
        result = 1;
    }
    return result;
}

/* --- 0x800D6240: screen-overlay command 3 of overlay_actor_commands: attach the alpha table --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail
 * layout, so its alpha table slot (+0x25C) holds a guest address (guest.h): the command
 * payload, which lies in the field record's parameter list (MEM1 file data), is stored
 * with GUEST(), as overlay_step_alpha_table reads it. The decomp's 8-byte pointer store would
 * overwrite the texture table slot +0x260. The payload is in host order by words
 * (model_data.c), so its bytes and halfwords are declared where each word's conversion
 * puts them (bytes at offset ^ 3, halfwords at offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the command length matches a one-word header plus `count` one-word entries,
 * stores the table at +0x25C, starts at entry 0, takes the current alpha (+0x1C) from
 * the header's +0x02 byte and the target alpha (+0x24C, low byte) and frame count
 * (+0x1FE) from entry 0, sets flag 2 at +0x188 and returns 1; otherwise returns 0.
 */

/* skies: host order by words; retail bytes +0x02/+0x03 are at host +0x01/+0x00 and
 * retail halfwords +0x04/+0x06 at host +0x06/+0x04. */

int overlay_attach_alpha_table(void *context, Fn800D6240State *state,
                Fn800D6240Record *record, int index)
{
    s16 requested = index;
    int result = 0;

    index = ((record->count_03 - 1) * 4 + 8) / 4;
    if (index == requested) {
        state->record_25C = GUEST(record);
        state->active_1FC = 0;
        result = 1;
        state->height_01C = (f32)record->height_02;
        state->intensity_24C = (f32)(record->intensity_06 & 0xFF);
        state->value_1FE = record->value_04;
        state->flags_188 |= 2;
    }

    return result;
}

/* --- 0x800D62DC: screen-overlay command 2 of overlay_actor_commands: attach the texture table --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its
 * retail layout, so its texture list (+0x100) and texture table (+0x260) slots hold
 * guest addresses (guest.h): the command payload, which lies in the field record's
 * parameter list (MEM1 file data), is stored with GUEST(), as overlay_step_texture_table and
 * overlay_actor_draw_quad read it. The decomp's 8-byte texture list pointer moved every later
 * field by 4. The texture list, its 12-byte name records and their cache records keep
 * their retail layout (texture_cache_register_list), read as overlay_step_texture_table reads them: the list's entry
 * word, the record's resource word and the cache record's +0x0C word are guest
 * addresses too. The payload is in host order by words (model_data.c), so its
 * halfwords are declared where each word's conversion puts them (offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the command length matches a one-word header plus `count` two-word entries,
 * stores the table at +0x260, sets the mode word +0x34 to 6 (10 with flag 0x8000),
 * starts at entry 0 with its frame count (+0x202) and, for a texture index, the id of
 * that texture's cache record (+0x23C; -1 for none), sets flag 1 at +0x188 and returns
 * 1; otherwise returns 0.
 */

/* skies: host order by words; retail {s16 frame; s16 resource} at +0x00/+0x02 of an
 * entry are at host +0x02/+0x00. */

/* skies: retail {u16 flags; s16 count} at +0x00/+0x02 are at host +0x02/+0x00. */

int overlay_attach_texture_table(void* context, Fn800D62DCState* state,
                 Fn800D62DCRecord* record, int index) {
    s16 requested = index;
    int result = 0;
    Fn800D62DCEntry* entries;
    Fn800D62DCResourceEntry* resource_entries;
    Fn800D62DCResource* resource;
    s16 resource_index;

    index = ((record->count_02 - 1) * 8 + 0xC) / 4;
    if (index == requested) {
        state->record_260 = GUEST(record);
        result = 6;
        if ((record->flags_00 & 0x8000) != 0) {
            result = 10;
        }
        state->mode_034 = result;
        state->active_200 = 0;
        state->count_202 = record->entries_04[0].field_00;

        entries = ((Fn800D62DCRecord*)HOST(state->record_260))->entries_04;
        entries += state->active_200;
        resource_index = entries->resource_index_02;
        if (resource_index >= 0) {
            resource_entries = (Fn800D62DCResourceEntry*)HOST(*(GuestPtr*)HOST(state->resources_100));
            resource = (Fn800D62DCResource*)HOST(
                ((Fn800D62DCResourceEntry*)((char*)resource_entries + resource_index * 0xC))->resource_08);
            state->resource_value_23C = *(u32*)HOST(resource->value_0C);
        } else {
            state->resource_value_23C = -1;
        }

        state->flags_188 |= 1;
        result = 1;
    }
    return result;
}

/* --- 0x800D6390: the screen-overlay actor task --- */

/*
 * Departure from the decomp: the
 * task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload) keeps
 * its retail layout, so its texture list (+0x100), record (+0x1C8) and quad
 * (+0x268) slots hold guest addresses (guest.h); the texture list is copied from
 * the record's +0x20 as it is.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * docs/override-changes.md); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Takes the record's texture list (dropped unless object_textures_register accepts it), clears
 * the colour, allocates the quad (overlay_allocate_quad) and waits on the script
 * (actor_poll_sync_record); once started runs the record's commands (overlay_actor_commands) and then,
 * while the script runs, draws the overlay and steps its texture, alpha and colour
 * tables by flags 1/2/4, going back to waiting when one ends. On exit frees the
 * quad and releases the task.
 */

void overlay_actor_task(Fn800D6390Object *object) {
    int active;
    Fn800D6390State *state;
    Fn800D6390State *task;
    int result;
    float initial_value;

    state = object->state_24;
    task = state;

    switch (object->status_19) {
    case 0:
        state->resource_100 = ((Fn800D6390ResourceEntry *)HOST(state->entry_1C8))->field_20;
        if (!object_textures_register(state)) {
            state->resource_100 = 0;
        }
        initial_value = lbl_803494F0;
        state->value_028 = initial_value;
        state->value_024 = initial_value;
        state->value_020 = initial_value;
        state->value_01C = initial_value;
        overlay_allocate_quad(state);
        result = actor_poll_sync_record(state);
        switch (result) {
        case 0:
            object->status_19 = 1;
            break;
        case 1:
            object->status_19 = 2;
            break;
        case 2:
            object->status_19 = 1;
            break;
        default:
            break;
        }
        object->value_020 = -1.0f;
        break;

    case 1:
        if (actor_poll_sync_record(task) == 1) {
            object->status_19 = 2;
        }
        break;

    case 2:
        object_commands_dispatch(object, &overlay_actor_commands, 3);
        object->status_19 = 3;
        /* fall through */
    case 3:
    {
        result = actor_poll_sync_record(task);
        if (result != 2) {
            active = 1;
            overlay_actor_draw_quad(task);
            if ((task->flags_188 & 1) != 0 && overlay_step_texture_table(task) == 3) {
                active = 0;
            }
            if ((task->flags_188 & 2) != 0 && overlay_step_alpha_table(task) == 3) {
                active = 0;
            }
            if ((task->flags_188 & 4) != 0 && overlay_step_colour_table(task) == 3) {
                active = 0;
            }
            if (!active) {
                object->status_19 = 1;
            }
        } else {
            object->status_19 = 1;
        }
        break;
    }

    case 0xFE:
        break;
    default:
        if (task->allocation_268 != 0) {
            arena_free_list0(HOST(task->allocation_268));
        }
        route_task_release_models(object);
        break;
    }
}

/* --- 0x800D6580: order two route nodes by distance from the player --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void route_nodes_order_by_distance(Fn800D6580Node *first, Fn800D6580Node *second)
{
    Fn800D6580Vec *first_position = ((Fn800D6580Vec *)skies_host_address(first->position_18));
    Fn800D6580Context *context = player_actor;
    Fn800D6580Vec *second_position;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 first_distance;
    f32 second_distance;

    dy = first_position->y - context->y_3C;
    dx = first_position->x - context->x_38;
    dz = first_position->z - context->z_40;
    first_distance = dx * dx + dy * dy + dz * dz;

    second_position = ((Fn800D6580Vec *)skies_host_address(second->position_18));
    dy = second_position->y - context->y_3C;
    dx = second_position->x - context->x_38;
    dz = second_position->z - context->z_40;
    second_distance = dx * dx + dy * dy + dz * dz;

    if (first_distance > second_distance) {
        first->rank_16 = 1;
        second->rank_16 = 2;
        first->link_04 = skies_guest_address(second);
    } else {
        first->rank_16 = 2;
        second->rank_16 = 1;
        second->link_04 = skies_guest_address(first);
    }
}
#pragma STDC FP_CONTRACT OFF
