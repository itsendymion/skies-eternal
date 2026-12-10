/*
 * shop_exchange: the shop's item exchange menu.
 */

#include "guest.h"
#include "task.h"
#include "sprite.h"
#include "panel_record.h"
#include "pad_record.h"
#include "game_progress.h"

typedef signed char s8;

typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct Item { s8 stage; u8 reserved; s16 id; s16 order; } Item;

typedef struct List { u8 pad_00[4]; u16 pages; u16 count; Item items[90]; } List;

typedef struct Cursor { u8 pad_00[0x18]; u16 page; u16 slot; } Cursor;

typedef struct PageState { u8 pad_00[10]; u16 enabled; u16 frame; } PageState;

typedef struct Widget {
    u8 pad_00[0x24]; u8 *visible; void *visual; u8 pad_2C[4]; Cursor *cursor;
    u8 pad_34[4]; PageState *page_state;
} Widget;

typedef struct State {
    u8 pad_00[3]; u8 mode; u8 pad_04[2]; u16 selected;
    u8 pad_08[0x2E]; u8 flag_36; u8 pad_37[0xE5];
    u32 pending; u32 preview; u32 limit;
    u8 pad_128[0xD8]; GuestPtr notice; GuestPtr first;   /* Widget */
    u8 pad_208[4]; GuestPtr second; u8 pad_210[4];
    GuestPtr panel; GuestPtr selector; u8 pad_21C[0x1C]; GuestPtr detail;
} State;

typedef struct Owner {
    u8 pad_00[0x19]; u8 mode; u8 pad_1A[0xA]; State *state;
    u8 pad_28[4]; List *list;
} Owner;

typedef struct Rank { u8 pad_00[14]; u8 high; u8 low; u8 pad_10[24]; } Rank;

typedef struct Messages { void *unused; void *available; void *ranked; void *low; } Messages;

typedef struct Fn801BA9CCVisual {
    u8 pad_00[0x04];
    f32 x_04;
    u8 pad_08[0x4E];
    s16 field_56;
} Fn801BA9CCVisual;

typedef struct Fn801BA9CCCursor {
    u8 pad_00[0x18];
    u16 page_18;
    u16 row_1a;
} Fn801BA9CCCursor;

typedef struct Fn801BA9CCExtra {
    u8 pad_00[0x0A];
    u16 field_0a;
    u16 field_0c;
} Fn801BA9CCExtra;

typedef struct Fn801BA9CCObject {
    u8 pad_00[0x24];
    u8 *flag_24;
    Fn801BA9CCVisual *visual_28;
    u8 pad_2c[0x04];
    Fn801BA9CCCursor *cursor_30;
    u8 pad_34[0x04];
    Fn801BA9CCExtra *extra_38;
} Fn801BA9CCObject;

typedef struct Fn801BA9CCState {
    u8 pad_000[0x03];
    u8 mode_03;
    u8 pad_004[0x02];
    u16 id_06;
    u8 pad_008[0x2E];
    u8 tab_36;
    u8 pad_037[0xE5];
    u32 price_11c;
    s32 remaining_120;
    u32 step_124;
    u8 pad_128[0xD0];
    GuestPtr object_1f8; /* Fn801BA9CCObject */
    u8 pad_1fc[0x04];
    GuestPtr object_200; /* Fn801BA9CCObject */
    u8 pad_204[0x04];
    GuestPtr object_208; /* Fn801BA9CCObject */
    GuestPtr object_20c; /* Fn801BA9CCObject */
    u8 pad_210[0x04];
    GuestPtr object_214; /* Fn801BA9CCObject */
    GuestPtr object_218; /* Fn801BA9CCObject */
    u8 pad_21c[0x14];
    GuestPtr object_230; /* Fn801BA9CCObject */
    GuestPtr object_234; /* Fn801BA9CCObject */
    GuestPtr object_238; /* Fn801BA9CCObject */
} Fn801BA9CCState;

typedef struct Fn801BA9CCItem {
    s8 rank_00;
    s8 unavailable_01;
    s16 id_02;
    u8 pad_04[0x02];
} Fn801BA9CCItem;

typedef struct Fn801BA9CCCatalog {
    u8 pad_00[0x04];
    u16 pages_04;
    u16 count_06;
    Fn801BA9CCItem items[1];
} Fn801BA9CCCatalog;

typedef struct Fn801BA9CCRoot {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1a[0x0A];
    Fn801BA9CCState *state_24;
    u8 pad_28[0x04];
    Fn801BA9CCCatalog *catalog_2c;
} Fn801BA9CCRoot;

typedef struct Fn801BA9CCRankEntry {
    u8 pad_00[0x0E];
    u8 threshold_0e;
    u8 threshold_0f;
    u8 pad_10[0x18];
} Fn801BA9CCRankEntry;

typedef struct Fn801BA9CCItemText {
    void *text_00;
    void *text_04;
    void *text_08;
} Fn801BA9CCItemText;

typedef struct Fn801BC490Visual Fn801BC490Visual;

typedef struct Fn801BC490Object {
    char pad_00[0x30];
    Fn801BC490Visual *field_28;
} Fn801BC490Object;

typedef struct Fn801BC490State {
    char pad_00[3];
    u8 mode_03;
    s16 choice_04;
    char pad_06[0x30];
    u8 field_36;
    char pad_37[0x1C1];
    GuestPtr object_1F8; /* Fn801BC490Object */
    char pad_1FC[0x10];
    GuestPtr object_20C;
} Fn801BC490State;

typedef struct Fn801BC490Root {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x0A];
    Fn801BC490State *state_24;
} Fn801BC490Root;

typedef struct Fn801BC490Loaded {
    char pad_00[4];
    GuestPtr inner_04; /* Fn801BC490LoadedInner[] */
} Fn801BC490Loaded;

typedef struct Fn801BC490LoadedInner {
    char pad_00[0x20];
    GuestPtr handle_20;
} Fn801BC490LoadedInner;

typedef struct Fn801BCAF4Inner {
    u8 pad_000[0x208];
    s32 frame_208;
} Fn801BCAF4Inner;

typedef struct Fn801BCAF4Resource {
    GuestPtr data_00;  /* f32[]: the texture records */
    GuestPtr inner_04; /* Fn801BCAF4Inner: the entries */
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} Fn801BCAF4Resource;

typedef struct Fn801BCAF4Texture {
    u8 pad_00[0x20];
    GuestPtr data_20;
} Fn801BCAF4Texture;

typedef struct Fn801BCAF4Owner {
    u8 pad_00[4];
    GuestPtr texture_04; /* Fn801BCAF4Texture[] */
} Fn801BCAF4Owner;

typedef struct Fn801BCFD0Anim {
    char pad_00[0x1A];
    u16 field_1A;
    char pad_1C[0x0C];
    void *field_28;
    void *field_2C;
    void *field_30;
} Fn801BCFD0Anim;

typedef struct Fn801BCFD0Visual {
    char pad_00[0x56];
    s16 field_56;
} Fn801BCFD0Visual;

typedef struct Fn801BCFD0Object {
    char pad_00[0x24];
    u8 *field_24;
    Fn801BCFD0Visual *field_28;
    Fn801BCFD0Anim *field_2C;
    Fn801BCFD0Anim *field_30;
} Fn801BCFD0Object;

typedef struct Fn801BCFD0State {
    char pad_00[3];
    u8 mode_03;
    s16 choice_04;
    char pad_06[0x30];
    u8 field_36;
    char pad_37[0x1C1];
    GuestPtr object_1F8; /* Fn801BCFD0Object */
    char pad_1FC[8];
    GuestPtr object_204;
    GuestPtr object_208;
    GuestPtr object_20C;
    GuestPtr object_210;
    GuestPtr object_214;
    GuestPtr object_218;
} Fn801BCFD0State;

