/*
 * chunk_scan: the first time an object tree is posed by a motion, find out what its
 * models hold, so later draws can pick a drawer: whether any vertex chunk carries
 * weights (kind 0x2C) and whether any strip chunk has attribute bit 8. The answers go
 * in the root node's flags (0x4000 no weights, 0x8000 no such strip, 0x10000 scanned).
 *
 * The functions are in retail address order (0x802AB23C to 0x802AB340) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source (docs/override-changes.md).
 */

#include "guest.h"
#include "njobject.h"

typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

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
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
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
