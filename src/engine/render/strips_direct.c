/*
 * strips_direct: a chunk model's triangle strips, drawn vertex by vertex.
 *
 * The counterpart of strips_indexed.c for models whose vertices the CPU has already
 * transformed or must send itself: each stream index selects a vertex record, and its
 * position (and normal, colour or texture coordinates, by layout) is written to the
 * FIFO in full. One function per vertex layout. The strip stream, `header` and the
 * cull-mode tables are as in strips_indexed.c.
 *
 * The functions are in retail address order (0x802A2394 to 0x802A58DC) and still carry
 * their address names.
 */

#include "vec3f.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/* The vertex records, named by what they hold and their size. The last word of the
 * 16 and 28-byte records is a packed colour or two packed texture coordinates,
 * depending on the model. */
typedef struct PosVertex16 {
    f32 x, y, z;
    union {
        u32 color;
        u32 texcoords;
    };
} PosVertex16;

typedef struct PosNrmVertex24 {
    f32 x, y, z;
    f32 nx, ny, nz;
} PosNrmVertex24;

typedef struct PosNrmVertex28 {
    f32 x, y, z;
    f32 nx, ny, nz;
    union {
        u32 color;
        u32 texcoords;
    };
} PosNrmVertex28;

extern u32 strip_cull_modes_reversed[][5], strip_cull_modes[][5];   /* cull mode by material mode and chunk_draw_layer */
extern u32 chunk_draw_layer, frame_vertex_count;

extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024D294(u32 format, u32 attribute, int count, u32 type, u8 fraction);
extern void fn_8024DA00(s32 attr, const void *base, u8 stride);
extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E6DC(s32 mode);
extern void vertex_desc_set_position(u32);
extern void vertex_desc_set_position_colour(u32 first, u32 second);
extern void vertex_desc_set_position_normal_colour(u32 first, u32 second, u32 third);
extern void vertex_desc_set_position_normal(u32 first, u32 second);
extern void vertex_desc_set_position_colour_uv(u32 first, u32 second, u32 third);
extern void vertex_desc_set_position_uv(u32 first, u32 second);
extern void vertex_desc_set_position_normal_colour_uv(u32 first, u32 second, u32 third, u32 fourth);
extern void vertex_desc_set_position_normal_uv(u32 first, u32 second, u32 third);

#if defined(__ARM_NEON) && !defined(__aarch64__)
#include <arm_neon.h>
#endif

#if defined(__vita__)
/* All the strips of a call as one primitive, for the records that begin with a position and a
 * normal and take their texture coordinates from the stream. Setting an array, opening and closing
 * a primitive for each strip of a handful of vertices is most of what a character costs the Vita.
 *
 * Strips are joined by repeating the last vertex and the next one's first, which draws nothing. A
 * reversed strip begins on an odd vertex, which turns its triangles round: the reversed cull table
 * is the forward one with front and back exchanged (or both 0), so one cull mode serves both. The
 * texture coordinates are written out where retail sends an index into the stream (6 bytes apart
 * whatever the record's extra halfwords are, as retail's array is).
 * Returns the vertices the strips hold, or 0 having drawn nothing when they must go one by one. */
unsigned char *skies_fifo_room(unsigned int bytes); /* src/sdk/gx_draw.c */
int skies_in_retail_image(const void *p);             /* the same */

extern unsigned char *skies_gx_begin_direct(int primitive, int format, u32 vertices, u32 bytes);
extern void skies_gx_end_direct(void); /* both src/sdk/gx_draw.c */

static inline unsigned char *put_joined(unsigned char *out, const unsigned char *record, const s16 *uv, u32 record_size)
{
    vst1q_u8(out, vrev32q_u8(vreinterpretq_u8_f32(vld1q_f32((const f32 *)record))));
    vst1_u8(out + 16, vrev32_u8(vreinterpret_u8_f32(vld1_f32((const f32 *)record + 4))));
    if (record_size == 28) { /* a colour between the normal and the texture coordinates */
        const u32 colour = __builtin_bswap32(*(const u32 *)(const void *)(record + 24));
        __builtin_memcpy(out + 24, &colour, 4);
        out += 4;
    }
    __builtin_memcpy(out + 24, uv, 4); /* as the disc has them, big-endian: only GX reads them */
    return out + 28;
}

/* The same draw as a command of its own: the records the strips use, as they are, and the strips'
 * own halfwords. The stream's reader, on another core, writes the vertices out (draw_strips,
 * scratch/vita-gles/draw.c). For records of 24 bytes, and of 28 whose last word is a colour (scenery).
 * Returns 0 having drawn nothing when that would not be shorter. */