typedef struct Fn801BCFD0Record {
    char pad_00[0x20];
    GuestPtr textures_20;
} Fn801BCFD0Record;

typedef struct Fn801BCFD0Model {
    char pad_00[4];
    GuestPtr records_04; /* Fn801BCFD0Record[] */
} Fn801BCFD0Model;

typedef struct Fn801BCFD0Root {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x0A];
    Fn801BCFD0State *state_24;
} Fn801BCFD0Root;

_Static_assert(__builtin_offsetof(State, notice) == 0x200, "task word 2 is +0x200");
_Static_assert(__builtin_offsetof(State, detail) == 0x238, "task word 16 is +0x238");
_Static_assert(__builtin_offsetof(Widget, visual) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(Widget, page_state) == 0x50, "a child's +0x38 is task slot 5 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BA9CCState, object_1f8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(Fn801BA9CCState, object_238) == 0x238, "task word 16 is +0x238");
_Static_assert(__builtin_offsetof(Fn801BA9CCObject, visual_28) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BA9CCObject, extra_38) == 0x50, "a child's +0x38 is task slot 5 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BA9CCRoot, catalog_2c) == 0x38, "the catalogue is task slot 2 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BC490Object, field_28) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BC490State, object_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(Fn801BC490State, object_20C) == 0x20C, "task word 5 is +0x20C");
_Static_assert(__builtin_offsetof(Fn801BC490Loaded, inner_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(Fn801BC490LoadedInner, handle_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(Fn801BCAF4Resource, inner_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(Fn801BCAF4Resource, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(Fn801BCAF4Owner, texture_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(Fn801BCAF4Texture, data_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(Fn801BCFD0State, object_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(Fn801BCFD0State, object_218) == 0x218, "task word 8 is +0x218");
_Static_assert(__builtin_offsetof(Fn801BCFD0Object, field_28) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BCFD0Object, field_30) == 0x40, "a child's selector is task slot 3 (task.h)");
_Static_assert(__builtin_offsetof(Fn801BCFD0Model, records_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(Fn801BCFD0Record, textures_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");

extern char lbl_802C398C[];
extern Messages lbl_802ED218[];
extern Rank discovery_entries[];
extern Fn801BA9CCItemText item_texts[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern Fn801BC490Loaded *lbl_803471A0;
extern s16 lbl_803471A4;
extern s16 lbl_803471A6;
extern void *lbl_803471A8;
extern Fn801BCAF4Owner *lbl_803471B4;
extern u16 lbl_803473BC;
extern u8 lbl_803473BE;
extern s32 reset_in_progress;
extern char lbl_8034BB30;
extern char lbl_8034BB38;
extern const float lbl_8034BB68;

extern void screen_rectangle_draw_textured(s16 x0, s32 y0, s16 x1, s32 y1, void *texture, s16 frame, f32 opacity, f32 depth);
extern void list_cursor_reset_display_position(Widget *);
extern Widget *shop_label_window_create(Owner *);
extern Fn801BA9CCObject *shop_icon_window_create(Fn801BA9CCRoot *root);
extern Fn801BA9CCObject *discovery_detail_create_window_task(Fn801BA9CCRoot *root);
extern Fn801BCFD0Object *shop_wanted_list_window_create(Fn801BCFD0Root *root, s32 arg1);
extern Widget *discovery_list_window_create(Owner *, u16);
extern Widget *shop_price_panel_create(Owner *, u16);
extern void menu_draw_cursor_triangle(Widget *);
extern Fn801BCFD0Object *shop_equipment_detail_window_create(Fn801BCFD0Root *root, float arg1);
extern Widget *shop_text_window_create(Owner *, f32);
extern void shop_set_description_text(void *);
extern void shop_panel_draw_indexed_variant(s16 x, s16 y, s16 index);
extern void wanted_list_draw_poster_text(s16 x, s16 y, s16 x1, s16 y1, s16 index);
extern void shop_pay_out_pending_gold(Owner *);
extern void wanted_list_release_resources(void);
extern void wanted_list_load_archive(void);
extern s32 discovery_list_build_sorted(Owner *, Item *, s32, s32);
extern void discovery_list_build_sorted_stage(Fn801BA9CCRoot *root, u8 tab);
extern s32 discovery_entry_text(u16, u16);
extern void shop_counter_set_step(Owner *);
extern void menu_sound_play_replacing(s16);
extern void *menu_sound_play(s16);
extern s32 menu_input_fires(s32, s32);
extern void shop_release_child_visuals(Owner *);
extern void panel_record_set_animation_state(PanelRecord *record, s16, s16);
extern s32 panel_record_is_animating(PanelRecord *record);
extern void panel_record_start_two_axis(PanelRecord *record, u16, u16, f32, f32);
extern void panel_record_start_transition(PanelRecord *record, s32 duration, s32 sound, f32 target);
extern void panel_record_start_y_move(Fn801BC490Visual *visual, s16 arg1, f32 arg2, s32 arg3);
extern void shop_release_child_task_slot(Fn801BA9CCRoot *root, s32 index);
extern void sprite_group_draw_quads_state_default(Fn801BCAF4Resource *resource, s32 arg1, s32 arg2, s32 arg3, f32 depth, f32 a, f32 b, f32 scale);
extern void sprite_group_emit_to_ring_state2(Fn801BCAF4Resource *resource, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
extern Fn801BCAF4Resource *sprite_file_find_group(void *table, s32 index);
extern Fn801BC490Loaded *model_load_with_textures(char *path);
extern void arena_free_list0_clone(void *);
extern void *arena_allocate_counted_flagged_list0(s32, u32);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(u32 color);
extern void text_colour_stack_pop(s32 mode);
extern void text_colour_stack_push(void);
extern void sound_effect_play(s32 arg0, s32 arg1, s32 arg2);
extern void texture_cache_release_list(void *handle, s32 arg1);
extern void texture_cache_register_list(void *handle);
extern void fn_8025CB24(char *dst, char *fmt, ...);
extern void fn_8025F0B0(char *dst, char *suffix);

void shop_item_exchange_menu(Owner *owner);
void shop_buy_menu_task(Fn801BA9CCRoot *root);
void shop_wanted_poster_view(Fn801BC490Root *root);
void shop_draw_command_list_panel(int x_wide, int y_wide, f32 scale, s32 choice, s32 count);
void shop_set_entry_texture_record(SpriteGroup *arg0, s32 arg1);
void shop_wanted_list_choice(Fn801BCFD0Root *root);

/* --- 0x801B9B48: the shop's item exchange menu --- */

#define WIDGET(word) ((Widget *)HOST(word))

#define S (owner->state)

#define BUTTONS (pad_record_table[0]->pressed)

/*
 * Departure from the decomp: the screen
 * state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its retail
 * layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses (guest.h; tasks
 * live in MEM1), stored with GUEST() and read through HOST(); the decomp's view
 * declared 8-byte pointers, putting the words at host +0x200 .. +0x268. The children
 * are tasks with the host header (task.h), whose slots the decomp's child view already
 * reads.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * An 11-mode state machine on the state's mode (+0x03); reset_in_progress forces mode 10. It
 * creates and opens the panel, selector, notice and detail children, moves the
 * selector's cursor over the exchange list's pages, shows the selected entry's message
 * (shop_set_description_text), runs the exchange through the notice and closes and tears the menu
 * down.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A child task named by a state word. */
/* Retail passes a full signed target word; the callee stores its low half. */

static inline Item *selected_item(Owner *owner, int page_wide, int slot_wide) {
    u8 page = (u8)page_wide; u8 slot = (u8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    return &owner->list->items[slot + page * 6];
}
static inline s16 item_id(Owner *owner, int page_wide, int slot_wide) {
    u8 page = (u8)page_wide; u8 slot = (u8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    return owner->list->items[slot + page * 6].id;
}
static inline s32 flag(u32 bit) {
    s32 active = event_flag_bits[bit >> 5] & (1 << (bit & 0x1F));
    return (u32)(-active | active) >> 31;
}
static inline s32 rank(int id_wide) {
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level = lbl_803473BE;
    s8 result;
    if (id == -1) return -1;
    if (level >= 0x18) return -1;
    result = 0;
    if (level >= discovery_entries[id].high) result = 2;
    else if (level >= discovery_entries[id].low) result = 1;
    return result;
}
static inline void *message(int id_wide) {
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 level;
    if (id == -1) return 0;
    if (flag(id + 0xC62)) return 0;
    if (flag(id + 0xBAE)) return lbl_802ED218[lbl_803473BC].available;
    level = rank(id);
    switch (level) {
    case 0: return lbl_802ED218[lbl_803473BC].low;
    case 1: return lbl_802ED218[lbl_803473BC].ranked;
    case 2: return lbl_802ED218[lbl_803473BC].ranked;
    }
    return 0;
}
static inline void rebuild(Owner *owner) {
    Item *temporary = arena_allocate_counted_flagged_list0(1, 0x21C);
    s32 i;
    s32 count;
    for (i = 0; i < 90; i++) {
        temporary[i].id = owner->list->items[i].id = -1;
        temporary[i].stage = owner->list->items[i].stage = -1;
        temporary[i].reserved = owner->list->items[i].reserved = 0;
        temporary[i].order = owner->list->items[i].order = 0;
    }
    count = discovery_list_build_sorted(owner, temporary, 0, 0);
    owner->list->count = count;
    owner->list->pages = count / 6 + (count % 6 != 0);
    arena_free_list0_clone(temporary);
}
void shop_item_exchange_menu(Owner *owner) {
    Item *item;
    s32 i;
    u32 bit;
    if (reset_in_progress != 0) S->mode = 10;
    switch (S->mode) {
    case 0:
        S->flag_36 = 0;
        *WIDGET(S->first)->visible = 1;
        *WIDGET(S->second)->visible = 1;
        S->panel = GUEST(shop_text_window_create(owner, -4450.0f));
        S->selector = GUEST(discovery_list_window_create(owner, 1));
        S->notice = GUEST(shop_price_panel_create(owner, 1));
        S->detail = GUEST(shop_label_window_create(owner));
        rebuild(owner);
        WIDGET(S->selector)->page_state->enabled = owner->list->pages > 1;
        panel_record_start_two_axis(WIDGET(S->panel)->visual, 6, 4, 24.0f, 384.0f);
        panel_record_set_animation_state(WIDGET(S->panel)->visual, 15, 0);
        panel_record_start_transition(WIDGET(S->selector)->visual, 6, -1, 240.0f);
        panel_record_set_animation_state(WIDGET(S->selector)->visual, 15, 2);
        S->mode = 1;
        break;
    case 1:
        if (panel_record_is_animating(WIDGET(S->panel)->visual) != 0 || panel_record_is_animating(WIDGET(S->selector)->visual) != 0) {
            if (!(BUTTONS & 0x100)) break;
            shop_release_child_visuals(owner);
        }
        S->mode = 2;
        break;
    case 2: {
        s32 page;
        s32 slot;
        Widget *widget;
        widget = WIDGET(S->selector);
        page = WIDGET(S->selector)->cursor->page;
        slot = WIDGET(S->selector)->cursor->slot;
        if (BUTTONS & 0x200) {
close:
        S->mode = 9;
        panel_record_start_two_axis(WIDGET(S->panel)->visual, 6, 5, 640.0f, 480.0f);
        panel_record_set_animation_state(WIDGET(S->panel)->visual, 15, 0);
        panel_record_start_transition(WIDGET(S->selector)->visual, 6, -1, 648.0f);
        panel_record_set_animation_state(WIDGET(S->selector)->visual, 15, 0);
        panel_record_start_transition(WIDGET(S->detail)->visual, 6, -1, -260.0f);
        panel_record_set_animation_state(WIDGET(S->detail)->visual, 15, 6);
        break;
        }
        if (BUTTONS & 0x100) {
            if (owner->list->count == 0) goto close;
            item = selected_item(owner, page, slot);
            S->pending = discovery_entry_text(item->id, 1);
            S->preview = *(u32 *)(((u8 *)&game_progress) + 0x34C) + S->pending;
            /* Retail compares 99,999,999 but stores 999,999,999. */
            if (S->preview >= 99999999U) S->preview = 999999999U;
            S->selected = item->id;
            shop_counter_set_step(owner);
            *WIDGET(S->notice)->visible = 0;
            panel_record_start_transition(WIDGET(S->notice)->visual, 6, 4, -8.0f);
            panel_record_set_animation_state(WIDGET(S->notice)->visual, 15, 1);
            S->mode = 3;
            menu_sound_play_replacing(2);
            WIDGET(S->selector)->page_state->enabled = 0;
            break;
        }
        if (menu_input_fires(0, 4)) {
            if (owner->list->count == 0) break;
            if (widget->cursor->slot == 0) {
                widget->cursor->slot = 5;
                for (i = 0; i < 6 - widget->cursor->slot; i++) {
                    if (selected_item(owner, widget->cursor->page, widget->cursor->slot)->id != -1) break;
                    widget->cursor->slot--;
                }
            } else widget->cursor->slot--;
        } else if (menu_input_fires(0, 5)) {
            if (owner->list->count == 0) break;
            widget->cursor->slot++;
            if (widget->cursor->slot == 6) widget->cursor->slot = 0;
            if (item_id(owner, widget->cursor->page, widget->cursor->slot) == -1) widget->cursor->slot = 0;
        } else {
            if (menu_input_fires(0, 6)) {
                if (owner->list->count == 0) break;
                if (widget->cursor->page == 0) widget->cursor->page = owner->list->pages;
                widget->cursor->page--;
                if (page != widget->cursor->page) WIDGET(S->selector)->page_state->frame = 0;
            } else if (menu_input_fires(0, 7)) {
                if (owner->list->count == 0) break;
                widget->cursor->page++;
                if (widget->cursor->page == owner->list->pages) widget->cursor->page = 0;
                if (page != widget->cursor->page) WIDGET(S->selector)->page_state->frame = 0;
            } else break;
            if (item_id(owner, widget->cursor->page, widget->cursor->slot) == -1) {
                for (i = 0; i < 6 - widget->cursor->slot; i++) {
                    if (selected_item(owner, widget->cursor->page, widget->cursor->slot)->id != -1) break;
                    widget->cursor->slot--;
                }
            }
        }
        list_cursor_reset_display_position(widget);
        {
            u16 new_page = widget->cursor->page;
            u16 new_slot = widget->cursor->slot;
            if (page != new_page || slot != new_slot) menu_sound_play(4);
        }
        break;
    }
    case 3:
        if (panel_record_is_animating(WIDGET(S->notice)->visual) == 0) S->mode = 7;
        else if (BUTTONS & 0x100) {
            shop_release_child_visuals(owner);
            S->mode = 7;
        }
        break;
    case 7:
        if (BUTTONS & 0x100) {
            S->mode = 5;
            menu_sound_play(2);
            menu_sound_play_replacing(25);
            shop_set_description_text(message(S->selected));
        } else if (BUTTONS & 0x200) {
            panel_record_start_transition(WIDGET(S->notice)->visual, 6, 5, -240.0f);
            panel_record_set_animation_state(WIDGET(S->notice)->visual, 15, 0);
            S->mode = 4;
        }
        break;
    case 4:
        if (panel_record_is_animating(WIDGET(S->notice)->visual) == 0) {
            S->mode = 2;
            WIDGET(S->selector)->page_state->enabled = owner->list->pages > 1;
        } else if (BUTTONS & 0x200) {
            shop_release_child_visuals(owner);
            S->mode = 2;
            WIDGET(S->selector)->page_state->enabled = owner->list->pages > 1;
        }
        break;
    case 5:
        shop_pay_out_pending_gold(owner);
        if (S->pending == 0) {
            S->mode = 6;
            menu_sound_play_replacing(24);
        }
        break;
    case 6: {
        u16 slot;
        u16 page;
        if (BUTTONS & 0x100) {
            panel_record_start_transition(WIDGET(S->notice)->visual, 6, 4, -240.0f);
            panel_record_set_animation_state(WIDGET(S->notice)->visual, 15, 0);
            bit = selected_item(owner, WIDGET(S->selector)->cursor->page, WIDGET(S->selector)->cursor->slot)->id + 0xC62;
            event_flag_bits[bit >> 5] |= 1U << (bit & 31);
            rebuild(owner);
            WIDGET(S->selector)->page_state->enabled = owner->list->pages > 1;
            page = WIDGET(S->selector)->cursor->page;
            slot = WIDGET(S->selector)->cursor->slot;
            if (item_id(owner, page, slot) == -1) {
                if (slot == 0) {
                    if (page != 0) WIDGET(S->selector)->cursor->page = page - 1;
                } else WIDGET(S->selector)->cursor->slot = slot - 1;
            }
            list_cursor_reset_display_position(WIDGET(S->selector));
            S->limit = 0;
            S->mode = 8;
            shop_set_description_text(0);
        }
        menu_draw_cursor_triangle(WIDGET(S->panel));
        break;
    }
    case 8:
        S->mode = 2;
        break;
    case 9:
        if (BUTTONS & 0x200) {
            shop_release_child_visuals(owner);
            S->mode = 10;
        } else if (panel_record_is_animating(WIDGET(S->panel)->visual) == 0) S->mode = 10;
        break;
    case 10:
        ((void (*)(Owner *, u16))shop_release_child_task_slot)(owner, 7);
        ((void (*)(Owner *, u16))shop_release_child_task_slot)(owner, 8);
        ((void (*)(Owner *, u16))shop_release_child_task_slot)(owner, 2);
        ((void (*)(Owner *, u16))shop_release_child_task_slot)(owner, 16);
        *WIDGET(S->first)->visible = 0;
        *WIDGET(S->second)->visible = 0;
        owner->mode = 5;
        break;
    }
}

/* --- 0x801BA9CC: shop Buy menu task --- */

#define OBJECT_801BA9CC(word) ((Fn801BA9CCObject *)HOST(word))

/*
 * Departure from the decomp: the screen state (slot 0
 * of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its retail layout, so its
 * child task words (+0x1F8 + 4 * i) hold guest addresses (guest.h; tasks live in MEM1),
 * stored with GUEST() and read through HOST(); the decomp's view declared 8-byte
 * pointers, putting the words from +0x200 at host +0x208 .. +0x268. The children are
 * tasks with the host header (task.h), whose slots the decomp's child view already
 * reads.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * State 0 creates the panel, selector, notice and detail children and opens them; state
 * 1 waits; state 2 handles input (cancel closes, the directions move the item cursor,
 * confirm checks the price and opens the confirmation); the later states run the
 * purchase, show the item text, mark the bought item and rebuild the list, then close
 * and tear down.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A child task named by a state word. */

/* item_texts: 12-byte text record per catalogue entry (text_08 read by panel_label_draw/discovery_banner_draw). */

static inline s32 fn_801BA9CC_flag(u32 bit)
{
    s32 active = event_flag_bits[bit >> 5] & (1 << (bit & 0x1F));
    return (u32)(-active | active) >> 31;
}

static inline void fn_801BA9CC_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline u8 fn_801BA9CC_level(void)
{
    return lbl_803473BE;
}

static inline s32 fn_801BA9CC_rank(int id_wide, int level_wide)
{
    s16 id = (s16)id_wide; u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 result;

    if (id == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    result = 0;
    if (level >= ((Fn801BA9CCRankEntry *)&discovery_entries)[id].threshold_0e) {
        result = 2;
    } else if (level >= ((Fn801BA9CCRankEntry *)&discovery_entries)[id].threshold_0f) {
        result = 1;
    }
    return result;
}

static inline void *fn_801BA9CC_item_text(int id_wide)
{
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level;

    if (id == -1) {
        return 0;
    }
    level = fn_801BA9CC_level();
    if (fn_801BA9CC_flag(id + 0xC62)) {
        return item_texts[id].text_00;
    }
    if (fn_801BA9CC_flag(id + 0xC08)) {
        s8 rank;

        rank = fn_801BA9CC_rank(id, level);
        if (rank == 2) {
            return item_texts[id].text_00;
        }
        rank = fn_801BA9CC_rank(id, level);
        if (rank == 1) {
            return item_texts[id].text_04;
        }
    }
    return 0;
}

static inline void fn_801BA9CC_mark_bought(int id_wide, int level_wide)
{
    u16 id = (u16)id_wide; u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 rank;

    fn_801BA9CC_set(id + 0xC08);
    rank = fn_801BA9CC_rank(id, level);
    if (rank == 1) {
        fn_801BA9CC_set(id + 0x8A2);
    }
}

static inline s8 fn_801BA9CC_status(int id_wide)
{
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    if (id == -1) {
        return -1;
    }
    if (fn_801BA9CC_flag(id + 0xBAE)) {
        return 1;
    }
    if (fn_801BA9CC_flag(id + 0xC62)) {
        return 0;
    }
    return -1;
}

static inline void fn_801BA9CC_update_badge(Fn801BA9CCRoot *root, int id_wide)
{
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    Fn801BA9CCObject *badge = OBJECT_801BA9CC(root->state_24->object_238);
    Fn801BA9CCVisual *visual = badge->visual_28;
    s8 status;

    if (-8.0f == visual->x_04) {
        status = fn_801BA9CC_status(id);
        if (status == -1) {
            panel_record_start_transition(visual, 3, -1, -260.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(badge->visual_28, 15, 0);
        } else {
            visual->field_56 = status;
        }
    } else {
        status = fn_801BA9CC_status(id);
        if (status != -1) {
            visual->field_56 = status;
            panel_record_start_transition(badge->visual_28, 3, -1, -8.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(badge->visual_28, 15, 0);
        }
    }
}

static inline Fn801BA9CCItem *fn_801BA9CC_selected(Fn801BA9CCRoot *root, Fn801BA9CCCursor *cursor)
{
    return &root->catalog_2c->items[(u8)cursor->row_1a + (u8)cursor->page_18 * 6];
}

static inline s32 fn_801BA9CC_selected_id(Fn801BA9CCRoot *root, Fn801BA9CCCursor *cursor)
{
    return root->catalog_2c->items[(u8)cursor->row_1a + (u8)cursor->page_18 * 6].id_02;
}

/*
 * shop_buy_menu_task: the shop's Buy menu task (state machine).
 *
 * Game: the Buy screen at a shop: moving the cursor over the stock, confirming a purchase,
 *   showing the item text and rebuilding the list (docs/game/shops.md).
 * In: root, the menu task; the screen state (slot 0 of the screen task shop_screen_create_task creates,
 *   0x2C0 bytes, child-task words at +0x1F8 + 4 * i); the pad; the shop list.
 * Out: nothing.
 * Side effects: creates and closes the panel, selector, notice and detail child tasks; runs the
 *   purchase (gold and items); marks the bought item and rebuilds the list.
 * Confirmed: a buy at Erinn's shop in Pirate Isle's hideout matches Dolphin frame for frame
 *   (PR #88, tools/routes/hideout-shop.ap; inferred to run there). Its reading of three text
 *   pointers per record showed a real conflict over panel_labels/item_texts's layout (PR #15,
 *   docs/lessons-learned.md, "Generate config/retail_data.json only from a freshly configured
 *   units-only build").
 */
void shop_buy_menu_task(Fn801BA9CCRoot *root)
{
    Fn801BA9CCObject *list;
    s16 id;

    if (reset_in_progress != 0) {
        root->state_24->mode_03 = 12;
    }
    switch (root->state_24->mode_03) {
    case 0:
        root->state_24->tab_36 = 0;
        discovery_list_build_sorted_stage(root, root->state_24->tab_36);
        *OBJECT_801BA9CC(root->state_24->object_208)->flag_24 = 1;
        *OBJECT_801BA9CC(root->state_24->object_20c)->flag_24 = 1;
        root->state_24->object_214 = GUEST(shop_text_window_create(root, -4450.0f));
        root->state_24->object_218 = GUEST(((Fn801BA9CCObject * (*)(Fn801BA9CCRoot *, s32))discovery_list_window_create)(root, 0));
        root->state_24->object_200 = GUEST(shop_price_panel_create(root, 0));
        root->state_24->object_238 = GUEST(shop_label_window_create(root));
        if (root->catalog_2c->count_06 >= 7) {
            OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0a = 1;
        }
        *OBJECT_801BA9CC(root->state_24->object_200)->flag_24 = 1;
        ((void (*)(Fn801BA9CCVisual *, u16, s16, f32, f32))panel_record_start_two_axis)(OBJECT_801BA9CC(root->state_24->object_214)->visual_28, 6, 4, 24.0f, 384.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_214)->visual_28, 15, 0);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 6, -1, 240.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 15, 2);
        root->state_24->mode_03 = 1;
        break;
    case 1:
        if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_214)->visual_28) != 0 ||
            panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_218)->visual_28) != 0) {
            if ((pad_record_table[0]->pressed & 0x100) == 0) {
                break;
            }
            shop_release_child_visuals(root);
        }
        root->state_24->mode_03 = 2;
        id = fn_801BA9CC_selected_id(root, OBJECT_801BA9CC(root->state_24->object_218)->cursor_30);
        shop_set_description_text(fn_801BA9CC_item_text(id));
        fn_801BA9CC_update_badge(root, id);
        break;
    case 2:
        list = OBJECT_801BA9CC(root->state_24->object_218);
        if (root->catalog_2c->count_06 == 0) {
            if ((pad_record_table[0]->pressed & 0x300) != 0) {
                goto cancel;
            }
            break;
        }
        if ((pad_record_table[0]->pressed & 0x200) == 0) {
            goto input;
        }
    cancel:
        root->state_24->mode_03 = 11;
        ((void (*)(Fn801BA9CCVisual *, u16, s16, f32, f32))panel_record_start_two_axis)(OBJECT_801BA9CC(root->state_24->object_214)->visual_28, 6, 5, 640.0f, 480.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_214)->visual_28, 15, 0);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 6, -1, 648.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 15, 0);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_238)->visual_28, 6, -1, -260.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_238)->visual_28, 15, 6);
        break;
    input:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            Fn801BA9CCItem *item = fn_801BA9CC_selected(root, OBJECT_801BA9CC(root->state_24->object_218)->cursor_30);

            if (item->unavailable_01 == 0) {
                root->state_24->price_11c = ((u32 (*)(u16, s32))discovery_entry_text)(item->id_02, 0);
                if (root->state_24->price_11c == 0) {
                    ((void (*)(s32))menu_sound_play_replacing)(3);
                    break;
                }
                root->state_24->remaining_120 = game_progress.gold - root->state_24->price_11c;
                root->state_24->id_06 = item->id_02;
                shop_counter_set_step(root);
                *OBJECT_801BA9CC(root->state_24->object_200)->flag_24 = 0;
                panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 6, 4, -8.0f);
                ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 15, 1);
                root->state_24->mode_03 = 3;
                ((void (*)(s32))menu_sound_play_replacing)(2);
                OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0a = 0;
            } else {
                ((void (*)(s32))menu_sound_play_replacing)(3);
            }
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            Fn801BA9CCCursor *cursor = list->cursor_30;

            if (cursor->row_1a == 0) {
                s32 i;

                cursor->row_1a = 5;
                for (i = 0; i < 6 - list->cursor_30->row_1a; i++) {
                    if (root->catalog_2c->items[(u8)list->cursor_30->row_1a +
                                                (u8)list->cursor_30->page_18 * 6].id_02 != -1) {
                        break;
                    }
                    list->cursor_30->row_1a--;
                }
            } else {
                cursor->row_1a--;
            }
        } else if (menu_input_fires(0, 5) != 0) {
            list->cursor_30->row_1a++;
            if (list->cursor_30->row_1a == 6) {
                list->cursor_30->row_1a = 0;
            }
            if (fn_801BA9CC_selected_id(root, list->cursor_30) == -1) {
                list->cursor_30->row_1a = 0;
            }
        } else {
            s32 page;

            if (menu_input_fires(0, 6) != 0) {
                page = list->cursor_30->page_18;
                if (root->catalog_2c->count_06 <= 6) {
                    break;
                }
                if (list->cursor_30->page_18 == 0) {
                    list->cursor_30->page_18 = root->catalog_2c->pages_04;
                }
                list->cursor_30->page_18--;
                if (page != list->cursor_30->page_18) {
                    OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0c = 0;
                }
            } else if (menu_input_fires(0, 7) != 0) {
                page = list->cursor_30->page_18;
                if (root->catalog_2c->count_06 <= 6) {
                    break;
                }
                list->cursor_30->page_18++;
                if (list->cursor_30->page_18 == root->catalog_2c->pages_04) {
                    list->cursor_30->page_18 = 0;
                }
                if (page != list->cursor_30->page_18) {
                    OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0c = 0;
                }
            } else {
                break;
            }
            if (fn_801BA9CC_selected_id(root, list->cursor_30) == -1) {
                s32 i;

                for (i = 0; i < 6 - list->cursor_30->row_1a; i++) {
                    if (root->catalog_2c->items[(u8)list->cursor_30->row_1a +
                                                (u8)list->cursor_30->page_18 * 6].id_02 != -1) {
                        break;
                    }
                    list->cursor_30->row_1a--;
                }
            }
        }
        list_cursor_reset_display_position(list);
        id = fn_801BA9CC_selected_id(root, list->cursor_30);
        shop_set_description_text(fn_801BA9CC_item_text(id));
        fn_801BA9CC_update_badge(root, id);
        ((void * (*)(s32))menu_sound_play)(4);
        break;
    case 3:
        if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_200)->visual_28) == 0) {
            root->state_24->mode_03 = 4;
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(root);
            root->state_24->mode_03 = 4;
        }
        break;
    case 4:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            root->state_24->mode_03 = 6;
            ((void * (*)(s32))menu_sound_play)(2);
            ((void (*)(s32))menu_sound_play_replacing)(0x19);
        } else if ((pad_record_table[0]->pressed & 0x200) != 0) {
            panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 6, 5, -240.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 15, 0);
            root->state_24->mode_03 = 5;
        }
        break;
    case 5:
        if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_200)->visual_28) == 0) {
            *OBJECT_801BA9CC(root->state_24->object_200)->flag_24 = 1;
            root->state_24->mode_03 = 2;
            if (root->catalog_2c->count_06 >= 7) {
                OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0a = 1;
            }
        } else if ((pad_record_table[0]->pressed & 0x200) != 0) {
            shop_release_child_visuals(root);
            *OBJECT_801BA9CC(root->state_24->object_200)->flag_24 = 1;
            root->state_24->mode_03 = 2;
            if (root->catalog_2c->count_06 >= 7) {
                OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0a = 1;
            }
        }
        break;
    case 6: {
        Fn801BA9CCState *state = root->state_24;

        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            game_progress.gold -= state->price_11c;
            state->price_11c = 0;
        } else if (state->price_11c <= state->step_124) {
            game_progress.gold -= state->price_11c;
            state->price_11c = 0;
        } else {
            state->price_11c = state->price_11c - state->step_124;
            game_progress.gold -= root->state_24->step_124;
        }
        if (root->state_24->price_11c != 0) {
            break;
        }
        root->state_24->mode_03 = 7;
        ((void (*)(s32))menu_sound_play_replacing)(0x18);
        fn_801BA9CC_mark_bought(root->state_24->id_06, fn_801BA9CC_level());
        discovery_list_build_sorted_stage(root, root->state_24->tab_36);
        list = OBJECT_801BA9CC(root->state_24->object_218);
        id = fn_801BA9CC_selected_id(root, list->cursor_30);
        fn_801BA9CC_update_badge(root, id);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 6, -1, 648.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 15, 0);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 6, 4, -240.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_200)->visual_28, 15, 0);
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_1f8)->visual_28, 6, 4, -260.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_1f8)->visual_28, 15, 0);
        root->state_24->object_230 = GUEST(discovery_detail_create_window_task(root));
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_230)->visual_28, 6, -1, -8.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_230)->visual_28, 15, 0);
        root->state_24->object_234 = GUEST(shop_icon_window_create(root));
        panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_234)->visual_28, 6, -1, 320.0f);
        ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_234)->visual_28, 15, 2);
        shop_set_description_text(fn_801BA9CC_item_text(id));
        break;
    }
    case 7:
        if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_234)->visual_28) == 0 ||
            (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(root);
            root->state_24->mode_03 = 8;
            *OBJECT_801BA9CC(root->state_24->object_200)->flag_24 = 1;
        }
        break;
    case 8:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 6, -1, 240.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_218)->visual_28, 15, 0);
            panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_1f8)->visual_28, 6, 5, -8.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_1f8)->visual_28, 15, 0);
            panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_230)->visual_28, 6, -1, -348.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_230)->visual_28, 5, 2);
            panel_record_start_transition(OBJECT_801BA9CC(root->state_24->object_234)->visual_28, 6, -1, 640.0f);
            ((void (*)(Fn801BA9CCVisual *, u16, u16))panel_record_set_animation_state)(OBJECT_801BA9CC(root->state_24->object_234)->visual_28, 15, 0);
            root->state_24->mode_03 = 10;
        }
        menu_draw_cursor_triangle(OBJECT_801BA9CC(root->state_24->object_214));
        break;
    case 10:
        if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_234)->visual_28) != 0) {
            if ((pad_record_table[0]->pressed & 0x100) == 0) {
                break;
            }
            shop_release_child_visuals(root);
        }
        shop_release_child_task_slot(root, 14);
        shop_release_child_task_slot(root, 15);
        root->state_24->mode_03 = 2;
        if (root->catalog_2c->count_06 >= 7) {
            OBJECT_801BA9CC(root->state_24->object_218)->extra_38->field_0a = 1;
        }
        id = fn_801BA9CC_selected_id(root, OBJECT_801BA9CC(root->state_24->object_218)->cursor_30);
        shop_set_description_text(fn_801BA9CC_item_text(id));
        fn_801BA9CC_update_badge(root, id);
        break;
    case 11:
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            shop_release_child_visuals(root);
            root->state_24->mode_03 = 12;
        } else if (panel_record_is_animating(OBJECT_801BA9CC(root->state_24->object_214)->visual_28) == 0) {
            root->state_24->mode_03 = 12;
        }
        break;
    case 12:
        shop_release_child_task_slot(root, 7);
        shop_release_child_task_slot(root, 8);
        shop_release_child_task_slot(root, 2);
        shop_release_child_task_slot(root, 16);
        *OBJECT_801BA9CC(root->state_24->object_208)->flag_24 = 0;
        *OBJECT_801BA9CC(root->state_24->object_20c)->flag_24 = 0;
        root->state_19 = 5;
        break;
    }
}

