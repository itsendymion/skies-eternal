/*
 * GX texture and TLUT object adapters, and the GX calls whose SDK form differs
 * from aurora's.
 *
 * The game keeps GXTexObj (0x20 bytes) and GXTlutObj (0x0C bytes) in GameCube-sized
 * storage, often inside its own structures, and may copy them by value. Aurora's
 * objects are larger (0x40 and 0x28), and aurora gives each initialized texture
 * object an ID it caches uploads by, so they must persist. Each object the game
 * initializes therefore gets an aurora object in a pool, and the game's storage
 * holds a tag and the pool index:
 *
 * - init on storage already tagged by the same address reuses that entry, so the
 *   pool grows only with the number of distinct addresses the game uses;
 * - a byte copy carries the tag, so loading a copy loads the original's entry;
 *   changing a copy (its LOD) first gives it an entry of its own.
 *
 * No game code reads the hardware fields of these objects directly; it goes through
 * the SDK calls adapted here.
 *
 * Texture copies. Aurora keeps a GXCopyTex result in a GPU texture registered by its
 * destination address and samples that texture whenever a texture object points
 * there; RAM is never written. When the game later reuses that memory for something
 * else (a texture read from the disc, say), aurora would still show the old copy.
 * The adapter therefore writes a signature at the destination, as the console's copy
 * overwrites it, and loading a texture object whose data is a copy destination with
 * the signature gone drops aurora's copy, so the RAM content is drawn. A copy whose
 * pixels do not fill its destination is placed as the console places it, from the
 * texture's first texel (src/sdk/gx_copy.cpp).
 */

#include "bridge.h"
#include "platform.h"

#include <stdint.h>

#include <dolphin/gx/GXExtra.h>
#include <dolphin/gx/GXGet.h>

#define TEX_TAG 0x534B5458u  /* "SKTX" */
#define COPY_TAG 0x534B4350u /* "SKCP" */
#define MAX_COPIES 64
#define TLUT_TAG 0x534B544Cu /* "SKTL" */

typedef struct TexLod {
    GXTexFilter min_filter;
    GXTexFilter mag_filter;
    f32 min_lod;
    f32 max_lod;
    f32 lod_bias;
    GXBool bias_clamp;
    GXBool edge_lod;
    GXAnisotropy max_aniso;
} TexLod;

typedef struct TexEntry {
    const void *owner;
    GXTexObj obj;
    TexLod lod; /* aurora has no GXGetTexObjLODAll; kept for fn_80250228 */
} TexEntry;

typedef struct TlutEntry {
    const void *owner;
    GXTlutObj obj;
} TlutEntry;

/* A pool that grows by doubling; entries move, which is fine because aurora copies
 * an object's state when it is loaded. */
typedef struct Pool {
    void *entries;
    u32 count;
    u32 capacity;
    size_t size;
    const char *what;
} Pool;

static Pool tex_pool = {NULL, 0, 0, sizeof(TexEntry), "texture objects"};
static Pool tlut_pool = {NULL, 0, 0, sizeof(TlutEntry), "TLUT objects"};

static void *pool_at(Pool *pool, u32 index) { return (char *)pool->entries + (size_t)index * pool->size; }

static u32 pool_add(Pool *pool) {
    if (pool->count == pool->capacity) {
        u32 capacity = pool->capacity ? pool->capacity * 2 : 1024;
        void *entries = realloc(pool->entries, (size_t)capacity * pool->size);
        if (entries == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for %u %s", capacity, pool->what);
            skies_exit(1);
        }
        pool->entries = entries;
        pool->capacity = capacity;
    }
    memset(pool_at(pool, pool->count), 0, pool->size);
    return pool->count++;
}

/* The pool index tagged in the game's storage, or -1. */
static s64 tagged(const Pool *pool, const void *game, u32 tag) {
    u32 words[2];
    memcpy(words, game, sizeof(words));
    return words[0] == tag && words[1] < pool->count ? (s64)words[1] : -1;
}

static void tag(void *game, u32 tag_value, u32 index) {
    u32 words[2] = {tag_value, index};
    memcpy(game, words, sizeof(words));
}

/* The entry this storage owns, creating it (or taking over a copy) when needed. */
static TexEntry *tex_own(void *game) {
    s64 index = tagged(&tex_pool, game, TEX_TAG);
    TexEntry *entry;
    if (index >= 0 && ((TexEntry *)pool_at(&tex_pool, (u32)index))->owner == game) {
        return pool_at(&tex_pool, (u32)index);
    }
    {
        u32 fresh = pool_add(&tex_pool);
        entry = pool_at(&tex_pool, fresh);
        if (index >= 0) {
            *entry = *(TexEntry *)pool_at(&tex_pool, (u32)index); /* a copy diverging from its original */
        }
        entry->owner = game;
        tag(game, TEX_TAG, fresh);
    }
    return entry;
}