extern unsigned char *skies_gx_begin_command(int format, u32 bytes); /* src/sdk/gx_draw.c */
extern void skies_gx_seen(unsigned char *vertices);

static u32 strips_seen; /* the reader need not look whether the strips at hand are off screen */
int vita_strips_off_screen(const void *records, u32 record_size, s32 low, s32 high); /* scratch/vita-game/platform/gx_texture_vita.cpp */
extern int vita_reach_check; /* the same, as is this: a debug look at how far a character's vertices go */
void vita_reach_look(const void *records, u32 record_size, const s16 *stream, u32 strips, u32 step);
extern int skies_gx_vertices_held(u32 which); /* src/sdk/gx_draw.c */
extern void skies_gx_vertices_done(u32 which);
extern s16 strip_of_no_size[]; /* chunk_cpu.c */

/* What drawing a list of strips needs to know of it beforehand. For scenery it is kept by the list's address
 * (skies_scenery_streams, chunk_scan.c): the lists are the disc's, and only texture coordinates move in them. */
typedef struct {
    const s16 *stream;
    u32 place;        /* skies_scenery_streams then */
    u32 total, sent;  /* vertices: the strips', and with those that join them */
    u32 halfwords;    /* the list's length */
    s16 low, high;    /* the records it uses */
    s16 turned, step; /* whether its last strip is reversed; halfwords a vertex */
    u32 dense;        /* it uses every record from low to high (scenery's lists only) */
} StripList;
extern u32 skies_scenery_streams;

static const StripList *strip_list(const s16 *stream, s32 strips, u32 step)
{
    static StripList kept[2048];
    StripList *list = &kept[((u32)stream >> 2 ^ (u32)stream >> 13) & 2047];
    const s16 *at = stream;
    u32 total = 0, sent = 0;
    s32 low = 0x7FFF, high = -0x8000, turned = 0, i;
    if (skies_scenery_streams != 0 && list->stream == stream && list->place == skies_scenery_streams && list->step == (s16)step) {
        return list;
    }
    for (i = 0; i < strips; i++) {
        s32 count = *at < 0 ? -*at : *at;
        sent += i != 0 ? 2 : 0;
        turned = *at < 0;
        sent += (sent & 1) != (u32)turned;
        sent += count;
        total += count;
        at++;
        if (step == 3 && count >= 8) {
            int16x8_t lows = vdupq_n_s16(0x7FFF), highs = vdupq_n_s16(-0x8000);
            int16x4_t few, many;
            for (; count >= 8; count -= 8, at += 24) {
                const int16x8_t index = vld3q_s16(at).val[0];
                lows = vminq_s16(lows, index);
                highs = vmaxq_s16(highs, index);
            }
            few = vpmin_s16(vget_low_s16(lows), vget_high_s16(lows));
            many = vpmax_s16(vget_low_s16(highs), vget_high_s16(highs));
            few = vpmin_s16(few, few), many = vpmax_s16(many, many);
            few = vpmin_s16(few, few), many = vpmax_s16(many, many);
            if (vget_lane_s16(few, 0) < low) low = vget_lane_s16(few, 0);
            if (vget_lane_s16(many, 0) > high) high = vget_lane_s16(many, 0);
        }
        for (; count != 0; count--, at += step) {
            if (*at < low) low = *at;
            if (*at > high) high = *at;
        }
    }
    *list = (StripList){stream, skies_scenery_streams, total, sent, (u32)(at - stream), (s16)low, (s16)high, (s16)turned, (s16)step, 0};
    if (skies_scenery_streams != 0 && high >= low && high - low < 1024 && (u32)(high - low) < total) {
        u32 used[32] = {0}, records = 0;
        at = stream;
        for (i = 0; i < strips; i++) {
            s32 count = *at < 0 ? -*at : *at;
            for (at++; count != 0; count--, at += step) {
                const u32 bit = 1u << ((*at - low) & 31), where = (u32)(*at - low) >> 5;
                records += (used[where] & bit) == 0;
                used[where] |= bit;
            }
        }
        list->dense = records == (u32)(high - low + 1);
    }
    return list;
}

/* Whether a list of scenery's strips is wholly off screen: looked at before anything is set for it (chunk_cpu.c), and so
 * not again when it is drawn. */