/* --- 0x801BC490: the shop screen's wanted-poster view --- */

#define OBJECT_801BC490(word) ((Fn801BC490Object *)HOST(word))

#define MODEL_TEXTURES_801BC490(model) HOST(((Fn801BC490LoadedInner *)HOST((model)->inner_04))->handle_20)

/*
 * Departure from the decomp: the
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), read through HOST(); the decomp's view declared 8-byte
 * pointers, putting word 5 at host +0x210. A child is a task with the host header
 * (task.h), whose visual is slot 1 (retail +0x28, host +0x30); the decomp's view read
 * host +0x28, slot 0. The model file lbl_803471A0 (model_load_with_textures) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's view read 8 bytes
 * at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Slides the poster of the chosen entry in (modes 0, 1), shows it and marks it seen
 * (mode 2; left/right with more than one entry slide it out, 3 and 4, cancel goes to
 * 9), slides it out (9) and on 10 restores the screen's children, releases the model
 * file's textures and frees it, and returns the screen to state 10. Modes 3 and 4 step
 * the choice to the previous or next available entry; mode 5 swaps lbl_803471A0 for
 * the new entry's model (lbl_802C398C with its number and the suffix lbl_8034BB30 below
 * level 3, else lbl_8034BB38) and falls into 6, which slides it in.
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* A child task named by a state word. */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* The texture list of a model file's first record. */