static TexEntry *tex_find(const void *game) {
    s64 index = tagged(&tex_pool, game, TEX_TAG);
    if (index < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "texture object %p was never initialized", game);
        return NULL;
    }
    return pool_at(&tex_pool, (u32)index);
}

static void default_lod(TexEntry *entry, u16 width, u16 height, GXBool mipmap) {
    u32 size = width > height ? width : height;
    int log2 = 0;
    while (size > 1) {
        size >>= 1;
        log2++;
    }
    entry->lod.min_filter = mipmap ? GX_LIN_MIP_LIN : GX_LINEAR;
    entry->lod.mag_filter = GX_LINEAR;
    entry->lod.min_lod = 0.0f;
    entry->lod.max_lod = mipmap ? (f32)log2 : 0.0f;
    entry->lod.lod_bias = 0.0f;
    entry->lod.bias_clamp = GX_FALSE;
    entry->lod.edge_lod = GX_TRUE;
    entry->lod.max_aniso = GX_ANISO_1;
}

/* GXInitTexObj */
void fn_8024FDD0(void *game, void *image, int width_wide, int height_wide, GXTexFmt format, GXTexWrapMode wrap_s,
                 GXTexWrapMode wrap_t, int mipmap_wide) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u16 width = (u16)width_wide; u16 height = (u16)height_wide; GXBool mipmap = (GXBool)mipmap_wide;
    TexEntry *entry = tex_own(game);
    GXInitTexObj(&entry->obj, image, width, height, format, wrap_s, wrap_t, mipmap);
    default_lod(entry, width, height, mipmap);
}

/* GXInitTexObjCI */
void fn_80250044(void *game, void *image, int width_wide, int height_wide, GXCITexFmt format, GXTexWrapMode wrap_s,
                 GXTexWrapMode wrap_t, int mipmap_wide, u32 tlut) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u16 width = (u16)width_wide; u16 height = (u16)height_wide; GXBool mipmap = (GXBool)mipmap_wide;
    TexEntry *entry = tex_own(game);
    GXInitTexObjCI(&entry->obj, image, width, height, format, wrap_s, wrap_t, mipmap, tlut);
    default_lod(entry, width, height, mipmap);
}

/* GXInitTexObjLOD */
void fn_8025008C(void *game, GXTexFilter min_filter, GXTexFilter mag_filter, f32 min_lod, f32 max_lod, f32 lod_bias,
                 int bias_clamp_wide, int edge_lod_wide, GXAnisotropy max_aniso) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    GXBool bias_clamp = (GXBool)bias_clamp_wide; GXBool edge_lod = (GXBool)edge_lod_wide;
    TexEntry *entry;
    if (tagged(&tex_pool, game, TEX_TAG) < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "GXInitTexObjLOD on uninitialized texture object %p", game);
        return;
    }
    entry = tex_own(game);
    GXInitTexObjLOD(&entry->obj, min_filter, mag_filter, min_lod, max_lod, lod_bias, bias_clamp, edge_lod, max_aniso);
    /* The SDK stores these in register fields; read back as it would. */
    entry->lod.min_filter = min_filter;
    entry->lod.mag_filter = mag_filter;
    entry->lod.min_lod = (f32)(u8)(16.0f * (min_lod < 0.0f ? 0.0f : min_lod > 10.0f ? 10.0f : min_lod)) / 16.0f;
    entry->lod.max_lod = (f32)(u8)(16.0f * (max_lod < 0.0f ? 0.0f : max_lod > 10.0f ? 10.0f : max_lod)) / 16.0f;
    entry->lod.lod_bias = (f32)(s8)(32.0f * (lod_bias < -4.0f ? -4.0f : lod_bias > 3.99f ? 3.99f : lod_bias)) /
                          32.0f;
    entry->lod.bias_clamp = bias_clamp;
    entry->lod.edge_lod = edge_lod;
    entry->lod.max_aniso = max_aniso;
}

/* GXGetTexObjLODAll */
void fn_80250228(const void *game, GXTexFilter *min_filter, GXTexFilter *mag_filter, f32 *min_lod, f32 *max_lod,
                 f32 *lod_bias, GXBool *bias_clamp, GXBool *edge_lod, GXAnisotropy *max_aniso) {
    TexEntry *entry = tex_find(game);
    TexLod lod = {GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1};
    if (entry != NULL) {
        lod = entry->lod;
    }
    *min_filter = lod.min_filter;
    *mag_filter = lod.mag_filter;
    *min_lod = lod.min_lod;
    *max_lod = lod.max_lod;
    *lod_bias = lod.lod_bias;
    *bias_clamp = lod.bias_clamp;
    *edge_lod = lod.edge_lod;
    *max_aniso = lod.max_aniso;
}

