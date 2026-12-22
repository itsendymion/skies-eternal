/*
 * chunk_scan: the first time an object tree is posed by a motion, find out what its
 * models hold, so later draws can pick a drawer: whether any vertex chunk carries
 * weights (kind 0x2C) and whether any strip chunk has attribute bit 8. The answers go
 * in the root node's flags (0x4000 no weights, 0x8000 no such strip, 0x10000 scanned).
 *
 * The functions are in retail address order (0x802AB23C to 0x802AB340) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "njobject.h"
#if defined(__vita__) || defined(SKIES_LAYER_SKIP)
#include <stdlib.h>
#endif

typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef void (*ModelDrawer)(NjChunkModel *model);

extern s16 *define_chunk_strips[];   /* the strip lists a model's "define" chunks cached */
extern s32 lbl_80347F24;
extern s32 chunk_scan_weighted_seen;      /* a weighted vertex chunk was seen */
extern s32 chunk_scan_attribute_8_seen;      /* a strip with attribute bit 8 was seen */

extern void chunk_cpu_walk_tree_without_motion(NjObject *object, ModelDrawer drawer);

s32 chunk_scan_weighted_vertices(NjChunkModel *model);
void chunk_scan_flagged_strip(s16 *cursor);

/* --- 0x802AB23C: note once whether an object tree has weighted vertices and a flagged strip --- */

void chunk_scan_note_tree_features(NjObject *object)
{
    if ((object->flags & 0x10000) == 0) {
        chunk_scan_weighted_seen = 0;
        chunk_scan_attribute_8_seen = 0;
        chunk_cpu_walk_tree_without_motion(object, (ModelDrawer)chunk_scan_weighted_vertices);
        if (chunk_scan_weighted_seen != 1) {
            object->flags |= 0x4000;
        }
        if (chunk_scan_attribute_8_seen != 1) {
            object->flags |= 0x8000;
        }
        object->flags |= 0x10000;
    }
}

/* --- 0x802AB2C4: scan a chunk model's vertex list for weighted chunks --- */

/*
 * Override for src/matching/fn_802AB2C4.c (scan a Ninja chunk model's vertex list for
 * weighted chunks): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * layout, so its vertex and polygon list words hold guest addresses (guest.h; the
 * model relocation model_chunk_apply_pof0 stores them so) and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Walks the vertex list (header word: kind in the low byte, size in words in the high
 * half; 0xFF ends it) and sets chunk_scan_weighted_seen when a kind 0x2C chunk appears, then scans
 * the polygon list (chunk_scan_flagged_strip). Returns 0.
 */

s32 chunk_scan_weighted_vertices(NjChunkModel *model)
{
    u32 word;
    u32 *record;
    u32 count;

    if (model->vlist != 0) {
        record = (u32 *)HOST(model->vlist);
        while (((word = record[0]) & 0xFF) != 0xFF) {
            count = word >> 16;
            record += 2;
            if ((s32)(word & 0xFF) == 0x2C) {
                chunk_scan_weighted_seen = 1;
            }
            record += count - 1;
        }
    }
    if (model->plist != 0) {
        chunk_scan_flagged_strip(HOST(model->plist));
    }
    return 0;
}

/* --- 0x802AB340: scan a chunk model's strip list for a flagged strip --- */

void chunk_scan_flagged_strip(s16 *cursor) {
    s16 word;
    s16 op;
    s16 count;
    u16 length;
    s16 attr;

    while ((word = *cursor++) != 0xFF) {
        op = word & 0xFF;
        if (op < 8) {
            switch (op) {
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = cursor;
                lbl_80347F24++;
                return;
            case 5:
                chunk_scan_flagged_strip(define_chunk_strips[(s16)((word >> 8) & 0xFF)]);
                lbl_80347F24--;
                break;
            case 3:
                break;
            }
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            count = *cursor++;
            cursor += count;
        } else {
            length = *(u16 *)cursor;
            cursor += 2;
            attr = (word >> 8) & 8;
            if ((attr & 8) != 0) {
                chunk_scan_attribute_8_seen = 1;
            }
            cursor += length - 1;
        }
    }
}

/* --- the port's own: whether the layered passes draw anything --- */