static const s16 *looked_at;
static int looked;
int skies_strips_passed_over(const s16 *stream, const void *records, u32 record_size, s32 header)
{
    const StripList *list;
    looked_at = 0;
    if (skies_scenery_streams == 0) {
        return 0;
    }
    list = strip_list(stream, header & 0x3FFF, ((header >> 14) & 3) + 3);
    if (list->high < list->low) {
        return 0;
    }
    looked = vita_strips_off_screen(records, record_size, list->low, list->high);
    looked_at = stream;
    if (looked == 1) {
        frame_vertex_count += list->total;
        return 1;
    }
    return 0;
}

/* `bare`: strips that send little of their own for a vertex, and retail's calls for each strip instead (without texture
 * coordinates, or with three, two of them in the record's last word): worth sending whole even when it is longer. */
static int send_strips(const StripList *list, const void *records, u32 record_size, s32 strips, int format, int bare)
{
    const s16 *stream = list->stream;
    const s32 low = list->low, high = list->high;
    const u32 step = list->step, stream_bytes = list->halfwords * 2, total = list->total;
    u32 record_bytes, size;
    unsigned char *out;
    u16 head[6];

    if (high < low) {
        return 0;
    }
    if (vita_reach_check) {
        vita_reach_look(records, record_size, stream, (u32)strips, step);
    }
    record_bytes = (u32)(high - low + 1) * record_size;
    size = 3 + 4 + 1 + sizeof(head) + stream_bytes + record_bytes;
    if (looked_at != stream) {
        looked = vita_strips_off_screen(records, record_size, low, high);
    }
    looked_at = 0;
    if (looked == 1) {
        return 1; /* the drawing core would leave them out */
    }
    strips_seen = looked == 2 || (looked == 3 && list->dense);
    if (strips > 0xFFFF || size > (bare ? 256 + total * 48 : total * (record_size + 4))) {
        return 0;
    }
    out = skies_gx_begin_command(format, size);
    if (out == 0) {
        return 0;
    }
    out[0] = 0x50, out[1] = 0x20, out[2] = 0x01;
    __builtin_memcpy(out + 3, &size, 4);
    out[7] = (u8)(0x98 | format);
    head[0] = (u16)strips;
    head[1] = (u16)step;
    head[2] = (u16)(s16)low;
    head[3] = (u16)(high - low + 1);
    head[4] = (u16)total;
    head[5] = (u16)(record_size | strips_seen << 15); /* the reader need not look whether they are off screen */
    __builtin_memcpy(out + 8, head, sizeof(head));
    out += 8 + sizeof(head);
    __builtin_memcpy(out, stream, stream_bytes);
    __builtin_memcpy(out + stream_bytes, (const u8 *)records + low * (s32)record_size, record_bytes);
    skies_gx_end_direct();
    return 1;
}

static u32 draw_joined(const s16 *stream, const void *records, u32 record_size, s32 strips, s32 extra, s32 mode,
                       int format)
{
    const u32 forward = strip_cull_modes[mode][chunk_draw_layer];
    const u32 reversed = strip_cull_modes_reversed[mode][chunk_draw_layer];
    const StripList *list;
    const unsigned char *last = 0;
    const s16 *last_uv = 0;
    unsigned char *out;
    u32 total, sent;
    s32 i, turned, in_place;

    if (stream == strip_of_no_size) {
        fn_8024E6DC(forward);
        return 3; /* the settings were all that was wanted */
    }
    list = strip_list(stream, strips, extra + 3);
    total = list->total, sent = list->sent, turned = list->turned;
    if (sent == 0 || sent > 0xFFFF || skies_in_retail_image(stream)) {
        return 0; /* the retail image's streams are in host order (fn_8024DA00, src/sdk/gx_objects.c) */
    }
    fn_8024E6DC(forward);
    strips_seen = 0;
    if ((record_size == 24 || record_size == 28) && total <= 0xFFFF &&
        send_strips(list, records, record_size, strips, format, 0)) {
        if (turned && reversed != forward) {
            fn_8024E6DC(reversed);
        }
        return total;
    }
    out = skies_gx_begin_direct(0x98, format, sent, sent * (record_size + 4));
    in_place = out != 0;
    if (in_place && strips_seen) {
        skies_gx_seen(out);
    }
    if (!in_place) {
        fn_8024E478(0x98, format, sent);
        out = skies_fifo_room(sent * (record_size + 4));
    }
    sent = 0;
    for (i = 0; i < strips; i++) {
        s32 count = *stream++;
        const s16 *uv = stream + 1;
        const unsigned char *record = (const unsigned char *)records + *stream * record_size;
        turned = count < 0;
        if (turned) {
            count = -count;
        }
        if (i != 0) {
            out = put_joined(out, last, last_uv, record_size);
            out = put_joined(out, record, uv, record_size);
            sent += 2;
        }
        if ((sent & 1) != (u32)turned) {
            out = put_joined(out, record, uv, record_size);
            sent++;
        }
        sent += count;
        for (; count != 0; count--) {
            last = (const unsigned char *)records + *stream * record_size;
            last_uv = uv;
            __builtin_prefetch((const unsigned char *)records + stream[2 * (extra + 3)] * record_size);
            __builtin_prefetch(out + 96, 1);
            out = put_joined(out, last, uv, record_size);
            uv += 3;
            stream += extra + 3;
        }
    }
    if (in_place) {
        skies_gx_end_direct();
    } else {
        skies_fifo_next = out;
    }
    if (turned && reversed != forward) {
        fn_8024E6DC(reversed); /* what the last strip leaves behind */
    }
    return total;
}

