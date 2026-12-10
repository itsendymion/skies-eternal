/*
 * Primitive and display list adapters.
 *
 * In the SDK the game was built against, GXEnd is an empty inline, so the game never
 * calls it: a primitive ends when its last vertex is written. Aurora's GXBegin
 * requires a GXEnd for the previous primitive, which closes the draw in its command
 * stream. So the port ends the open primitive at the first GX call that is not
 * vertex data: here before a primitive begins, a display list is recorded or called
 * and a recording ends; in every generated GX wrapper (tools/port/bridge.py) and the
 * object adapters that load state (gx_objects.c); and at the frame boundary
 * (VIWaitForRetrace). Game code may write vertices straight to the FIFO
 * (skies_fifo_*), which leaves the primitive open, as on the console. Bridge code
 * calls GXEnd through bridge.h, which makes it skies_gx_end.
 *
 * The game records display lists into its own render arena (display_list_open_recording,
 * display_list_open_first_recording) and replays them, and those from disc models, with GXCallDisplayList.
 * Aurora records into the game's buffer in the same big-endian command format, with
 * its own commands for host-only state (array and texture pointers), so a host list
 * can be longer than the console's. Aurora drops what does not fit; the adapter
 * reports a recording that filled its buffer.
 *
 * Indexed vertex arrays. The SDK's GXSetArray has no size, and aurora uploads an
 * array, from its base up to the size it is given, at the first draw after it is set.
 * The game points arrays at CPU-built render buffers and at each strip of a model
 * (a texture coordinate array per strip), so a size bounded only by what a 16-bit
 * index can reach would upload hundreds of kilobytes per strip and overflow aurora's
 * per-frame storage. So the bridge holds a primitive's vertex data until it closes,
 * reads the indices each indexed attribute uses (from the vertex descriptor and
 * attribute formats it tracks), and only then sets the arrays, each to the size its
 * indices reach (growing it when a later primitive reaches further), followed by the
 * primitive. An array still pending when a display list is called is set to its
 * bound, and a recording forgets which arrays aurora has, since a display list
 * records array loads without applying them.
 */

#include "bridge.h"
#include "platform.h"

#undef GXEnd
#undef GXSetVtxDesc
#undef GXClearVtxDesc
#undef GXSetVtxAttrFmt

static u32 recording_size;
static bool recording;

/* The vertex descriptor and attribute formats, as the game set them through the SDK. */
static u8 descriptor[GX_VA_MAX_ATTR];
static struct {
    u8 count;
    u8 type;
    u8 frac;
} formats[GX_MAX_VTXFMT][GX_VA_MAX_ATTR];

typedef struct {
    const void *base;
    u32 bound; /* what the base's memory allows (gx_objects.c) */
    u32 set;   /* the size aurora has, 0 while the array is pending */
    u8 stride;
    bool little_endian;
    bool valid;
} Array;
static Array arrays[GX_VA_MAX_ATTR];

static struct {
    bool open;
    GXPrimitive primitive;
    GXVtxFmt format;
    u16 vertices;
    u8 *data; /* the vertex bytes, in the FIFO's big-endian order */
    u32 length;
    u32 capacity;
} pending;

static GXAttr slot(GXAttr attr) { return attr == GX_VA_NBT ? GX_VA_NRM : attr; }

void skies_gx_set_vtx_desc(GXAttr attr, GXAttrType type) {
    skies_gx_end();
    if ((u32)slot(attr) < GX_VA_MAX_ATTR) {
        descriptor[slot(attr)] = (u8)type;
    }
    GXSetVtxDesc(attr, type);
}

void skies_gx_clear_vtx_desc(void) {
    skies_gx_end();
    memset(descriptor, 0, sizeof(descriptor));
    GXClearVtxDesc();
}