#if defined(__vita__) || defined(SKIES_LAYER_SKIP)
/*
 * A model with see-through strips is drawn twice: draw_pass 3 to 6 record the strips with
 * attribute 8 for sorting by depth, and pass 2 draws the rest. In the layered pass every body part
 * has its textures and materials set, twice over in pass 4, though only a few have such a strip;
 * and for a character with none its whole skeleton is posed and transformed for a recording that is
 * then thrown away. Retail has a scan for the second case (above) and never enables it; its flag
 * 0x4000 would also move models to another drawing path. These answer for one part and for a
 * tree. A tree's answer is kept by the root's address and what the root holds, until any model file is loaded
 * (tree_known). The third says that every such strip uses only vertices of its own part, so the
 * layered pass need not transform those of the parts it does not draw.
 */
enum { LAYERS_FOUND = 1, LAYERS_OWN = 2, TREE_BOUNDED = 4 }; /* the last: every model can be left out by its box: skies_scenery_begin */
static u32 tree_known(const NjObject *root);
extern u32 skies_model_chunks_relocated; /* counts the model files loaded: src/engine/resource/model_chunk.c */
extern s32 draw_pass;
extern f32 model_projection[4][4]; /* view.c: the 3D projection the drawers load */
extern f32 (*matrix_stack_top)[4]; /* matrix.c: the current matrix */
extern s32 chunk_draw_flags;
extern s32 forced_strip_keep_mask, forced_strip_set_mask;

static int strips_layered(const s16 *cursor) {
    s16 word;
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op == 4 || op == 5) {
            return 1; /* defines strips for another part to draw, or draws such: both must be walked */
        } else if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 count = *cursor++;
            cursor += count;
        } else {
            if ((word >> 8) & 8) {
                return 1;
            }
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return 0;
}

/* What the strip walkers' forced bits make of attribute 8: 1 all strips, 0 none, -1 as they are. */
static int forced_layered(void) {
    if ((chunk_draw_flags & 0x800) == 0) {
        return -1;
    }
    return (forced_strip_set_mask & 0x800) != 0 ? 1 : (forced_strip_keep_mask & 0x800) == 0 ? 0 : -1;
}

int skies_strips_draw(const s16 *strips) {
    int forced;
    if (draw_pass < 3) {
        return 1;
    }
    forced = forced_layered();
    return forced >= 0 ? forced : strips_layered(strips);
}

static int tree_layered(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        if ((model != 0 && model->plist != 0 && strips_layered((const s16 *)HOST(model->plist))) ||
            tree_layered((const NjObject *)HOST(node->child))) {
            return 1;
        }
    }
    return 0;
}

/* Whether a part's layered strips use only the vertices its own list makes. */
static int model_own(const NjChunkModel *model) {
    const u32 *vertices;
    const s16 *cursor;
    s16 word;
    u32 first, count;
    if (model->vlist == 0) {
        return 0;
    }
    vertices = (const u32 *)HOST(model->vlist);
    if ((vertices[0] & 0xFF) == 0xFF) {
        return 0;
    }
    first = vertices[1] & 0xFFFF;
    count = vertices[1] >> 16;
    if ((vertices[(vertices[0] >> 16) + 1] & 0xFF) != 0xFF) {
        return 0; /* more than one list: not followed */
    }
    cursor = (const s16 *)HOST(model->plist);
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op == 4 || op == 5) {
            return 0;
        } else if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 size = *cursor++;
            cursor += size;
        } else {
            if ((word >> 8) & 8) {
                const s16 *at = cursor + 2;
                const s32 step = (op == 0x40 ? 1 : 3) + ((cursor[1] >> 14) & 3);
                s32 strips = cursor[1] & 0x3FFF;
                if (op > 0x42) {
                    return 0;
                }
                for (; strips != 0; strips--) {
                    s32 left = *at < 0 ? -*at : *at;
                    for (at++; left != 0; left--, at += step) {
                        if ((u32)(u16)*at - first >= count) {
                            return 0;
                        }
                    }
                }
            }
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return 1;
}

static int tree_own(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        if (model != 0) {
            const u32 *vertices = (const u32 *)HOST(model->vlist);
            if (vertices != 0 && (vertices[0] & 0xFF) == 0x2C) {
                return 0; /* weighted: parts add to each other's vertices */
            }
            if (model->plist != 0 && strips_layered((const s16 *)HOST(model->plist)) && !model_own(model)) {
                return 0;
            }
        }
        if (!tree_own((const NjObject *)HOST(node->child))) {
            return 0;
        }
    }
    return 1;
}