void shop_wanted_poster_view(Fn801BC490Root *root)
{
    s32 count;
    s32 i;
    s16 x;
    s16 y;
    u32 slot;
    u32 buttons;
    char path[0x20];

    if (reset_in_progress != 0) {
        root->state_24->mode_03 = 10;
    }

    count = 0;
    for (i = 0; i < 8; i++) {
        if (script_byte_variables[0x64 + i] != 0) {
            count++;
        }
    }

    switch (root->state_24->mode_03) {
    case 0:
        root->state_24->field_36 = 0;
        root->state_24->mode_03 = 1;
        lbl_803471A6 = 0x280;
        lbl_803471A4 = -0x280;
        sound_effect_play(2, 1, 4);
        break;
    case 1:
        shop_draw_command_list_panel(lbl_803471A6, lbl_803471A4, 1.0f, root->state_24->choice_04, 0);
        lbl_803471A6 -= 0x60;
        lbl_803471A4 += 0x60;
        if (lbl_803471A6 <= 0) {
            lbl_803471A6 = 0;
        }
        if (lbl_803471A4 >= 0) {
            lbl_803471A4 = 0;
        }
        if (lbl_803471A6 == 0 && lbl_803471A4 == 0) {
            root->state_24->mode_03 = 2;
        }
        break;
    case 2:
        shop_draw_command_list_panel(0, 0, 1.0f, root->state_24->choice_04, count);
        slot = root->state_24->choice_04 + 0xAC8;
        event_flag_bits[slot >> 5] |= 1 << (slot & 0x1F);
        buttons = pad_record_table[0]->pressed;
        if ((buttons & 0x40) && count > 1) {
            root->state_24->mode_03 = 3;
            lbl_803471A6 = 0;
            sound_effect_play(2, 1, 4);
        } else if ((buttons & 0x20) && count > 1) {
            root->state_24->mode_03 = 4;
            lbl_803471A6 = 0;
            sound_effect_play(2, 1, 4);
        } else if (buttons & 0x200) {
            root->state_24->mode_03 = 9;
            sound_effect_play(2, 1, 4);
        }
        break;
    case 9:
        shop_draw_command_list_panel(lbl_803471A6, lbl_803471A4, 1.0f, root->state_24->choice_04, 0);
        lbl_803471A6 += 0x60;
        lbl_803471A4 -= 0x60;
        if (lbl_803471A6 >= 0x280) {
            lbl_803471A6 = 0x280;
        }
        if (lbl_803471A4 <= -0x280) {
            lbl_803471A4 = -0x280;
        }
        if (lbl_803471A6 == 0x280 && lbl_803471A4 == -0x280) {
            root->state_24->mode_03 = 10;
        }
        break;
    case 10:
        root->state_19 = 10;
        root->state_24->mode_03 = 0;
        panel_record_start_transition(OBJECT_801BC490(root->state_24->object_1F8)->field_28, 6, 4, -8.0f);
        panel_record_set_animation_state(OBJECT_801BC490(root->state_24->object_1F8)->field_28, 15, 0);
        panel_record_start_y_move(OBJECT_801BC490(root->state_24->object_20C)->field_28, 6, 100.0f, -1);
        panel_record_set_animation_state(OBJECT_801BC490(root->state_24->object_20C)->field_28, 15, 1);
        texture_cache_release_list(MODEL_TEXTURES_801BC490(lbl_803471A0), 1);
        arena_free_list0_clone(lbl_803471A0);
        lbl_803471A0 = 0;
        wanted_list_release_resources();
        break;
    case 3:
        x = lbl_803471A6 + 0x60;
        y = lbl_803471A4 - 0x60;
        lbl_803471A6 = x;
        lbl_803471A4 = y;
        shop_draw_command_list_panel(x, y, 1.0f, root->state_24->choice_04, 0);
        if (lbl_803471A4 <= -0x280) {
            lbl_803471A4 = -0x280;
        }
        if (lbl_803471A6 >= 0x2E0) {
            lbl_803471A6 = 0x280;
            do {
                root->state_24->choice_04--;
                if (root->state_24->choice_04 < 0) {
                    root->state_24->choice_04 = 7;
                }
            } while (script_byte_variables[root->state_24->choice_04 + 0x64] == 0);
            root->state_24->mode_03 = 5;
        }
        break;
    case 4:
        x = lbl_803471A6 + 0x60;
        y = lbl_803471A4 - 0x60;
        lbl_803471A6 = x;
        lbl_803471A4 = y;
        shop_draw_command_list_panel(x, y, 1.0f, root->state_24->choice_04, 0);
        if (lbl_803471A4 <= -0x280) {
            lbl_803471A4 = -0x280;
        }
        if (lbl_803471A6 >= 0x2E0) {
            lbl_803471A6 = 0x280;
            do {
                root->state_24->choice_04++;
                if (root->state_24->choice_04 > 7) {
                    root->state_24->choice_04 = 0;
                }
            } while (script_byte_variables[root->state_24->choice_04 + 0x64] == 0);
            root->state_24->mode_03 = 5;
        }
        break;
    case 5:
        texture_cache_release_list(MODEL_TEXTURES_801BC490(lbl_803471A0), 1);
        arena_free_list0_clone(lbl_803471A0);
        lbl_803471A0 = 0;
        fn_8025CB24(path, lbl_802C398C, root->state_24->choice_04 + 1);
        if (script_byte_variables[root->state_24->choice_04 + 0x64] < 3) {
            fn_8025F0B0(path, &lbl_8034BB30);
        } else {
            fn_8025F0B0(path, &lbl_8034BB38);
        }
        lbl_803471A0 = model_load_with_textures(path);
        texture_cache_register_list(MODEL_TEXTURES_801BC490(lbl_803471A0));
        lbl_803471A6 = 0x280;
        root->state_24->mode_03 = 6;
        sound_effect_play(2, 1, 4);
    case 6:
        shop_draw_command_list_panel(lbl_803471A6, lbl_803471A4, 1.0f, root->state_24->choice_04, 0);
        lbl_803471A6 -= 0x60;
        lbl_803471A4 += 0x60;
        if (lbl_803471A4 >= 0) {
            lbl_803471A4 = 0;
        }
        if (lbl_803471A6 <= 0) {
            lbl_803471A6 = 0;
            root->state_24->mode_03 = 2;
        }
        break;
    }
}