/* As draw_joined, for 28-byte records whose last word is two more texture coordinates (a light's map over the scenery:
 * the reader takes the word apart). Along the rail out of the Valuan fortress nearly all of a frame's 2,862 primitives
 * were these, six vertices each. */
static u32 draw_joined_packed(const s16 *stream, const PosNrmVertex28 *records, s32 strips, s32 extra, s32 mode, int format)
{
    const u32 forward = strip_cull_modes[mode][chunk_draw_layer];
    const u32 reversed = strip_cull_modes_reversed[mode][chunk_draw_layer];
    const StripList *list;

    if (stream == strip_of_no_size) {
        fn_8024E6DC(forward);
        return 3; /* the settings were all that was wanted */
    }
    list = strip_list(stream, strips, extra + 3);
    if (list->total == 0 || list->total > 0xFFFF || skies_in_retail_image(stream)) {
        return 0;
    }
    fn_8024E6DC(forward);
    if (!send_strips(list, records, sizeof(*records), strips, format, 1)) {
        return 0;
    }
    if (list->turned && reversed != forward) {
        fn_8024E6DC(reversed); /* what the last strip leaves behind */
    }
    return list->total;
}

/* As draw_joined, for strips of a position and a normal alone (24-byte records). In the Great Silver Shrine's long
 * scene these were 1,290 of a frame's 1,393 primitives, a handful of vertices each. */
static u32 draw_joined_bare(const s16 *stream, const PosNrmVertex24 *records, s32 strips, s32 extra, s32 mode)
{
    const u32 forward = strip_cull_modes[mode][chunk_draw_layer];
    const u32 reversed = strip_cull_modes_reversed[mode][chunk_draw_layer];
    const StripList *list = strip_list(stream, strips, extra + 1);

    if (list->total == 0 || list->total > 0xFFFF) {
        return 0;
    }
    fn_8024E6DC(forward);
    if (!send_strips(list, records, sizeof(*records), strips, 0, 1)) {
        return 0;
    }
    if (list->turned && reversed != forward) {
        fn_8024E6DC(reversed); /* what the last strip leaves behind */
    }
    return list->total;
}
#endif

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXNormal3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32((unsigned int)(color));
}

static inline void GXTexCoord1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
}

static inline void GXTexCoord2s16(int s_wide, int t_wide)
{ s16 s = (s16)s_wide; s16 t = (s16)t_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((short)(s));
    skies_fifo_u16((short)(t));
}

static inline void GXTexCoord2u16(int s_wide, int t_wide)
{ u16 s = (u16)s_wide; u16 t = (u16)t_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(s));
    skies_fifo_u16((unsigned short)(t));
}

/* --- 0x802A2394: direct-position strips: each stream index selects a Vec3 that is written to the FIFO --- */