static int own_only; /* the tree being drawn is one whose idle parts need no transform */

/* A part in a pass that draws none of its strips, whose vertices no other part uses. */
int skies_part_idle(const s16 *strips) {
    return own_only && (strips == 0 || !strips_layered(strips));
}

/* `plain`: the staged command changes no vertices on the way (no shape motion). */
void skies_tree_begin(const NjObject *root, int plain) {
    own_only = plain && draw_pass >= 3 && root != 0 && forced_layered() < 0 && (tree_known(root) & LAYERS_OWN) != 0;
}

void skies_tree_end(void) { own_only = 0; }

/*
 * Scenery off screen. A place is one tree of many models, drawn without a motion, and retail never turns
 * its bounding sphere test on (chunk_draw_flags 0x100): in the ruins of session 39 of the playthrough half
 * the draws of a frame are off screen, each transformed and sent all the same. A tree whose every model
 * uses only the vertices of its own list can leave out the models whose box is wholly beyond one side of
 * the view: their chunks of blending, texture and material are still applied, for the model after may go by
 * them. SKIES_SCENERY_SKIP=0 turns it off. A build with SKIES_SCENERY_CHECK looks at every vertex of each
 * model left out.
 */
static int strips_own(const s16 *cursor, u32 first, u32 end) {
    s16 word;
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op == 4 || op == 5) {
            return 0;
        } else if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 size = *cursor++;
            cursor += size;
        } else {
            const s16 *at = cursor + 2;
            const s32 step = (op == 0x40 ? 1 : 3) + ((cursor[1] >> 14) & 3);
            s32 strips = cursor[1] & 0x3FFF;
            if (op > 0x42) {
                return 0;
            }
            for (; strips != 0; strips--) {
                s32 left = *at < 0 ? -*at : *at;
                for (at++; left != 0; left--, at += step) {
                    if ((u32)(u16)*at < first || (u32)(u16)*at >= end) {
                        return 0;
                    }
                }
            }
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return 1;
}

/* Which strips a list has: 1 plain, 2 blended (a list strips_own takes). */
static int strips_passes(const s16 *cursor) {
    int passes = 0;
    s16 word;
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 size = *cursor++;
            cursor += size;
        } else {
            passes |= (word >> 8) & 8 ? 2 : 1;
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return passes;
}

/* The box of a model's own vertices, kept by the model's address. The sphere a model carries will not do:
 * in the same ruins 28 models have vertices outside theirs. When a model file is loaded the trees are scanned again and
 * so their boxes measured again; and a box is of the two lists the model held then. */
typedef struct ModelBox {
    const NjChunkModel *model;
    GuestPtr vlist, plist;
    f32 middle[3], half[3];
    unsigned char kind, passes; /* of its last vertex list; which strips it has: 1 plain, 2 blended */
    unsigned char moving;       /* its vertices are changed as it is drawn: never left out (skies_scenery_moves) */
} ModelBox;
enum { BOXES = 8192, BOX_TRIES = 8 };
static ModelBox boxes[BOXES];

/* Measures a model's box; 0 when it has weighted vertices, or strips that use another model's. */
static int model_measure(const NjChunkModel *model, ModelBox *box) {
    const u32 *at = (const u32 *)HOST(model->vlist);
    f32 low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
    u32 first = 0, end = 0;
    unsigned char last = 0;
    int i;
    if (at == 0) {
        return 0;
    }
    for (; (at[0] & 0xFF) != 0xFF; at += (at[0] >> 16) + 1) {
        const u32 kind = at[0] & 0xFF, words = (at[0] >> 16) - 1, count = at[1] >> 16, from = at[1] & 0xFFFF;
        const u32 step = count != 0 ? words / count : 0;
        const f32 *v = (const f32 *)(at + 2);
        u32 k;
        if (kind == 0x2C || kind < 0x22 || kind > 0x2B || step < 3 || words % count != 0 || (end != 0 && from != end)) {
            return 0;
        }
        first = end == 0 ? from : first;
        last = (unsigned char)kind;
        end = from + count;
        for (k = 0; k < count; k++, v += step) {
            for (i = 0; i < 3; i++) {
                if (!(v[i] > -1e9f && v[i] < 1e9f)) {
                    return 0;
                }
                low[i] = v[i] < low[i] ? v[i] : low[i];
                high[i] = v[i] > high[i] ? v[i] : high[i];
            }
        }
    }
    if (end == 0 || !strips_own((const s16 *)HOST(model->plist), first, end)) {
        return 0;
    }
    box->moving = box->model == model && box->moving;
    box->model = model;
    box->vlist = model->vlist, box->plist = model->plist;
    box->kind = last;
    box->passes = (unsigned char)strips_passes((const s16 *)HOST(model->plist));
    for (i = 0; i < 3; i++) {
        box->middle[i] = 0.5f * (low[i] + high[i]);
        box->half[i] = 0.5f * (high[i] - low[i]);
    }
    return 1;
}