/* --- 0x801BCAF4: draw the command list panel --- */

#define MODEL_TEXTURES_801BCAF4(model) HOST(((Fn801BCAF4Texture *)HOST((model)->texture_04))->data_20)

/*
 * Departure from the decomp: the sprite groups
 * sprite_file_find_group returns are at retail layout (src/game/include/sprite.h), so a group's texture
 * records (+0x00) and entries (+0x04) words are guest addresses, read through HOST(); the
 * decomp's view declared them pointers, which put the origin at host +0x1C/+0x20. The
 * model files lbl_803471B4 and lbl_803471A0 (model_load_register_textures / model_load_with_textures) keep their
 * retail layout with guest addresses too (model_data.h), so the records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST(); the decomp's
 * `pad[4]; T *` and `pad[0x20]; void *` views read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A model file's record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

/* Draws the command list panel: the six header resources of lbl_803471A8 shifted by x, the
 * selected command title and its frame, then the four footer resources shifted by y and 12
 * units down, and the command label. Plain resources 12 and 13 are skipped when count <= 1;
 * textured footer resources get their frame's fourth colour word set to 0.59 first. */
void shop_draw_command_list_panel(int x_wide, int y_wide, f32 scale, s32 choice, s32 count)
{
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 depth = -2.0f;
    s32 flags[15] = { 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1 };
    s32 first[6] = { 0, 3, 4, 11, 12, 13 };
    s32 second[4] = { 2, 5, 10, 14 };
    Fn801BCAF4Resource *resource;
    f32 saved;
    s32 i;
    s32 label_y;

    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    for (i = 0; i < 6; i++) {
        resource = sprite_file_find_group(lbl_803471A8, first[i]);
        resource->x_14 = (f32)((s32)resource->x_14 + x);
        if (flags[first[i]] == 0) {
            if (count > 1 || (count <= 1 && first[i] != 12 && first[i] != 13)) {
                sprite_group_draw_quads_state_default(resource, 0, 0, 1, depth, 0.0f, 1.0f, scale);
            }
        } else {
            sprite_group_emit_to_ring_state2(resource, 0, 0, 1.0f, 1.0f, depth, 0.0f, 1.0f, scale, MODEL_TEXTURES_801BCAF4(lbl_803471B4));
        }
        depth += 0.010000001f;
        resource->x_14 = (f32)((s32)resource->x_14 - x);
    }
    /* Matching-only (standing allowance): the redundant (s16) keeps retail's fresh
     * `extsh r3, r28` for the label column instead of reusing the loop's extended x. */
    shop_panel_draw_indexed_variant((s16)x + 0x134, (s32)resource->y_18 + 0x1A, choice);
    screen_rectangle_draw_textured(x + 0x25, 38.0f + resource->y_18, x + 0x125, 256.0f + (38.0f + resource->y_18),
                MODEL_TEXTURES_801BCAF4((*(Fn801BCAF4Owner * *)&lbl_803471A0)), 0, 1.0f, depth);
    depth += 0.010000001f;
    for (i = 0; i < 4; i++) {
        resource = sprite_file_find_group(lbl_803471A8, second[i]);
        resource->x_14 = (f32)((s32)resource->x_14 + y);
        resource->y_18 += 12.0f;
        if (flags[second[i]] == 0) {
            sprite_group_draw_quads_state_default(resource, 0, 0, 1, depth, 0.0f, 1.0f, scale);
        } else {
            ((f32 *)HOST(resource->data_00))[((Fn801BCAF4Inner *)HOST(resource->inner_04))->frame_208 * 5 + 3] = 0.59f;
            sprite_group_emit_to_ring_state2(resource, 0, 0, 1.0f, 1.0f, depth, 0.0f, 1.0f, scale, MODEL_TEXTURES_801BCAF4(lbl_803471B4));
        }
        depth += 0.010000001f;
        resource->x_14 = (f32)((s32)resource->x_14 - y);
        resource->y_18 -= 12.0f;
    }
    label_y = (s16)(s32)resource->y_18 + 0xD;
    /* Same redundant (s16) as above: retail `extsh r3, r29` before `addi r3, r3, 0x10`. */
    wanted_list_draw_poster_text((s16)y + 0x10, label_y, y + 0x15A, label_y, choice);
    text_style_set_depth(-27.5f);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x801BCFAC: set an entry's texture record +0x0C of a sprite group --- */

/*
 * Departure from the decomp: its only caller (src/game/menus/fn_801863E8.c) passes the group
 * sprite_file_find_group looks up, a sprite group in retail layout (sprite.h) whose texture
 * records (+0x00) and entries (+0x04) are guest addresses. The decomp's
 * `{ u8 *field0; u8 *field4; }` read them as 8-byte host pointers, so the entries came
 * from the two words +0x00/+0x04 and the textures from +0x08 (the count) on. They are
 * read as GuestPtr and converted with HOST(). The 0x34-byte entry and 0x14-byte texture
 * record strides are sprite.h's.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Takes the texture index of entry `arg1` and sets float +0x0C of that texture record
 * to lbl_8034BB58.
 */

void shop_set_entry_texture_record(SpriteGroup *arg0, s32 arg1) {
    s32 index = *(s32 *)((u8 *)HOST(arg0->entries_04) + arg1 * 0x34);
    *(float *)((u8 *)HOST(arg0->textures_00) + index * 0x14 + 0xC) = 0.59f;
}

/* --- 0x801BCFD0: the shop screen's wanted-list choice --- */

#define OBJECT_801BCFD0(word) ((Fn801BCFD0Object *)HOST(word))

#define MODEL_TEXTURES_801BCFD0(model) HOST(((Fn801BCFD0Record *)HOST(((Fn801BCFD0Model *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), written with GUEST() and read through HOST(); the
 * decomp's view declared 8-byte pointers, putting words 3..8 at host +0x208 .. +0x230.
 * The children are tasks with the host header (task.h), whose slots the decomp's
 * child view already reads. The model file lbl_803471A0 (model_load_with_textures) keeps its retail
 * layout with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's raw reads took 8
 * bytes at +0x04 and +0x20.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Mode 0 hides three children, creates two (shop_equipment_detail_window_create, shop_wanted_list_window_create), starts their
 * tweens and seeds both with the current choice; mode 2 moves the choice over the eight
 * entries and, on confirm of an available entry, starts the closing tweens and goes to
 * 11 (cancel: 9); modes 9 and 11 wait for the tweens or a skip; mode 10 releases
 * children 7 and 8, shows the three again and returns the screen to state 5; mode 12
 * releases them, loads the chosen entry's model (lbl_802C398C with its number and the
 * suffix lbl_8034BB30 below level 3, else lbl_8034BB38) into lbl_803471A0, registers
 * its textures, loads the wanted-list archive (wanted_list_load_archive) and moves the screen to
 * state 11.
 */