void skies_gx_set_vtx_attr_fmt(GXVtxFmt format, GXAttr attr, GXCompCnt count, GXCompType type, u8 frac) {
    skies_gx_end();
    if ((u32)format < GX_MAX_VTXFMT && (u32)slot(attr) < GX_VA_MAX_ATTR) {
        formats[format][slot(attr)].count = (u8)count;
        formats[format][slot(attr)].type = (u8)type;
        formats[format][slot(attr)].frac = frac;
    }
    GXSetVtxAttrFmt(format, attr, count, type, frac);
}

void skies_gx_array(GXAttr attr, const void *base, u32 bound, u8 stride, bool little_endian) {
    skies_gx_end();
    attr = slot(attr);
    if ((u32)attr >= GX_VA_MAX_ATTR) {
        return;
    }
    arrays[attr] = (Array){.base = base, .bound = bound, .stride = stride, .little_endian = little_endian,
                           .valid = true};
}

/* Sets an array to at least `size` bytes, growing it ahead of later primitives. */
static void set_array(int attr, u32 size) {
    Array *array = &arrays[attr];

    if (!array->valid || array->set >= size) {
        return;
    }
    if (size < array->set * 2) {
        size = array->set * 2;
    }
    if (size > array->bound) {
        size = array->bound;
    }
    array->set = size;
    GXSetArray((GXAttr)attr, array->base, size, array->stride, array->little_endian);
}

/* Sets every pending array to its bound (before a display list that may index it). */
static void set_all_arrays(void) {
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        set_array(attr, arrays[attr].bound);
    }
}

static void forget_arrays(void) {
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        arrays[attr].set = 0;
    }
}

static u32 component_size(u32 type) {
    switch (type) {
    case GX_U8:
    case GX_S8:
        return 1;
    case GX_U16:
    case GX_S16:
        return 2;
    default:
        return 4;
    }
}

static u32 colour_size(u32 type) {
    switch (type) {
    case GX_RGB565:
    case GX_RGBA4:
        return 2;
    case GX_RGB8:
    case GX_RGBA6:
        return 3;
    default:
        return 4;
    }
}

/* The bytes one attribute takes in a vertex of `format`, and how many indices. */
static u32 attribute_size(GXVtxFmt format, int attr, u32 *indices) {
    u32 type = descriptor[attr];
    u32 count = formats[format][attr].count;
    u32 comp = formats[format][attr].type;

    *indices = 0;
    if (type == GX_NONE) {
        return 0;
    }
    if (type == GX_INDEX8 || type == GX_INDEX16) {
        *indices = attr == GX_VA_NRM && count == GX_NRM_NBT3 ? 3 : 1;
        return *indices * (type == GX_INDEX8 ? 1 : 2);
    }
    if (attr < GX_VA_POS) {
        return 1; /* matrix indices */
    }
    switch (attr) {
    case GX_VA_POS:
        return component_size(comp) * (count == GX_POS_XY ? 2 : 3);
    case GX_VA_NRM:
        return component_size(comp) * (count == GX_NRM_XYZ ? 3 : 9);
    case GX_VA_CLR0:
    case GX_VA_CLR1:
        return colour_size(comp);
    default:
        return component_size(comp) * (count == GX_TEX_S ? 1 : 2);
    }
}

/* Sets the arrays the open primitive indexes, to the sizes its indices reach. */
static void set_used_arrays(void) {
    u32 offsets[GX_VA_MAX_ATTR];
    u32 counts[GX_VA_MAX_ATTR];
    u32 size = 0;

    for (int attr = 0; attr <= GX_VA_TEX7; attr++) {
        offsets[attr] = size;
        size += attribute_size(pending.format, attr, &counts[attr]);
    }
    if (size == 0 || pending.length != size * pending.vertices) {
        static int warned;
        if (!warned) {
            warned = 1;
            skies_log(SKIES_LOG_WARNING, "skies::gx",
                      "a primitive's %u bytes are not %u vertices of %u bytes; its arrays are set to their bounds",
                      pending.length, pending.vertices, size);
        }
        set_all_arrays();
        return;
    }
    for (int attr = GX_VA_POS; attr <= GX_VA_TEX7; attr++) {
        bool wide = descriptor[attr] == GX_INDEX16;
        u32 highest = 0;

        if (counts[attr] == 0 || !arrays[attr].valid) {
            continue;
        }
        for (u32 v = 0; v < pending.vertices; v++) {
            const u8 *index = pending.data + v * size + offsets[attr];
            for (u32 i = 0; i < counts[attr]; i++) {
                u32 value = wide ? (u32)index[2 * i] << 8 | index[2 * i + 1] : index[i];
                if (value > highest) {
                    highest = value;
                }
            }
        }
        set_array(attr, (highest + 1) * (arrays[attr].stride ? arrays[attr].stride : 1));
    }
}