/* The place a model's box has in the table, or the one it would take. */
static ModelBox *box_place(const NjChunkModel *model) {
    const u32 home = (u32)(((unsigned long)model >> 3) * 2654435761ul >> 7);
    u32 k;
    for (k = 0; k < BOX_TRIES; k++) {
        ModelBox *box = &boxes[(home + k) % BOXES];
        if (box->model == model) {
            return box;
        }
    }
    for (k = 0; k < BOX_TRIES; k++) {
        ModelBox *box = &boxes[(home + k) % BOXES];
        if (box->model == 0) {
            return box;
        }
    }
    for (k = 0; k < BOX_TRIES && boxes[(home + k) % BOXES].moving; k++) {
    }
    return &boxes[(home + k) % BOXES];
}

static int tree_bounded(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        if ((model != 0 && model->plist != 0 && !model_measure(model, box_place(model))) || !tree_bounded((const NjObject *)HOST(node->child))) {
            return 0;
        }
    }
    return 1;
}

static u32 trees_scanned;

#if defined(SKIES_SCENERY_CHECK)
/* tree_bounded without a word to the table of boxes. */
static int tree_still_bounded(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        ModelBox box = {0};
        if ((model != 0 && model->plist != 0 && !model_measure(model, &box)) || !tree_still_bounded((const NjObject *)HOST(node->child))) {
            return 0;
        }
    }
    return 1;
}
#endif

/*
 * What a tree was found to hold, by the root's address, its model and its links, and looked for anew after any model file is
 * loaded. Not in flags of the root node, where it was once: the game sets 0x80000000 on every node of a battle model as it
 * loads (battle_model_skip_chunk_headers) and tells a tree from a file by it (chunk_edit.c), so a battle's stage read as
 * one whose models can all be left out, whatever the scan found.
 */
typedef struct KnownTree {
    const NjObject *root;
    GuestPtr model, child, next;
    u32 loaded, holds;
} KnownTree;
enum { TREES = 1024, TREE_TRIES = 4 };

#if defined(SKIES_SCENERY_CHECK)
#include <stdio.h>
static unsigned long trees_changed, trees_changed_unloaded, trees_stale;

/* What a node kept over a change would have been wrong about. */
static void tree_check_changed(const KnownTree *before, const KnownTree *now) {
    if (before->root == now->root) {
        const int unloaded = before->loaded == now->loaded;
        trees_changed_unloaded += unloaded;
        if (before->holds != now->holds && ++trees_changed < 20) {
            fprintf(stderr, "SCENERY CHECK: tree %p held %u, now %u%s (model %x to %x)\n", (const void *)now->root, before->holds,
                    now->holds, unloaded ? ", no file loaded between" : "", before->model, now->model);
        }
    }
}

/* Whether trees not looked at again still hold what they did. */
static void tree_check_stands(const KnownTree *tree) {
    static unsigned long asked;
    u32 holds;
    if (++asked % 61 != 0) { /* one in so many: a look at a place takes as long as drawing it */
        return;
    }
    holds = (!tree_layered(tree->root) ? 0 : tree_own(tree->root) ? LAYERS_FOUND | LAYERS_OWN : LAYERS_FOUND) |
            (tree_still_bounded(tree->root) ? TREE_BOUNDED : 0);
    if (holds != tree->holds && ++trees_stale < 20) {
        fprintf(stderr, "SCENERY CHECK: tree %p is kept as %u and holds %u\n", (const void *)tree->root, tree->holds, holds);
    }
}
#endif