typedef struct CopyMark {
    void *dest;
    u32 serial;
} CopyMark;

int skies_gx_copy_short(void *dest, GXBool clear);

static CopyMark copies[MAX_COPIES];
static u32 copy_serial;

/* GXCopyTex */
void fn_8024F2F0(void *dest, int clear_wide) {
    GXBool clear = (GXBool)clear_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u32 words[2];
    int slot = -1;
    GXEnd(); /* src/sdk/gx_draw.c */
    if (!skies_gx_copy_short(dest, clear)) { /* src/sdk/gx_copy.cpp */
        GXCopyTex(dest, clear);
    }
    for (int i = 0; i < MAX_COPIES; i++) {
        if (copies[i].dest == dest || (slot < 0 && copies[i].dest == NULL)) {
            slot = i;
            if (copies[i].dest == dest) {
                break;
            }
        }
    }
    if (slot < 0) {
        slot = (int)(copy_serial % MAX_COPIES); /* forget the oldest-numbered slot */
    }
    copies[slot].dest = dest;
    copies[slot].serial = ++copy_serial;
    words[0] = COPY_TAG;
    words[1] = copies[slot].serial;
    memcpy(dest, words, sizeof(words));
}

/* Drops aurora's copy at `data` when the memory no longer holds the copy's signature. */
static void check_copy(const void *data) {
    for (int i = 0; i < MAX_COPIES; i++) {
        if (copies[i].dest == data && data != NULL) {
            u32 words[2];
            memcpy(words, data, sizeof(words));
            if (words[0] != COPY_TAG || words[1] != copies[i].serial) {
                GXDestroyCopyTex(copies[i].dest);
                copies[i].dest = NULL;
            }
            return;
        }
    }
}

/* The texture objects last loaded into each map, for the wide-art check (gx_draw.c). */
static GXTexObj loaded[GX_MAX_TEXMAP];
static bool loaded_valid[GX_MAX_TEXMAP];

const GXTexObj *skies_gx_texture(GXTexMapID id) {
    return id < GX_MAX_TEXMAP && loaded_valid[id] ? &loaded[id] : NULL;
}

/* GXLoadTexObj */
void fn_802504A4(const void *game, GXTexMapID id) {
    TexEntry *entry = tex_find(game);
    GXEnd(); /* src/sdk/gx_draw.c */
    if (entry != NULL) {
        check_copy(GXGetTexObjData(&entry->obj));
        GXLoadTexObj(&entry->obj, id);
        if (id < GX_MAX_TEXMAP) {
            loaded[id] = entry->obj; /* a copy: the pool may move */
            loaded_valid[id] = true;
        }
    }
}

/* GXInitTlutObj */
void fn_802504F8(void *game, void *lut, GXTlutFmt format, int entries_wide) {
    u16 entries = (u16)entries_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    s64 index = tagged(&tlut_pool, game, TLUT_TAG);
    TlutEntry *entry;
    if (index < 0 || ((TlutEntry *)pool_at(&tlut_pool, (u32)index))->owner != game) {
        index = pool_add(&tlut_pool);
        tag(game, TLUT_TAG, (u32)index);
    }
    entry = pool_at(&tlut_pool, (u32)index);
    entry->owner = game;
    GXInitTlutObj(&entry->obj, lut, format, entries);
}

/* GXLoadTlut */
void fn_80250540(const void *game, u32 tlut) {
    s64 index = tagged(&tlut_pool, game, TLUT_TAG);
    GXEnd(); /* src/sdk/gx_draw.c */
    if (index < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "TLUT object %p was never initialized", game);
        return;
    }
    GXLoadTlut(&((TlutEntry *)pool_at(&tlut_pool, (u32)index))->obj, tlut);
}

/*
 * TMEM regions. Aurora uploads textures and palettes to the GPU itself and has no
 * TMEM to divide, so the game's region setup (render_setup_for_screen_size) is accepted and ignored.
 */

/* GXInitTlutRegion */
void GXInitTlutRegion(void *region, u32 tmem_address, u32 size) {
    (void)region;
    (void)tmem_address;
    (void)size;
}

/* GXSetTlutRegionCallback: returns the previous callback, as the SDK does. */
void *fn_802508AC(void *callback) {
    static void *current;
    void *previous = current;
    current = callback;
    return previous;
}

