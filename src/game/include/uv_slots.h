/*
 * The texture-scroll slots of uv_manager and detaching them from a file about to be
 * freed (detach_uv_slots), shared by the units that free field and route files:
 * field_data_teardown (a field data file) and route_file_drop_node (a route file, just before
 * route_loader_machine and route_loader_task free it).
 * porting rules: "Retail bugs the port must handle"; docs/lessons/texture-scroll-slot-after-free.md.
 */

#ifndef SKIES_UV_SLOTS_H
#define SKIES_UV_SLOTS_H

typedef unsigned char u8;
typedef unsigned int u32;

/* Free a heap block. */
extern void arena_free_list0_clone(void *allocation);

/* skies: the texture-scroll slots of uv_manager (texture_slot_acquire's manager, host layout
 * as texture_slot_acquire and texture_slot_manager_destroy declare it) and their coordinate tables (texcoord_table_build's
 * host object, as src/engine/graphics/texcoord_table_apply reads it). */
typedef struct UvRun {
    int count;
    short *data;
    short *offsets;
} UvRun;

typedef struct UvTable {
    int count;
    UvRun *runs;
} UvTable;

typedef struct UvSlot {
    int state_00;
    UvTable *handle_04;
    void *key_08;
    void *resource_0C;
    void *field_10;
    void *resource_14;
    void *field_18;
    unsigned short field_1C;
    short field_1E;
    short x_20;
    short y_22;
} UvSlot;

typedef struct UvManager {
    UvSlot *slots_00;
    short slot_count_04;
    short active_count_06;
} UvManager;

extern u8 uv_manager[]; /* a UvManager; declared as bytes, as lobbed_fragment_setup does, to keep its layout */

/*
 * Retail bug: a slot that texture_slot_acquire keyed on one of this file's models outlives the
 * file when the file goes before the slot's last user releases it (the script unloads
 * a028ea07.mld at the end of the crystal vision, and the scene teardown then resets
 * the slot, texture_slot_manager_destroy -> texcoord_table_free). The reset writes the texture units back into
 * the freed file, which has no effect on the console. Give that answer without the
 * write: free the slot's table now and detach it, so the later release and teardown
 * skip it.
 *
 * The slot's model (key_08) is in the file too, and a user can go on drawing the slot
 * after the file is gone (session 25: an animated prop of the Deserted Island beach,
 * textures tt17f201 and tt17a221, whose file was freed at frame 65842 as Vyse left the
 * beach for the clifftop and loaded again there; a stale route object drew the old
 * slot at 67356).
 * Retail draws whatever the freed block still holds, and its frame table still sends
 * every frame to the list's first texture. Detached, the slot has no frame table, so
 * texture_slot_draw_model took frame N as list entry N, past the one-texture list, and the port
 * crashed binding an unbound name (material_bind_list_texture). So the detach also clears the model:
 * the draws (texture_slot_draw_model, texture_slot_draw_model_with_motion) skip a slot without one, and texture_slot_acquire no
 * longer matches the slot against a new key and reads its freed list
 * (docs/lessons-learned.md, "A port fix that detaches an object from retail's freed memory").
 */
static inline void detach_uv_slots(void *block) {
    /* The file is a tracked-arena block (arena_allocate_tracked): its size is the u32 at +0x04 of
     * the 0x20-byte header before it (src/engine/resource/fn_801E15FC.c). */
    u8 *low = (u8 *)block;
    u8 *high = low + *(u32 *)(low - 0x20 + 0x04);
    UvManager *manager = (UvManager *)uv_manager;
    UvSlot *slot = manager->slots_00;
    int i;
    int j;

    if (manager->active_count_06 == 0 || slot == 0) {
        return;
    }
    for (i = 0; i < manager->slot_count_04; i++, slot++) {
        UvTable *table = slot->handle_04;

        if (slot->state_00 <= 0 || table == 0) {
            continue;
        }
        for (j = 0; j < table->count; j++) {
            u8 *data = (u8 *)table->runs[j].data;

            if (data >= low && data < high) {
                arena_free_list0_clone(table);
                slot->handle_04 = 0;
                slot->key_08 = 0;
                break;
            }
        }
    }
}

#endif