static u32 tree_known(const NjObject *root) {
    static KnownTree trees[TREES];
    const u32 home = (u32)(((unsigned long)root >> 3) * 2654435761ul >> 9);
    KnownTree *tree = &trees[home % TREES];
    u32 k;
    for (k = 0; k < TREE_TRIES; k++) {
        KnownTree *at = &trees[(home + k) % TREES];
        if (at->root == root || at->root == 0 || at->loaded != skies_model_chunks_relocated) {
            tree = at;
            if (at->root == root) {
                break;
            }
        }
    }
    if (tree->root != root || tree->model != root->model || tree->child != root->child || tree->next != root->next ||
        tree->loaded != skies_model_chunks_relocated) {
#if defined(SKIES_SCENERY_CHECK)
        const KnownTree before = *tree;
#endif
        trees_scanned++;
        *tree = (KnownTree){root, root->model, root->child, root->next, skies_model_chunks_relocated, 0};
        tree->holds = (!tree_layered(root) ? 0 : tree_own(root) ? LAYERS_FOUND | LAYERS_OWN : LAYERS_FOUND) |
                      (tree_bounded(root) ? TREE_BOUNDED : 0);
#if defined(SKIES_SCENERY_CHECK)
        tree_check_changed(&before, tree);
    } else {
        tree_check_stands(tree);
#endif
    }
    return tree->holds;
}

/*
 * skies_scenery_moves (the port's): a node's vertices are about to be changed in place, as a battle waves a stage's water
 * (chunk_edit_wave_vertices, battle_stage_wave_vertices) and the field its own (vertex_set.c), so its model's box no longer holds them: it is drawn wherever
 * it is, until its place in the table is another model's.
 */
void skies_scenery_moves(const NjObject *node) {
    const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
    if (model != 0) {
        ModelBox *box = box_place(model);
        if (box->model != model) { /* not measured yet, or not kept: its lists are not these, so it will be */
            *box = (ModelBox){0};
            box->model = model;
        }
        box->moving = 1;
    }
}

int skies_tree_draws(NjObject *root) {
    int forced;
    if (draw_pass < 3 || root == 0) {
        return 1;
    }
    forced = forced_layered();
    if (forced >= 0) {
        return forced;
    }
    return (tree_known(root) & LAYERS_FOUND) != 0;
}

static int scenery_skipped = -1; /* a tree drawn without a motion, its models bounded: those off screen are left out */
static int scenery_tree;
/*
 * What a strip sets lasts: a model with colours in its vertices is drawn with the light the model before it loaded, and so
 * is what comes after the tree (the Little Jack beside the forest of session 24, frame 33,750, was lit up to 16 levels of
 * 255 differently). So the last models left out whose settings may be gone by are noted, and their settings made, without
 * their strips, before a model that does not make its own and when the tree ends.
 */
static const NjChunkModel *due_all, *due_some; /* one that sets colours and lights; one after it that may set some */
static const NjChunkModel *last_left_out;      /* the tree's last model so far, when it was left out */
static s32 (*scenery_drawer)(NjChunkModel *model);
static int scenery_lit, scenery_plain, settings_alone;
u32 skies_scenery_streams; /* while such a tree is drawn: its number changes whenever a tree is seen for the first time, so what
                            * strips_direct.c keeps of a strip list by its address is of this place */
#if defined(SKIES_SCENERY_CHECK)
static const NjObject *scenery_root;
static unsigned long checked_models, checked_out, checked_wrong, trees_bounded, trees_not;
void skies_scenery_check_end(void);
#endif

void skies_scenery_begin(NjObject *root, s32 (*drawer)(NjChunkModel *model), int lit) {
    if (scenery_skipped < 0) {
        const char *said = getenv("SKIES_SCENERY_SKIP");
        scenery_skipped = said == 0 ? 1 : said[0] - '0'; /* 2: every model's settings are made, to look for one that is missed */
#if defined(SKIES_SCENERY_CHECK)
        atexit(skies_scenery_check_end);
#endif
    }
    if (scenery_skipped && root != 0) {
        scenery_tree = (tree_known(root) & TREE_BOUNDED) != 0;
        last_left_out = due_all = due_some = 0;
        skies_scenery_streams = scenery_tree ? trees_scanned : 0;
        scenery_drawer = drawer;
        scenery_lit = lit == 1;
        scenery_plain = lit == 2;
#if defined(SKIES_SCENERY_CHECK)
        scenery_root = root;
        *(scenery_tree ? &trees_bounded : &trees_not) += 1;
#endif
    }
}