/* Direct-position strips: each stream index selects a Vec3 that is written to the FIFO. */
void strips_direct_vec3(s16 *stream, const Vec3f *positions, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    s16 index;
    const Vec3f *position;
    f32 x, y, z;

    cull = (u32)-1;
    vertex_desc_set_position(1);
    fn_8024D294(0, 9, 1, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            index = *stream++;
            stream += extra;
            position = &positions[index];
            x = position->x;
            y = position->y;
            z = position->z;
            GXPosition3f32(x, y, z);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A24CC: direct-position strips: each stream index selects a 16-byte position record that is written to the FIFO --- */

/* 16-byte position record; the fourth word is not read here. */

/* Direct-position strips: each stream index selects a 16-byte position record that is written to the FIFO. */
void strips_direct_16_byte_positions(s16 *stream, const PosVertex16 *positions, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    s16 index;
    const PosVertex16 *position;
    f32 x, y, z;

    cull = (u32)-1;
    vertex_desc_set_position(1);
    fn_8024D294(0, 9, 1, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            index = *stream++;
            stream += extra;
            position = &positions[index];
            x = position->x;
            y = position->y;
            z = position->z;
            GXPosition3f32(x, y, z);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2604: direct strips over 16-byte records: position with the position sent again as the normal --- */

/* Direct position+normal strips over 16-byte records; the position is also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_16: direct strips over 16-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 16-byte records; each stream index selects a record
 *   whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2770: direct strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+two-texcoord strips over 16-byte records; the packed texcoord
 * word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_packed_uv_16: direct strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with two
 *   texture coordinate pairs unpacked from the bytes of the record's last word in 16-byte
 *   records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_packed_uv_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                u32 texcoords = v->texcoords;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A292C: direct strips over 16-byte records: position with a colour --- */

/* Direct position+colour strips over 16-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_colour_16: direct strips over 16-byte records: position with a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a colour
 *   in 16-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_colour_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_colour(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2A8C: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+normal+two-texcoord strips over 16-byte records; the position
 * is also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_packed_uv_16: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; each stream index selects a record whose values
 *   are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_packed_uv_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                u32 texcoords = v->texcoords;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2C84: direct strips over 16-byte records: position with the position sent again as the normal, a colour --- */

/* Direct position+normal+colour strips over 16-byte records; the position is
 * also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_colour_16: direct strips over 16-byte records: position with the position sent again as the normal, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, a colour in 16-byte records; each stream index selects a
 *   record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_colour_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2E18: direct strips over 12-byte records: position with the position sent again as the normal --- */

/* Direct position+normal strips over packed 12-byte positions; the position is
 * also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_12: direct strips over 12-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 12-byte records; each stream index selects a record
 *   whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_12(s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const Vec3f *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2F84: direct strips over 24-byte records: position with a normal --- */

/* Direct position+normal strips over 24-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_24: direct strips over 24-byte records: position with a normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_24(s16 *stream, const PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex24 *v;

    cull = (u32)-1;
#if defined(__vita__)
    if (skies_gx_vertices_held(30)) {
        total = draw_joined_bare(stream, vertices, header & 0x3FFF, (header >> 14) & 3, mode);
        if (total != 0) {
            frame_vertex_count += total;
            return;
        }
    }
#endif
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
#if defined(__vita__)
    skies_gx_vertices_done(30);
    total = draw_joined_bare(stream, vertices, header, extra, mode);
    if (total != 0) {
        frame_vertex_count += total;
        return;
    }
#endif
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A30FC: direct strips over 28-byte records: position with a normal --- */

/* Direct position+normal strips over 28-byte records (the colour word is skipped).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_28: direct strips over 28-byte records: position with a normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3274: direct strips over 28-byte records: position with a normal (second copy) --- */

/* Direct position+normal strips over 28-byte records (the colour word is skipped).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_28_second: direct strips over 28-byte records: position with a normal (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 *   The same code as strips_direct_normal_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A33EC: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+normal+two-texcoord strips over 28-byte records; the packed
 * texcoord word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_packed_uv_28: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 texcoords = v->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A35F0: direct strips over 28-byte records: position with a normal, a colour --- */

/* Direct position+normal+colour strips over 28-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_colour_28: direct strips over 28-byte records: position with a normal, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3790: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy) --- */

/* Direct position+normal+two-texcoord strips over 28-byte records; the packed
 * texcoord word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_packed_uv_28_second: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO. The same
 *   code as strips_direct_normal_packed_uv_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 texcoords = v->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3994: direct strips over 28-byte records: position with a normal, a colour (second copy) --- */

/* Direct position+normal+colour strips over 28-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_colour_28_second: direct strips over 28-byte records: position with a normal, a colour (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO. The same code as strips_direct_normal_colour_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3B34: direct strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Direct-position strips over 12-byte positions, each vertex followed in the
 * stream by an s16 texcoord pair that GX reads as indexed TEX0 data: the TEX0
 * array starts one halfword after each strip's count with a 6-byte stride, and
 * the running index 0, 1, 2... selects the pair. `scale` picks the texcoord
 * format: 65.0 uses vertex format 2 (8 fractional bits), anything else format 3
 * (10 fractional bits). `header` packs the strip count (low 14 bits) and the
 * number of extra halfwords after each entry (bits 14-15); a negative strip
 * length (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_stream_uv_12: direct strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 12-byte records; each stream index
 *   selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_12(f32 scale, s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    const Vec3f *v;
    u16 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (scale == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        texcoord = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(texcoord);
            }
            texcoord++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3D08: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Direct-position strips over 16-byte records (the colour word is not sent), each vertex followed in the
 * stream by an s16 texcoord pair that GX reads as indexed TEX0 data: the TEX0
 * array starts one halfword after each strip's count with a 6-byte stride, and
 * the running index 0, 1, 2... selects the pair. `scale` picks the texcoord
 * format: 65.0 uses vertex format 2 (8 fractional bits), anything else format 3
 * (10 fractional bits). `header` packs the strip count (low 14 bits) and the
 * number of extra halfwords after each entry (bits 14-15); a negative strip
 * length (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_stream_uv_16: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 16-byte records; each stream index
 *   selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_16(f32 scale, s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;
    u16 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (scale == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        texcoord = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(texcoord);
            }
            texcoord++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3EDC: direct strips over 16-byte vectors with two skipped index slots per vertex --- */

/* Direct strips over 16-byte vectors with two skipped index slots per vertex. */
void strips_direct_16_byte_skipping(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosVertex16 *vertex;
    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0,9,1,4,0);
    fn_8024D294(0,10,0,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98,0,count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A404C: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, a colour --- */

/* One retail translation unit: strips_direct_stream_uv_colour_16 and strips_direct_counted_uv_colour_16 both compare the
 * strip format selector against the same pooled 65.0f literal (lbl_8034D398),
 * so they are recovered together. */

/* Direct position strips with an embedded 16-bit texcoord-0 index stream and
 * two direct s16 texcoord pairs unpacked from each vertex's packed byte word. */
/*
 * strips_direct_stream_uv_colour_16: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself, a colour in 16-byte records; each stream
 *   index selects a record whose values are written to the FIFO. Selects by type: type 65 sends
 *   the packed texture coordinates as well, the other layout sends the colour.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables); a leading type selects between two layouts.
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_colour_16(f32 type, s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 index;
    PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 4;
        fn_8024D294(4, 9, 1, 4, 0);
        fn_8024D294(4, 13, 1, 3, 8);
        fn_8024D294(4, 14, 1, 3, 8);
        fn_8024D294(4, 15, 1, 3, 8);
    } else {
        format = 5;
        fn_8024D294(5, 9, 1, 4, 0);
        fn_8024D294(5, 13, 1, 3, 10);
        fn_8024D294(5, 14, 1, 3, 8);
        fn_8024D294(5, 15, 1, 3, 8);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                u32 packed = v->color;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(index);
                index++;
                GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
                GXTexCoord2s16(packed >> 24, packed & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A42DC: direct strips over 16-byte records: position and colour, with a texture coordinate index that counts up within each strip --- */

/*
 * strips_direct_counted_uv_colour_16: direct strips over 16-byte records: position and colour, with a texture coordinate index that counts up within each strip.
 *
 * Game: draws triangle strips in direct mode from records of three floats and a colour. A negative
 *   strip count flips the culling side; the texture coordinate index starts at 0 in each strip
 *   and counts up; type 65.0 selects vertex format 2, anything else format 3. The header packs
 *   the strip count (low 14 bits) and the extra halfwords per vertex (bits 14 and 15). Strip
 *   counts must not be zero.
 * In: the type, the strip stream, the vertices, the header, the mode.
 * Out: none.
 * Side effects: sets the vertex description and formats; draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void strips_direct_counted_uv_colour_16(f32 type, s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosVertex16 *vertex;
    u16 index;

    cull = (u32)-1;
    vertex_desc_set_position_colour_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 11, 1, 5, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 11, 1, 5, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                u32 color = vertex->color;
                GXPosition3f32(x, y, z);
                GXColor1u32(color);
                GXTexCoord1x16(index);
            }
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A44F0: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/* Direct-mode strips of 16-byte vertices; the position doubles as the
 * normal, followed by two byte-packed texture coordinates. */
/*
 * strips_direct_selfnormal_packed_uv_16_skipping: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; each stream index selects a record whose values
 *   are written to the FIFO. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_packed_uv_16_skipping(s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    PosVertex16 *vertex;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                u32 texcoords = vertex->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXTexCoord2u16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2u16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A46EC: direct strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex --- */

/* Direct position+normal+colour strips over 16-byte coloured vertices; the
 * position is sent again as the normal. Each vertex takes the first of the
 * stream's three index slots and skips the other two plus `extra`. */
/*
 * strips_direct_selfnormal_colour_16_skipping: direct strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, a colour in 16-byte records; each stream index selects a
 *   record whose values are written to the FIFO. Each vertex takes the first of three index slots
 *   in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_colour_16_skipping(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosVertex16 *v;
    f32 x, y, z;
    u32 color;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            x = v->x;
            y = v->y;
            z = v->z;
            color = v->color;
            GXPosition3f32(x, y, z);
            GXNormal3f32(x, y, z);
            GXColor1u32(color);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4884: direct strips over 12-byte vectors with two skipped index slots per vertex --- */

/* Direct strips over 12-byte vectors with two skipped index slots per vertex. */
void strips_direct_12_byte_skipping(s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const Vec3f *vertex;
    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0,9,1,4,0);
    fn_8024D294(0,10,0,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98,0,count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A49F4: direct strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/*
 * strips_direct_normal_stream_uv_24: direct strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 24-byte records; each stream
 *   index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_24(f32 type, s16 *stream, PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex24 *v;
    s32 index;

    cull = (u32)-1;
#if defined(__vita__)
    if (skies_gx_vertices_held(20 + (type == 65.0f))) {
        extra = (header >> 14) & 3;
        total = draw_joined(stream, vertices, sizeof(*vertices), header & 0x3FFF, extra, mode, type == 65.0f ? 2 : 3);
        if (total != 0) {
            frame_vertex_count += total;
            return;
        }
    }
#endif
    vertex_desc_set_position_normal_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
#if defined(__vita__)
    vertex_desc_set_position_normal_uv(1, 1, 1);
    skies_gx_vertices_done(20 + (format == 2));
    total = draw_joined(stream, vertices, sizeof(*vertices), header, extra, mode, format);
    if (total != 0) {
        frame_vertex_count += total;
        return;
    }
    vertex_desc_set_position_normal_uv(1, 1, 3);
#endif
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
#if defined(__ARM_NEON) && !defined(__aarch64__)
        /* The same bytes in one go, when the open primitive's buffer has room for them all. */
        if ((u32)(skies_fifo_end - skies_fifo_next) >= (u32)count * 26) {
            unsigned char *out = skies_fifo_next;
            for (; count != 0; count--, out += 26) {
                const f32 *record = &vertices[*stream].x;
                vst1q_u8(out, vrev32q_u8(vreinterpretq_u8_f32(vld1q_f32(record))));
                vst1_u8(out + 16, vrev32_u8(vreinterpret_u8_f32(vld1_f32(record + 4))));
                out[24] = (unsigned char)(index >> 8);
                out[25] = (unsigned char)index;
                index++;
                stream += extra + 3;
            }
            skies_fifo_next = out;
            continue;
        }
#endif
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4C20: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/*
 * strips_direct_normal_stream_uv_28: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 28-byte records; each stream
 *   index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
#if defined(__vita__)
    vertex_desc_set_position_normal_uv(1, 1, 1);
    total = draw_joined(stream, vertices, sizeof(*vertices), header, extra, mode, format);
    if (total != 0) {
        frame_vertex_count += total;
        return;
    }
    vertex_desc_set_position_normal_uv(1, 1, 3);
#endif
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4E4C: direct strips over 28-byte records: position with a normal, two skipped index slots per vertex --- */

/* Direct position+normal strips over 28-byte vertex records. Each vertex
 * takes the first of the stream's three index slots and skips the other two
 * plus `extra`. */
/*
 * strips_direct_normal_28_skipping: direct strips over 28-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 *   Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28_skipping(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            const PosNrmVertex28 *v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4FC8: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, a colour --- */

/* One retail translation unit: strips_direct_normal_stream_uv_colour_28 and strips_direct_normal_counted_uv_colour_28 both compare the
 * strip format selector against the same pooled 65.0f literal (lbl_8034D3B0),
 * so they are recovered together. */

/* Direct position/normal strips with an embedded 16-bit texcoord-0 index
 * stream and two direct s16 texcoord pairs unpacked from each vertex's packed
 * byte word. */
/*
 * strips_direct_normal_stream_uv_colour_28: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself, a colour in 28-byte records;
 *   each stream index selects a record whose values are written to the FIFO. Selects by type:
 *   type 65 sends the packed texture coordinates as well, the other layout sends the colour.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables); a leading type selects between two layouts.
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_colour_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
#if defined(__vita__)
    if (skies_gx_vertices_held(40 + (type == 65.0f))) {
        total = draw_joined_packed(stream, vertices, header & 0x3FFF, (header >> 14) & 3, mode, type == 65.0f ? 4 : 5);
        if (total != 0) {
            frame_vertex_count += total;
            return;
        }
    }
#endif
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 4;
        fn_8024D294(4, 9, 1, 4, 0);
        fn_8024D294(4, 10, 0, 4, 0);
        fn_8024D294(4, 13, 1, 3, 8);
        fn_8024D294(4, 14, 1, 3, 8);
        fn_8024D294(4, 15, 1, 3, 8);
    } else {
        format = 5;
        fn_8024D294(5, 9, 1, 4, 0);
        fn_8024D294(5, 10, 0, 4, 0);
        fn_8024D294(5, 13, 1, 3, 10);
        fn_8024D294(5, 14, 1, 3, 8);
        fn_8024D294(5, 15, 1, 3, 8);
    }
#if defined(__vita__)
    fn_8024CD94(13, 1);
    skies_gx_vertices_done(40 + (format == 4));
    total = draw_joined_packed(stream, vertices, header, extra, mode, format);
    if (total != 0) {
        frame_vertex_count += total;
        return;
    }
    fn_8024CD94(13, 3);
#endif
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                u32 packed = v->color;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord1x16(index);
                index++;
                GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
                GXTexCoord2s16(packed >> 24, packed & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A52C4: direct strips over 28-byte records: position, normal and colour, with a texture coordinate index that counts up within each strip --- */

/*
 * strips_direct_normal_counted_uv_colour_28: direct strips over 28-byte records: position, normal and colour, with a texture coordinate index that counts up within each strip.
 *
 * Game: as strips_direct_counted_uv_colour_16 with a normal in each record.
 * In: the type, the strip stream, the vertices, the header, the mode.
 * Out: none.
 * Side effects: sets the vertex description and formats; draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void strips_direct_normal_counted_uv_colour_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
#if defined(__vita__)
    if (skies_gx_vertices_held(10 + (type == 65.0f))) {
        extra = (header >> 14) & 3;
        total = draw_joined(stream, vertices, sizeof(*vertices), header & 0x3FFF, extra, mode, type == 65.0f ? 2 : 3);
        if (total != 0) {
            frame_vertex_count += total;
            return;
        }
    }
#endif
    vertex_desc_set_position_normal_colour_uv(1, 1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 11, 1, 5, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 11, 1, 5, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
#if defined(__vita__)
    vertex_desc_set_position_normal_colour_uv(1, 1, 1, 1);
    skies_gx_vertices_done(10 + (format == 2));
    total = draw_joined(stream, vertices, sizeof(*vertices), header, extra, mode, format);
    if (total != 0) {
        frame_vertex_count += total;
        return;
    }
    vertex_desc_set_position_normal_colour_uv(1, 1, 1, 3);
#endif
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 colour = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(colour);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A5530: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/* Direct-mode strips of 28-byte vertices (position, normal and two
 * byte-packed texture coordinates); nonzero counts required. */
/*
 * strips_direct_normal_packed_uv_28_skipping: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO. Each vertex
 *   takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28_skipping(s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    PosNrmVertex28 *vertex;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                f32 nx = vertex->nx;
                f32 ny = vertex->ny;
                f32 nz = vertex->nz;
                u32 texcoords = vertex->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2u16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2u16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A5738: direct strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex --- */

/* Direct position+normal+colour strips over 28-byte lit vertex records.
 * Each vertex takes the first of the stream's three index slots and skips
 * the other two plus `extra`. */
/*
 * strips_direct_normal_colour_28_skipping: direct strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28_skipping(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosNrmVertex28 *v;
    f32 x, y, z;
    f32 nx, ny, nz;
    u32 color;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            x = v->x;
            y = v->y;
            z = v->z;
            nx = v->nx;
            ny = v->ny;
            nz = v->nz;
            color = v->color;
            GXPosition3f32(x, y, z);
            GXNormal3f32(nx, ny, nz);
            GXColor1u32(color);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A58DC: direct strips over 24-byte records: position with a normal, two skipped index slots per vertex --- */

/* Direct position+normal strips over 24-byte vertex records. Each vertex
 * takes the first of the stream's three index slots and skips the other two
 * plus `extra`. */
/*
 * strips_direct_normal_24_skipping: direct strips over 24-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; each stream index selects a record whose values are written to the FIFO.
 *   Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_24_skipping(s16 *stream, const PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            const PosNrmVertex24 *v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}