/* A direct position component of the open primitive, big-endian, as a float. */
static float read_position(const u8 *p, u32 type, u8 frac) {
    u32 word;
    float value;

    switch (type) {
    case GX_U8:
        return ldexpf((float)p[0], -frac);
    case GX_S8:
        return ldexpf((float)(s8)p[0], -frac);
    case GX_U16:
        return ldexpf((float)(u16)(p[0] << 8 | p[1]), -frac);
    case GX_S16:
        return ldexpf((float)(s16)(p[0] << 8 | p[1]), -frac);
    default:
        word = (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
        memcpy(&value, &word, sizeof(value));
        return value;
    }
}

static void write_position(u8 *p, u32 type, u8 frac, float value) {
    float scaled = ldexpf(value, frac);
    u32 word;

    switch (type) {
    case GX_U8:
        p[0] = (u8)fminf(fmaxf(roundf(scaled), 0.0f), 255.0f);
        return;
    case GX_S8:
        p[0] = (u8)(s8)fminf(fmaxf(roundf(scaled), -128.0f), 127.0f);
        return;
    case GX_U16:
        word = (u32)fminf(fmaxf(roundf(scaled), 0.0f), 65535.0f);
        break;
    case GX_S16:
        word = (u16)(s16)fminf(fmaxf(roundf(scaled), -32768.0f), 32767.0f);
        break;
    default:
        memcpy(&word, &value, sizeof(word));
        p[0] = (u8)(word >> 24);
        p[1] = (u8)(word >> 16);
        p[2] = (u8)(word >> 8);
        p[3] = (u8)word;
        return;
    }
    p[0] = (u8)(word >> 8);
    p[1] = (u8)word;
}

/*
 * Widescreen (src/features/graphics/widescreen.c): each quad, triangle or line of a 2D
 * primitive, or a strip or fan whole, that spans the screen's width is stretched to the wide
 * frame's, drawn now or recorded into a display list. Only direct positions are
 * rewritten; a primitive whose positions are indexed (shared with other draws) is left
 * as it is. Returns 0 when none was moved, 2 when one was pinned to an edge
 * (skies_widescreen_pin), 1 when one was otherwise moved (stretched).
 */
static int widen_2d(void) {
    u32 offsets[GX_VA_MAX_ATTR];
    u32 counts[GX_VA_MAX_ATTR];
    u32 size = 0;
    u32 group;
    u32 type;
    u32 width;
    u8 frac;
    bool xyz;
    int widened = 0;

    /* A primitive recorded into a display list under the 2D projection is stretched as
     * it is recorded, read through the matrices loaded before the recording and in it
     * (skies_widescreen_record). */
    if (!skies_widescreen_2d() || descriptor[GX_VA_POS] != GX_DIRECT) {
        return 0;
    }
    for (int attr = 0; attr <= GX_VA_TEX7; attr++) {
        offsets[attr] = size;
        size += attribute_size(pending.format, attr, &counts[attr]);
    }
    if (size == 0 || pending.vertices == 0 || pending.length != size * pending.vertices) {
        return 0;
    }
    switch (pending.primitive) {
    case GX_QUADS:
        group = 4;
        break;
    case GX_TRIANGLES:
        group = 3;
        break;
    case GX_LINES:
        group = 2;
        break;
    case GX_POINTS:
        return 0;
    default: /* strips and fans: the whole primitive */
        group = pending.vertices;
        break;
    }
    if (group > SKIES_WIDESCREEN_VERTICES) {
        return 0; /* longer than any screen-wide sheet the game draws */
    }
    type = formats[pending.format][GX_VA_POS].type;
    frac = formats[pending.format][GX_VA_POS].frac;
    xyz = formats[pending.format][GX_VA_POS].count == GX_POS_XYZ;
    width = component_size(type);
    for (u32 first = 0; first + group <= pending.vertices; first += group) {
        static float x[SKIES_WIDESCREEN_VERTICES], y[SKIES_WIDESCREEN_VERTICES], z[SKIES_WIDESCREEN_VERTICES];
        static u8 ids[SKIES_WIDESCREEN_VERTICES];
        bool indexed = descriptor[GX_VA_PNMTXIDX] == GX_DIRECT;

        for (u32 v = 0; v < group; v++) {
            const u8 *vertex = pending.data + (first + v) * size;
            const u8 *position = vertex + offsets[GX_VA_POS];

            ids[v] = indexed ? vertex[offsets[GX_VA_PNMTXIDX]] : 0;
            x[v] = read_position(position, type, frac);
            y[v] = read_position(position + width, type, frac);
            z[v] = xyz ? read_position(position + 2 * width, type, frac) : 0.0f;
        }
        if (skies_trace_2d_callers_on() && !skies_trace_2d_stretched_on()) {
            skies_widescreen_trace((int)group, x, y, z, indexed ? ids : NULL, skies_gx_texture(GX_TEXMAP0));
        }
        static float traced_x[SKIES_WIDESCREEN_VERTICES];
        const bool trace_stretched = skies_trace_2d_stretched_on() && descriptor[GX_VA_TEX0] != GX_NONE;
        if (trace_stretched) {
            memcpy(traced_x, x, sizeof(float) * group);
        }
        const int moved = skies_widescreen_stretch((int)group, x, y, z, indexed ? ids : NULL);
        if (trace_stretched && moved == 1 && skies_widescreen_stretched()) {
            /* --trace-2d-stretched: a textured primitive the stretch widened, as drawn
             * before it. */
            skies_widescreen_trace((int)group, traced_x, y, z, indexed ? ids : NULL, skies_gx_texture(GX_TEXMAP0));
        }
        if (moved) {
            for (u32 v = 0; v < group; v++) {
                u8 *position = pending.data + (first + v) * size + offsets[GX_VA_POS];

                write_position(position, type, frac, x[v]);
                if (moved == 2) { /* pinned: the move may have a y and z part (a turned piece) */
                    write_position(position + width, type, frac, y[v]);
                    if (xyz) {
                        write_position(position + 2 * width, type, frac, z[v]);
                    }
                }
            }
            widened = moved == 2 ? 2 : widened == 0 ? 1 : widened;
        }
    }
    return widened;
}

/*
 * widen_art: draws a 2D picture as itself plus a growing quad at each side.
 *
 * Game: none (port; called by skies_gx_end for each closed 2D primitive in a wide frame).
 * In: the pending primitive: a 2D quad or 4-vertex strip with direct positions and
 *   texture coordinates, textured from GX_TEXMAP0 (the map the game's 2D pictures use).
 * Out: whether it was widened, so the stretch leaves it alone and it is not cut to 4:3.
 * Side effects: rewrites the pending primitive as triangles, split along the diagonal
 *   the game's quad or strip was (the emblem's four corners have four colours, which
 *   blend along it). Wide art (widescreen.c, skies_widescreen_art), a texture a
 *   --textures pack replaces with a wider image, keeps its place with its u remapped
 *   onto the wide image, and gains a quad at each side that grows: the side's edge
 *   vertices, copied at the edge and moved out, so the added texels show at the quad's
 *   scale in the edge's colours. A full-screen picture with no wide art, drawn while
 *   skies_widescreen_picture is on (the boot intro's text, the story pans, the emblem),
 *   is cut at the 4:3 edges and grows the same way (skies_widescreen_picture_sides):
 *   its sides repeat the texel column at each 4:3 edge out to the wide frame's sides,
 *   where the stretch would have widened the picture.
 * Confirmed: the emblem and the five story pans with the wide-art pack (2026-11-15);
 *   the intro text, pans and emblem in picture mode at 16:9 and 21:9 (2026-11-23,
 *   docs/widescreen.md).
 */
static bool widen_art(void) {
    static u8 *out;
    static u32 out_capacity;
    u32 offsets[GX_VA_MAX_ATTR];
    u32 counts[GX_VA_MAX_ATTR];
    u32 size = 0;
    u32 length = 0;
    const GXTexObj *texture;
    bool grown = false;
    const bool art = skies_widescreen_art_loaded() != 0;
    const bool pictures = skies_widescreen_picture_on() != 0;

    if (!art && !pictures) {
        return false; /* no pack, or none of its images is wide art; no picture drawn */
    }
    if (descriptor[GX_VA_POS] != GX_DIRECT || descriptor[GX_VA_TEX0] != GX_DIRECT ||
        formats[pending.format][GX_VA_TEX0].count != GX_TEX_ST) {
        return false;
    }
    if (pending.primitive != GX_QUADS && !(pending.primitive == GX_TRIANGLESTRIP && pending.vertices == 4)) {
        return false;
    }
    texture = skies_gx_texture(GX_TEXMAP0);
    if (texture == NULL) {
        return false;
    }
    for (int attr = 0; attr <= GX_VA_TEX7; attr++) {
        offsets[attr] = size;
        size += attribute_size(pending.format, attr, &counts[attr]);
    }
    if (size == 0 || pending.vertices % 4 != 0 || pending.length != size * pending.vertices) {
        return false;
    }
    if (out_capacity < size * pending.vertices / 4 * 18) {
        out_capacity = size * pending.vertices / 4 * 18; /* three quads of two triangles each */
        out = realloc(out, out_capacity);
        if (out == NULL) {
            out_capacity = 0;
            return false;
        }
    }
    {
        const u32 ptype = formats[pending.format][GX_VA_POS].type;
        const u8 pfrac = formats[pending.format][GX_VA_POS].frac;
        const u32 width = component_size(ptype);
        const u32 ttype = formats[pending.format][GX_VA_TEX0].type;
        const u8 tfrac = formats[pending.format][GX_VA_TEX0].frac;
        const bool strip = pending.primitive == GX_TRIANGLESTRIP;
        /* A strip's vertices in a quad's order, and each primitive's two triangles in
         * that order, so the corner colours blend across the same diagonal as drawn. */
        static const u32 strip_order[4] = {0, 1, 3, 2};
        static const u32 strip_triangles[6] = {0, 1, 3, 3, 1, 2};
        static const u32 quad_triangles[6] = {0, 1, 2, 0, 2, 3};
        const u32 *triangles = strip ? strip_triangles : quad_triangles;

        for (u32 first = 0; first < pending.vertices; first += 4) {
            const u8 *vertex[4];
            const u8 *corner[4];
            float x[4], y[4], u[4], kept[4], grown_x[4], grown_u[4];
            float corner_x[4], corner_u[4], main_x[4];
            bool moved[4];
            int low[4];
            int sides;
            bool edge = false;

            for (u32 v = 0; v < 4; v++) {
                vertex[v] = pending.data + (first + (strip ? strip_order[v] : v)) * size;
                x[v] = read_position(vertex[v] + offsets[GX_VA_POS], ptype, pfrac);
                y[v] = read_position(vertex[v] + offsets[GX_VA_POS] + width, ptype, pfrac);
                u[v] = read_position(vertex[v] + offsets[GX_VA_TEX0], ttype, tfrac);
            }
            sides = art ? skies_widescreen_art(texture, 4, x, u, low, kept, grown_x, grown_u) : 0;
            if (sides == 0 && pictures) {
                /* A full-screen picture without wide art (skies_widescreen_picture): drawn
                 * as at 4:3, its edge texel columns repeated out to the sides. */
                sides = skies_widescreen_picture_sides(texture, 4, x, u, low, main_x, kept, grown_x, grown_u);
                edge = sides != 0;
            }
            /* The quad as drawn (its u remapped when it is wide art), then each growing
             * side: its vertices moved out; the others replaced by their partner on that
             * side (the one at the nearest y), left at the edge. */
            for (int part = -1; part < 2; part++) {
                if (part >= 0 && (sides & (1 << part)) == 0) {
                    continue;
                }
                for (u32 v = 0; v < 4; v++) {
                    const int on_side = part >= 0 && low[v] == (part == 0);
                    u32 from = v;

                    if (part >= 0 && !on_side) {
                        float best = 1e30f;
                        for (u32 p = 0; p < 4; p++) {
                            if (low[p] == (part == 0) && fabsf(y[p] - y[v]) < best) {
                                best = fabsf(y[p] - y[v]);
                                from = p;
                            }
                        }
                    }
                    corner[v] = vertex[from];
                    /* A picture's quad is cut at the 4:3 edges (main_x), and its sides
                     * start there. */
                    moved[v] = on_side || edge;
                    corner_x[v] = on_side ? grown_x[v] : edge ? main_x[from] : x[from];
                    corner_u[v] = on_side || (edge && part >= 0) ? grown_u[on_side ? v : from] : kept[from];
                }
                for (u32 t = 0; t < 6; t++) {
                    const u32 v = triangles[t];
                    u8 *copy = out + length;

                    memcpy(copy, corner[v], size);
                    if (moved[v]) {
                        write_position(copy + offsets[GX_VA_POS], ptype, pfrac, corner_x[v]);
                    }
                    if (sides != 0) {
                        write_position(copy + offsets[GX_VA_TEX0], ttype, tfrac, corner_u[v]);
                    }
                    length += size;
                }
            }
            grown = grown || sides != 0;
        }
    }
    if (!grown) {
        return false;
    }
    if (pending.capacity < length) {
        u8 *data = realloc(pending.data, length);
        if (data == NULL) {
            return false;
        }
        pending.data = data;
        pending.capacity = length;
    }
    memcpy(pending.data, out, length);
    pending.length = length;
    pending.vertices = (u16)(length / size);
    pending.primitive = GX_TRIANGLES;
    return true;
}

/* Closes the open primitive: sets its arrays, then hands it to aurora. */
void skies_gx_end(void) {
    int widened;
    u32 i;

    if (!pending.open) {
        GXEnd();
        return;
    }
    pending.open = false;
    widened = widen_art() ? 1 : widen_2d();
    if (!recording) {
        /* 2D that does not fill the screen is cut to the centred 4:3 area, pinned 2D to
         * the centred HUD area (--hud-aspect). */
        skies_widescreen_clip(!skies_widescreen_2d() ? 0 : widened == 0 ? 1 : widened == 2 ? 2 : 0);
    }
    set_used_arrays();
    GXBegin(pending.primitive, pending.format, pending.vertices);
    for (i = 0; i + 4 <= pending.length; i += 4) {
        const u8 *b = pending.data + i;
        GXParam1u32((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]);
    }
    for (; i < pending.length; i++) {
        GXParam1u8(pending.data[i]);
    }
    pending.length = 0;
    GXEnd();
}

static void append(const u8 *bytes, u32 count) {
    if (pending.length + count > pending.capacity) {
        u32 capacity = pending.capacity ? pending.capacity * 2 : 0x10000;
        while (capacity < pending.length + count) {
            capacity *= 2;
        }
        pending.data = realloc(pending.data, capacity);
        if (pending.data == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for a primitive's vertices");
            skies_exit(1);
        }
        pending.capacity = capacity;
    }
    memcpy(pending.data + pending.length, bytes, count);
    pending.length += count;
}

/* The write-gather pipe. Retail units store vertex data straight to 0xCC008000; the
 * `wgpipe` transform (tools/port/transforms.py, decision 0004) turns each store into
 * one of these calls. An open primitive's vertex data waits for it to close; anything
 * else goes straight to aurora's FIFO. */
void skies_fifo_u8(unsigned char value) {
    if (pending.open) {
        append(&value, 1);
    } else {
        GXParam1u8(value);
    }
}

void skies_fifo_u16(unsigned short value) {
    if (pending.open) {
        u8 bytes[2] = {(u8)(value >> 8), (u8)value};
        append(bytes, 2);
    } else {
        GXParam1u16(value);
    }
}

void skies_fifo_u32(unsigned int value) {
    if (pending.open) {
        u8 bytes[4] = {(u8)(value >> 24), (u8)(value >> 16), (u8)(value >> 8), (u8)value};
        append(bytes, 4);
    } else {
        GXParam1u32(value);
    }
}

void skies_fifo_f32(float value) {
    u32 bits;

    memcpy(&bits, &value, sizeof(bits));
    skies_fifo_u32(bits);
}

/* GXBegin */
void fn_8024E478(GXPrimitive primitive, GXVtxFmt format, int vertices_wide) {
    u16 vertices = (u16)vertices_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    skies_gx_end();
    skies_trace_2d_callers_begin(); /* the drawer's stack, for --trace-2d-callers */
    skies_cel_shade_draw();         /* the frame drew 3D, if under a perspective projection */
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_begin(vertices, (int)format); /* a backdrop draws at the far plane */
    }
    pending.open = true;
    pending.primitive = primitive;
    pending.format = format;
    pending.vertices = vertices;
    pending.length = 0;
}