/* A child task named by a state word. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void shop_wanted_list_choice(Fn801BCFD0Root *root) {
    Fn801BCFD0Object *object;
    u16 choice;
    char path[0x20];

    if (reset_in_progress != 0) {
        root->state_24->mode_03 = 10;
    }

    switch (root->state_24->mode_03) {
    case 0:
        root->state_24->field_36 = 0;
        OBJECT_801BCFD0(root->state_24->object_204)->field_24[0] = 1;
        OBJECT_801BCFD0(root->state_24->object_208)->field_24[0] = 1;
        OBJECT_801BCFD0(root->state_24->object_210)->field_24[0] = 1;
        root->state_24->object_214 = GUEST(shop_equipment_detail_window_create(root, -4450.0f));
        root->state_24->object_218 = GUEST(shop_wanted_list_window_create(root, 1));
        ((void (*)(Fn801BCFD0Visual *, s16, s16, float, float))panel_record_start_two_axis)(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 6, 4, 24.0f, 384.0f);
        panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 15, 0);
        panel_record_start_transition(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 6, -1, 240.0f);
        panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 15, 2);
        root->state_24->mode_03 = 2;
        OBJECT_801BCFD0(root->state_24->object_218)->field_30->field_1A = root->state_24->choice_04;
        OBJECT_801BCFD0(root->state_24->object_214)->field_28->field_56 = root->state_24->choice_04;
        break;
    case 2:
        object = OBJECT_801BCFD0(root->state_24->object_218);
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            root->state_24->mode_03 = 9;
            ((void (*)(Fn801BCFD0Visual *, s16, s16, float, float))panel_record_start_two_axis)(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 6, 5, 640.0f, 480.0f);
            panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 15, 0);
            panel_record_start_transition(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 6, -1, 648.0f);
            panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 15, 0);
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            if (object->field_30->field_1A == 0) {
                object->field_30->field_1A = 7;
            } else {
                object->field_30->field_1A--;
            }
            sound_effect_play(2, 1, 4);
            break;
        }
        if (menu_input_fires(0, 5) != 0) {
            if (object->field_30->field_1A == 7) {
                object->field_30->field_1A = 0;
            } else {
                object->field_30->field_1A++;
            }
            sound_effect_play(2, 1, 4);
            break;
        }
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            if (script_byte_variables[(choice = object->field_30->field_1A) + 0x64] != 0) {
                root->state_24->choice_04 = choice;
                root->state_24->mode_03 = 11;
                ((void (*)(Fn801BCFD0Visual *, s16, s16, float, float))panel_record_start_two_axis)(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 6, 5, 640.0f, 480.0f);
                panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_214)->field_28, 15, 0);
                panel_record_start_transition(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 6, -1, 648.0f);
                panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_218)->field_28, 15, 0);
                panel_record_start_transition(OBJECT_801BCFD0(root->state_24->object_1F8)->field_28, 6, 5, -260.0f);
                panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_1F8)->field_28, 15, 0);
                panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_20C)->field_28, 21, 0);
                panel_record_start_y_move(OBJECT_801BCFD0(root->state_24->object_20C)->field_28, 6, lbl_8034BB68, -1);
                panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_20C)->field_28, 15, 2);
            } else {
                sound_effect_play(0, 1, 3);
            }
        }
        break;
    case 9:
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            shop_release_child_visuals(root);
            root->state_24->mode_03 = 10;
        } else if (panel_record_is_animating(OBJECT_801BCFD0(root->state_24->object_214)->field_28) == 0) {
            root->state_24->mode_03 = 10;
        }
        break;
    case 10:
        shop_release_child_task_slot(root, 7);
        shop_release_child_task_slot(root, 8);
        OBJECT_801BCFD0(root->state_24->object_204)->field_24[0] = 0;
        OBJECT_801BCFD0(root->state_24->object_208)->field_24[0] = 0;
        OBJECT_801BCFD0(root->state_24->object_210)->field_24[0] = 0;
        root->state_24->choice_04 = 0;
        root->state_19 = 5;
        break;
    case 11:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(root);
            root->state_24->mode_03 = 12;
            panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_20C)->field_28, 20, 0);
        } else if (panel_record_is_animating(OBJECT_801BCFD0(root->state_24->object_214)->field_28) == 0) {
            root->state_24->mode_03 = 12;
            panel_record_set_animation_state(OBJECT_801BCFD0(root->state_24->object_20C)->field_28, 20, 0);
        }
        break;
    case 12:
        shop_release_child_task_slot(root, 7);
        shop_release_child_task_slot(root, 8);
        root->state_19 = 11;
        root->state_24->mode_03 = 0;
        fn_8025CB24(path, lbl_802C398C, root->state_24->choice_04 + 1);
        if (script_byte_variables[root->state_24->choice_04 + 0x64] < 3) {
            fn_8025F0B0(path, &lbl_8034BB30);
        } else {
            fn_8025F0B0(path, &lbl_8034BB38);
        }
        (*(void * *)&lbl_803471A0) = model_load_with_textures(path);
        texture_cache_register_list(MODEL_TEXTURES_801BCFD0((*(void * *)&lbl_803471A0)));
        wanted_list_load_archive();
        break;
    default:
        break;
    }
}