/* The settings of the models that are due, in the tree's order. */
static void settings_make(void) {
    const NjChunkModel *const due[3] = {due_all, due_some, last_left_out};
    int i;
    settings_alone = 1;
    for (i = 0; i < 3; i++) {
        if (due[i] != 0 && (i == 2 ? due[2] != due_all && due[2] != due_some : 1)) {
            scenery_drawer((NjChunkModel *)due[i]);
        }
    }
    settings_alone = 0;
    last_left_out = due_all = due_some = 0;
}

void skies_scenery_end(void) {
    if (scenery_tree) {
        settings_make();
    }
    scenery_tree = 0;
    skies_scenery_streams = 0;
}

/* Whether a model sets the colours and lights itself (2), may set some of it (1) or none (0): chunk_cpu.c's strip walkers. */
static int model_sets(const ModelBox *box) {
    if (scenery_plain) { /* chunk_cpu_walk_strips_plain notes what is due itself */
        return 0;
    }
    if (box->kind == 0x29 || (box->kind == 0x2B && !scenery_lit)) {
        return 2;
    }
    return scenery_lit || (box->kind != 0x2A && box->kind != 0x23);
}


/* The sides of the view in view space, from the projection the drawers load (model_projection, which
 * --widescreen widens too), each a unit normal and an offset: a point is inside when all six are >= 0. */
static const f32 (*view_sides(void))[4] {
    static f32 sides[6][4], held[6];
    const f32 now[6] = {model_projection[0][0], model_projection[0][2], model_projection[1][1],
                        model_projection[1][2], model_projection[2][2], model_projection[2][3]};
    int i;
    if (__builtin_memcmp(held, now, sizeof(held)) != 0) {
        const f32 rows[6][4] = {{now[0], 0, now[1] - 1.0f, 0}, {-now[0], 0, -now[1] - 1.0f, 0},
                                {0, now[2], now[3] - 1.0f, 0}, {0, -now[2], -now[3] - 1.0f, 0},
                                {0, 0, now[4] - 1.0f, now[5]}, {0, 0, -now[4], -now[5]}}; /* depth runs from -w to 0 */
        for (i = 0; i < 6; i++) {
            const f32 size = __builtin_sqrtf(rows[i][0] * rows[i][0] + rows[i][1] * rows[i][1] + rows[i][2] * rows[i][2]);
            const f32 by = size > 1e-12f ? 1.0f / size : 0.0f; /* a side with no slope leaves nothing out */
            sides[i][0] = rows[i][0] * by, sides[i][1] = rows[i][1] * by, sides[i][2] = rows[i][2] * by;
            sides[i][3] = size > 1e-12f ? rows[i][3] * by : 0.0f;
        }
        __builtin_memcpy(held, now, sizeof(held));
    }
    return (const f32 (*)[4])sides;
}