/* GXBeginDisplayList */
void fn_80251D80(void *list, u32 size) {
    skies_gx_end();
    forget_arrays();
    recording_size = size;
    recording = true;
    skies_widescreen_record(1);
    skies_frame_rate_list_begin(list); /* --fps: the list draws as the task recording it */
    GXBeginDisplayList(list, size);
}

/* GXEndDisplayList */
u32 fn_80251E48(void) {
    u32 length;

    skies_gx_end();
    recording = false;
    skies_widescreen_record(0);
    length = GXEndDisplayList();
    forget_arrays();
    if (length >= recording_size) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "a display list filled its %u-byte buffer; aurora dropped the rest",
                  recording_size);
    }
    return length;
}

/* GXCallDisplayList */
void fn_80251F1C(const void *list, u32 length) {
    skies_gx_end();
    if (!recording) {
        /* A list may load its own projection (disc models do), so whether it is 2D is
         * not known here: it is drawn under the game's scissor. */
        skies_widescreen_clip(0);
    }
    skies_cel_shade_draw();
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_begin(0, -1);
    }
    set_all_arrays();
    {
        /* --fps: a list a task recorded this tick draws as that task (translucent lists are
         * called after the task pass). */
        void *outer = skies_frame_rate_list_call(list);
        GXCallDisplayList(list, length);
        skies_frame_rate_task(outer);
    }
}

/* GXLoadPosMtxImm: also remembered for widescreen (src/features/graphics/widescreen.c). */
void fn_80252100(const void *mtx, u32 id) {
    skies_gx_end();
    skies_widescreen_position(mtx, id);
    GXLoadPosMtxImm(mtx, id);
}

/* GXSetCurrentMtx: also remembered for widescreen. */
void fn_802521A0(u32 id) {
    skies_gx_end();
    skies_widescreen_current(id);
    GXSetCurrentMtx(id);
}

/* GXSetScissor: widescreen sets the scissor again before the next draw (src/features/graphics/widescreen.c). */
void fn_802523B4(u32 left, u32 top, u32 width, u32 height) {
    skies_gx_end();
    GXSetScissor(left, top, width, height);
    skies_widescreen_scissor_set();
}