/* GXInvalidateTexRegion */
void fn_80250744(const void *region) { (void)region; }

/*
 * GXSetArray. Aurora's form also takes the array's size, because it copies the
 * array to the GPU, and its byte order. The SDK form has neither, so the size is
 * bounded by what an index can reach (16-bit indices, 65,536 entries) and by the end
 * of the memory the array lies in, so the copy never reads past it. Arrays in the
 * retail image are in host byte order (the loader swapped them); everything else is
 * disc data, which stays big-endian (plan section 3). Game code that builds arrays
 * in host order, or draws data a converter swapped, calls skies_gx_set_host_array.
 */
extern char *skies_heap_arena_lo;
extern char *skies_heap_arena_hi;
extern unsigned char skies_retail_image[];
extern const u32 skies_retail_image_size;

static void set_array(GXAttr attr, const void *base, u8 stride, bool little_endian) {
    const char *p = base;
    u32 size = 0x10000u * (stride ? stride : 1);

    if (p >= (const char *)skies_retail_image && p < (const char *)skies_retail_image + skies_retail_image_size) {
        u32 left = (u32)((const char *)skies_retail_image + skies_retail_image_size - p);
        size = size < left ? size : left;
        little_endian = true;
    } else if (skies_heap_arena_lo != NULL && p >= skies_heap_arena_lo && p < skies_heap_arena_hi) {
        u32 left = (u32)(skies_heap_arena_hi - p);
        size = size < left ? size : left;
    } else if (p != NULL) {
        static int warned;
        if (!warned) {
            warned = 1;
            skies_log(SKIES_LOG_WARNING, "skies::gx", "GXSetArray(%d, %p): array outside the game heap and data", attr,
                      base);
        }
    }
    skies_gx_array(attr, base, size, stride, little_endian); /* set when a primitive uses it (gx_draw.c) */
}

/*
 * fn_8024DA00: GXSetArray, the SDK form the game calls by address.
 *
 * Game: points the GPU at a vertex attribute array (positions, normals, colours, texture
 *   coordinates) for every indexed draw.
 * In: the attribute; the array's address; the stride (taken as int, narrowed to u8).
 * Out: nothing.
 * Side effects: hands aurora the array with a size bounded by 65,536 entries and by the end of
 *   the memory it lies in (the retail image, read in host order, or the game heap, read
 *   big-endian); logs once for an array outside both.
 * Confirmed: read from code; the size the SDK form lacks is the contract in
 *   docs/milestone-2-plan.md (section 4, "GXSetArray needs a size").
 */
void fn_8024DA00(GXAttr attr, const void *base, int stride_wide) {
    set_array(attr, base, (u8)stride_wide, false); /* skies: narrowed on entry, as on PowerPC (decision 0013) */
}

/* GXSetArray for game data a load-boundary converter put in host byte order (model
 * vertex lists, src/formats/model_data.c), which overrides pass here instead. */
void skies_gx_set_host_array(GXAttr attr, const void *base, u8 stride) { set_array(attr, base, stride, true); }

/*
 * GXSetBlendMode. Aurora implements three logic ops (clear, copy, no-op). The game's
 * full-screen shadow passes (screen_filter_clear_and_copy, screen_filter_draw_two_copies) also combine with OR and AND,
 * source and destination factors one, over colours that are 0 or full. On such values
 * OR is a saturating add and AND a product, so those two become blends; any other op
 * aurora lacks is drawn as a copy and logged once. With --real-clouds, the clouds are
 * told whether the mode blends (skies_real_clouds_blend_mode, src/features/graphics/real_clouds.cpp).
 */
void fn_80251A58(GXBlendMode mode, GXBlendFactor source, GXBlendFactor destination, GXLogicOp op) {
    GXEnd(); /* src/sdk/gx_draw.c */
    skies_bloom_note_blend(mode, source, destination, skies_cel_shade_perspective()); /* SKIES_BLOOM_SURVEY */
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_blend_mode((int)mode); /* which 3D draws blend */
    }
    if (mode == GX_BM_LOGIC) {
        switch (op) {
        case GX_LO_CLEAR:
        case GX_LO_COPY:
        case GX_LO_NOOP:
            break;
        case GX_LO_OR:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_COPY);
            return;
        case GX_LO_AND:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_COPY);
            return;
        default: {
            static int warned;
            if (!warned) {
                warned = 1;
                skies_log(SKIES_LOG_WARNING, "skies::gx", "logic op %d drawn as a copy", (int)op);
            }
            op = GX_LO_COPY;
            break;
        }
        }
    }
    GXSetBlendMode(mode, source, destination, op);
}