#if defined(SKIES_SCENERY_CHECK)
static unsigned long checked_moved;
static void check_out(const NjChunkModel *model, const f32 *side, const f32 (*m)[4]) {
    const u32 *at = (const u32 *)HOST(model->vlist);
    int wrong = 0;
    for (; at != 0 && (at[0] & 0xFF) != 0xFF; at += (at[0] >> 16) + 1) {
        const u32 count = at[1] >> 16, step = count ? ((at[0] >> 16) - 1) / count : 0;
        const f32 *v = (const f32 *)(at + 2);
        u32 k;
        for (k = 0; k < count; k++, v += step) {
            f32 d = side[3];
            int i;
            for (i = 0; i < 3; i++) {
                d += side[i] * (m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2] + m[i][3]);
            }
            wrong += !(d < 0.0f);
        }
    }
    checked_out++;
    {
        ModelBox now = {0};
        const ModelBox *box = box_place(model);
        int i, moved = !model_measure(model, &now);
        for (i = 0; i < 3; i++) {
            moved |= now.middle[i] != box->middle[i] || now.half[i] != box->half[i];
        }
        if (moved && ++checked_moved < 20) {
            fprintf(stderr, "SCENERY CHECK: model %p of tree %p has moved vertices: %g %g %g (half %g %g %g), now %g %g %g (half %g %g %g)\n", (const void *)model,
                    (const void *)scenery_root, box->middle[0], box->middle[1], box->middle[2], box->half[0], box->half[1], box->half[2],
                    now.middle[0], now.middle[1], now.middle[2], now.half[0], now.half[1], now.half[2]);
        }
    }
    if (wrong && ++checked_wrong < 50) {
        fprintf(stderr, "SCENERY CHECK: a model left out has %d vertices inside (its sphere %g)\n", wrong, model->radius);
    }
}
void skies_scenery_check_end(void) {
    fprintf(stderr, "SCENERY CHECK: %lu left out had vertices moved since they were measured\n", checked_moved);
    fprintf(stderr, "SCENERY CHECK: trees looked at %u times for %u files loaded; %lu held other things then, %lu changed with no file loaded, %lu stale\n",
            trees_scanned, skies_model_chunks_relocated, trees_changed, trees_changed_unloaded, trees_stale);
    fprintf(stderr, "SCENERY CHECK: %lu models, %lu off screen, %lu of them wrongly; trees drawn %lu bounded, %lu not\n",
            checked_models, checked_out, checked_wrong, trees_bounded, trees_not);
}
#endif

/* Whether the model about to be drawn under the current matrix lies wholly beyond one side of the view: 1, or 2 when
 * its settings are wanted without its strips (skies_scenery_end). */
int skies_scenery_off_screen(const NjChunkModel *model) {
    const f32 (*m)[4] = (const f32 (*)[4])matrix_stack_top;
    const f32 (*sides)[4];
    ModelBox *box;
    f32 at[3];
    int i;
    if (!scenery_tree || model->plist == 0) {
        return 0;
    }
    if (settings_alone) {
        return 2;
    }
    box = box_place(model);
    if ((box->model != model || box->vlist != model->vlist || box->plist != model->plist) && !model_measure(model, box)) {
        return 0;
    }
    if (box->moving) {
        return 0;
    }
    sides = view_sides();
    for (i = 0; i < 3; i++) {
        at[i] = m[i][0] * box->middle[0] + m[i][1] * box->middle[1] + m[i][2] * box->middle[2] + m[i][3];
    }
#if defined(SKIES_SCENERY_CHECK)
    checked_models++;
#endif
    for (i = 0; i < 6; i++) {
        const f32 *n = sides[i];
        f32 reach = 0.0f;
        int j;
        for (j = 0; j < 3; j++) {
            const f32 along = (n[0] * m[0][j] + n[1] * m[1][j] + n[2] * m[2][j]) * box->half[j];
            reach += along < 0.0f ? -along : along;
        }
        if (n[0] * at[0] + n[1] * at[1] + n[2] * at[2] + n[3] < -(reach * 1.01f + 0.01f)) {
#if defined(SKIES_SCENERY_CHECK)
            check_out(model, n, m);
#endif
            if (scenery_skipped == 2 || (chunk_draw_flags & 0x800) != 0) { /* strips drawn as other than they are */
                return 2;
            }
            if ((box->passes & (draw_pass == 1 ? 3 : draw_pass == 2 ? 1 : 2)) != 0) {
                const int sets = model_sets(box);
                last_left_out = model;
                due_some = sets == 1 ? model : sets == 2 ? 0 : due_some;
                due_all = sets == 2 ? model : due_all;
            }
            return 1;
        }
    }
    if ((box->passes & (draw_pass == 1 ? 3 : draw_pass == 2 ? 1 : 2)) != 0) {
        if (model_sets(box) != 2 && (due_all != 0 || due_some != 0)) {
            settings_make();
        }
        last_left_out = due_all = due_some = 0;
    }
    return 0;
}

/* What the drawer would have noted of the vertex list it did not transform: the kind of its last chunk. */
u32 skies_vertex_kind(const u32 *cursor, u32 kind) {
    for (; (cursor[0] & 0xFF) != 0xFF; cursor += (cursor[0] >> 16) + 1) {
        kind = cursor[0] & 0x7FFF;
    }
    return kind;
}
#endif
