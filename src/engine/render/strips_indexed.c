/*
 * strips_indexed: a chunk model's triangle strips, drawn by vertex index.
 *
 * One function per vertex layout a model can have (positions alone, with normals, with
 * a packed colour, with texture coordinates in one form or another). Each points the
 * hardware's vertex arrays at the model's vertex records, then walks the strip stream:
 * a signed count per strip (negative for reversed winding, which picks the cull mode
 * from strip_cull_modes_reversed rather than strip_cull_modes), then that many indices, sent as they are.
 * `header` packs the number of strips (low 14 bits) and how many extra stream words
 * follow each index (bits 14 and 15). frame_vertex_count counts the vertices drawn.
 *
 * The functions are in retail address order (0x8029DCD0 to 0x802A0FD4) and still carry
 * their address names.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct Vec3 {
    f32 x, y, z;
} Vec3;

typedef struct PosClrVertex {
    Vec3 pos;
    u32 color;
} PosClrVertex;

typedef struct PosNrmVertex {
    Vec3 pos;
    Vec3 nrm;
} PosNrmVertex;

typedef struct PosNrmClrVertex {
    Vec3 pos;
    Vec3 nrm;
    u32 color;
} PosNrmClrVertex;

typedef struct {
    f32 x, y, z;
    u32 unused;
} StripPosition;

extern u32 strip_cull_modes_reversed[][5], strip_cull_modes[][5];   /* cull mode by material mode and chunk_draw_layer */
extern u32 chunk_draw_layer, frame_vertex_count;

extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024D294(u32 format, u32 attribute, int count, u32 type, u8 fraction);
extern void fn_8024DA00(int attribute, const void *base, u8 stride);
extern void fn_8024E478(u8 primitive, u8 format, u16 count);
extern void fn_8024E6DC(s32 mode);
extern void vertex_desc_set_position(s32);
extern void vertex_desc_set_position_colour(u32 first, u32 second);
extern void vertex_desc_set_position_normal_colour(u32 first, u32 second, u32 third);
extern void vertex_desc_set_position_normal(u32 first, u32 second);
extern void vertex_desc_set_position_colour_uv(u32, u32, u32);
extern void vertex_desc_set_position_uv(u32, u32);
extern void vertex_desc_set_position_normal_colour_uv(u32 first, u32 second, u32 third, u32 fourth);
extern void vertex_desc_set_position_normal_uv(u32, u32, u32);

static inline void GXPosition1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
}

static inline void GXNormal1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
}

static inline void GXColor1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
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

/* Start of the packed-colour column of a vertex record array. */
static inline const u32 *PosClrColors(const PosClrVertex *vertices)
{
    return &vertices->color;
}

static inline const u32 *PosNrmClrColors(const PosNrmClrVertex *vertices)
{
    return &vertices->color;
}

/* Packed colour word of record `index` from a colour column. Retail steps to it by
 * adding to the column's address as a 32-bit integer; a host address does not fit one
 * (porting rules, "Pointer width and alignment"), so the port steps the pointer. */
static inline u32 PosClrColorAt(const u32 *colors, int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return *(const u32 *)((const u8 *)colors + index * sizeof(PosClrVertex));
}

static inline u32 PosNrmClrColorAt(const u32 *colors, int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return *(const u32 *)((const u8 *)colors + index * sizeof(PosNrmClrVertex));
}

/* --- 0x8029DCD0: indexed strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/* Submit packed index strips whose position and normal share one index; the
 * texcoord index counts up within each strip. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_stream_uv_24: indexed strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 24-byte records; the vertex
 *   arrays are pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_stream_uv_24(float code, s16 *stream, const void *vertices, s32 header, s32 mode)
{
    u32 total;
    s32 extra;
    s32 count;
    u8 format;
    u32 cull;
    u16 texcoord;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_uv(3,3,3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Callers pass the command code as a float; 65 selects vertex format 2
       (8 fractional texcoord bits), anything else format 3 (10 bits). */
    if (code == 65.0f) {
        format = 2;
        fn_8024D294(2,9,1,4,0);
        fn_8024D294(2,10,0,4,0);
        fn_8024D294(2,13,1,3,8);
    } else {
        format = 3;
        fn_8024D294(3,9,1,4,0);
        fn_8024D294(3,10,0,4,0);
        fn_8024D294(3,13,1,3,10);
    }
    fn_8024DA00(9,vertices,24);
    fn_8024DA00(10,(const u8 *)vertices + 12,24);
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
        fn_8024DA00(13,stream+1,6);
        fn_8024E478(0x98,format,count);
        texcoord = 0;
        do {
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029DEDC: indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/*
 * strips_indexed_normal_stream_uv_packed_uv_28: indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself, two texture coordinate pairs
 *   unpacked from the bytes of the record's last word in 28-byte records; the vertex arrays are
 *   pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_stream_uv_packed_uv_28(f32 code, s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    u16 texcoord;
    s16 index;
    u32 packed;
    u32 total;
    u8 format;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (code == 65.0f) {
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
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    colors = PosNrmClrColors(vertices);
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
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXTexCoord1x16(texcoord++);
            packed = *(const u32 *)((const u8 *)colors + index * sizeof(PosNrmClrVertex)); /* a pointer, as in PosClrColorAt */
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029E1B4: indexed strips over 28-byte records: position with a normal, a colour, a texture coordinate pair read from the strip stream itself --- */

/* Indexed position/normal/colour strips over 28-byte vertex records; the
 * texture coordinates are 16-bit pairs embedded after each vertex index. */
/*
 * strips_indexed_normal_colour_stream_uv_28: indexed strips over 28-byte records: position with a normal, a colour, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour, a texture coordinate pair read from the strip stream itself in 28-byte records; the
 *   vertex arrays are pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_colour_stream_uv_28(f32 type, s16 *stream, PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    u16 texcoord;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour_uv(3, 3, 3, 3);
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
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    fn_8024DA00(11, &vertices->color, sizeof(PosNrmClrVertex));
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
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029E40C: indexed strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Submit packed index strips; each vertex may carry skipped attributes.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_stream_uv_12: indexed strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 12-byte records; the vertex arrays are
 *   pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_stream_uv_12(float code, s16 *stream, const void *positions, s32 header, s32 mode)
{
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    s32 count;
    u32 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(3,3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Callers pass the command code as a float; 65 selects vertex format 2
       (8 fractional texcoord bits), anything else format 3 (10 bits). */
    if (code == 65.0f) {
        format = 2;
        fn_8024D294(2,9,1,4,0);
        fn_8024D294(2,13,1,3,8);
    } else {
        format = 3;
        fn_8024D294(3,9,1,4,0);
        fn_8024D294(3,13,1,3,10);
    }
    fn_8024DA00(9,positions,12);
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
        fn_8024DA00(13,stream+1,6);
        fn_8024E478(0x98,format,count);
        texcoord = 0;
        do {
            GXPosition1x16(*stream++);
            stream += extra + 2;
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029E5CC: indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Indexed position strips over 16-byte vertex records whose fourth word packs
 * four texcoord bytes. Per vertex: the position index, a running TEX0 index
 * (array `stream + 1`, stride 6), then TEX1 = (byte 2, byte 1) and TEX2 =
 * (byte 0, byte 3) of the packed word sent as direct s16 pairs.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count takes its cull mode from the first
 * table, a positive one from the second. Callers pass the command code as a
 * float; 65 selects vertex format 4 (8 fractional TEX0 bits), anything else
 * format 5 (10 bits). The stream contract requires nonzero strip and vertex
 * counts. */
/*
 * strips_indexed_stream_uv_packed_uv_16: indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from
 *   the bytes of the record's last word in 16-byte records; the vertex arrays are pointed at the
 *   records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_stream_uv_packed_uv_16(float code, s16 *stream, const void *context, s32 header, s32 mode)
{
    s32 extra;
    const u8 *vertices;
    const u32 *packedWords;
    s32 count;
    u16 texcoord;
    s16 index;
    u32 packed;
    u32 total;
    u8 format;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    vertices = context;
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (code == 65.0f) {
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
    fn_8024DA00(9, context, 16);
    packedWords = (const u32 *)(vertices + 12);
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
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXTexCoord1x16(texcoord++);
            packed = packedWords[index * 4];
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029E850: indexed strips over 16-byte records: position with a colour, a texture coordinate pair read from the strip stream itself --- */

/* Submit packed index strips whose position and colour share one index; the
 * texcoord index counts up within each strip. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_colour_stream_uv_16: indexed strips over 16-byte records: position with a colour, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a colour,
 *   a texture coordinate pair read from the strip stream itself in 16-byte records; the vertex
 *   arrays are pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_colour_stream_uv_16(float code, s16 *stream, const void *vertices, s32 header, s32 mode)
{
    u32 total;
    s32 extra;
    s32 count;
    u8 format;
    u32 cull;
    u16 texcoord;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_colour_uv(3,3,3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Callers pass the command code as a float; 65 selects vertex format 2
       (8 fractional texcoord bits), anything else format 3 (10 bits). */
    if (code == 65.0f) {
        format = 2;
        fn_8024D294(2,9,1,4,0);
        fn_8024D294(2,11,1,5,0);
        fn_8024D294(2,13,1,3,8);
    } else {
        format = 3;
        fn_8024D294(3,9,1,4,0);
        fn_8024D294(3,11,1,5,0);
        fn_8024D294(3,13,1,3,10);
    }
    fn_8024DA00(9,vertices,16);
    fn_8024DA00(11,(const u8 *)vertices + 12,16);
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
        fn_8024DA00(13,stream+1,6);
        fn_8024E478(0x98,format,count);
        texcoord = 0;
        do {
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXColor1x16(index);
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029EA5C: indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Submit packed index strips; each vertex may carry skipped attributes.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_stream_uv_16: indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 16-byte records; the vertex arrays are
 *   pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_stream_uv_16(float code, s16 *stream, const void *positions, s32 header, s32 mode)
{
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    s32 count;
    u32 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(3,3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Callers pass the command code as a float; 65 selects vertex format 2
       (8 fractional texcoord bits), anything else format 3 (10 bits). */
    if (code == 65.0f) {
        format = 2;
        fn_8024D294(2,9,1,4,0);
        fn_8024D294(2,13,1,3,8);
    } else {
        format = 3;
        fn_8024D294(3,9,1,4,0);
        fn_8024D294(3,13,1,3,10);
    }
    fn_8024DA00(9,positions,16);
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
        fn_8024DA00(13,stream+1,6);
        fn_8024E478(0x98,format,count);
        texcoord = 0;
        do {
            GXPosition1x16(*stream++);
            stream += extra + 2;
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029EC1C: indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/* Submit packed index strips whose position and normal share one index; the
 * texcoord index counts up within each strip. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_stream_uv_28: indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 28-byte records; the vertex
 *   arrays are pointed at the records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_stream_uv_28(float code, s16 *stream, const void *vertices, s32 header, s32 mode)
{
    u32 total;
    s32 extra;
    s32 count;
    u8 format;
    u32 cull;
    u16 texcoord;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_uv(3,3,3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Callers pass the command code as a float; 65 selects vertex format 2
       (8 fractional texcoord bits), anything else format 3 (10 bits). */
    if (code == 65.0f) {
        format = 2;
        fn_8024D294(2,9,1,4,0);
        fn_8024D294(2,10,0,4,0);
        fn_8024D294(2,13,1,3,8);
    } else {
        format = 3;
        fn_8024D294(3,9,1,4,0);
        fn_8024D294(3,10,0,4,0);
        fn_8024D294(3,13,1,3,10);
    }
    fn_8024DA00(9,vertices,28);
    fn_8024DA00(10,(const u8 *)vertices + 12,28);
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
        fn_8024DA00(13,stream+1,6);
        fn_8024E478(0x98,format,count);
        texcoord = 0;
        do {
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXTexCoord1x16(texcoord++);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029EE28: pack an ARGB float colour into RGBA bytes --- */

/*
 * Override for src/matching/fn_8029EE28.c (pack an ARGB float colour into RGBA
 * bytes), whole-function asm, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (colour_pack_argb_to_rgba / colour_unpack_rgba_to_argb)
 * (see docs/override-changes.md).
 *
 * bytes[3] = q(color[0]), bytes[0] = q(color[1]), bytes[1] = q(color[2]),
 * bytes[2] = q(color[3]). Retail programs GQR1 for u8 with scale 8 and stores
 * through it: q(f) multiplies by 256, truncates toward zero and saturates to 0..255,
 * so 1.0 gives 255. The host has no GQRs; retail leaves GQR1 programmed, and any
 * later quantised code that relies on it is itself an override that converts
 * explicitly.
 */

static u8 to_u8_scale8(f32 value)
{
    value = value * 256.0f;
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u8)value;
}

void colour_pack_argb_to_rgba(const f32 *color, u8 *bytes)
{
    bytes[3] = to_u8_scale8(color[0]);
    bytes[0] = to_u8_scale8(color[1]);
    bytes[1] = to_u8_scale8(color[2]);
    bytes[2] = to_u8_scale8(color[3]);
}

/* --- 0x8029EE50: unpack RGBA bytes into an ARGB float colour --- */

/*
 * Override for src/matching/fn_8029EE50.c (unpack RGBA bytes into an ARGB float
 * colour), whole-function asm, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (colour_pack_argb_to_rgba / colour_unpack_rgba_to_argb)
 * (see docs/override-changes.md).
 *
 * color[0] = bytes[3] / 256, color[1] = bytes[0] / 256, color[2] = bytes[1] / 256,
 * color[3] = bytes[2] / 256 (so 255 gives 0.996). Retail programs GQR1 for u8 with
 * scale 8 and loads through it, an exact conversion. The host has no GQRs; retail
 * leaves GQR1 programmed, and any later quantised code that relies on it is itself an
 * override that converts explicitly.
 */

void colour_unpack_rgba_to_argb(const u8 *bytes, f32 *color)
{
    color[0] = (f32)bytes[3] / 256.0f;
    color[1] = (f32)bytes[0] / 256.0f;
    color[2] = (f32)bytes[1] / 256.0f;
    color[3] = (f32)bytes[2] / 256.0f;
}

/* --- 0x8029EE78: indexed strips over 24-byte records: position with a normal --- */

/* Indexed position+normal strips over 24-byte vertex records (normal at +12);
 * each vertex index selects both attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_24: indexed strips over 24-byte records: position with a normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; the vertex arrays are pointed at the records and each stream index is
 *   sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_24(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 24);
    fn_8024DA00(10, vertices + 12, 24);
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
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029EFD0: indexed XYZ strips over 16-byte vertex records --- */

/* Indexed XYZ strips over 16-byte vertex records; nonzero counts required. */
void strips_indexed_xyz_16(s16 *stream, const void *positions, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    cull = (u32)-1;
    vertex_desc_set_position(3);
    fn_8024D294(0,9,1,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9,positions,16);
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
            *(volatile u16 *)0xCC008000 = *stream++;
            stream += extra;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F0F8: indexed strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/*
 * strips_indexed_packed_uv_16: indexed strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with two
 *   texture coordinate pairs unpacked from the bytes of the record's last word in 16-byte
 *   records; the vertex arrays are pointed at the records and each stream index is sent for GX to
 *   fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_packed_uv_16(s16 *stream, const PosClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosClrVertex));
    do {
        colors = PosClrColors(vertices);
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra;
            GXPosition1x16(index);
            packed = PosClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F2A8: indexed strips over 16-byte records: position with a colour --- */

/* Indexed position+colour strips over 16-byte vertex records (colour at +12);
 * each vertex index selects both attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_colour_16: indexed strips over 16-byte records: position with a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a colour
 *   in 16-byte records; the vertex arrays are pointed at the records and each stream index is
 *   sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_colour_16(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_colour(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 16);
    fn_8024DA00(11, vertices + 12, 16);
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
            GXPosition1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F400: indexed strips over 12-byte records: position alone --- */

/* Submit packed index strips; each vertex may carry skipped attributes.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_xyz_12: indexed strips over 12-byte records: position alone.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position alone in
 *   12-byte records; the vertex arrays are pointed at the records and each stream index is sent
 *   for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_xyz_12(s16 *stream, const void *positions, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;

    cull = (u32)-1;
    vertex_desc_set_position(3);
    fn_8024D294(0,9,1,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9,positions,12);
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
            /* Observable 16-bit write to the GX command FIFO. */
            *(volatile u16 *)0xCC008000 = *stream++;
            stream += extra;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F528: indexed strips over 28-byte records: position with a normal (first copy) --- */

/* Indexed position+normal strips over 28-byte vertex records (normal at +12);
 * each vertex index selects both attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_28_first: indexed strips over 28-byte records: position with a normal (first copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; the vertex arrays are pointed at the records and each stream index is
 *   sent for GX to fetch. The same layout as strips_indexed_normal_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_28_first(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 28);
    fn_8024DA00(10, vertices + 12, 28);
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
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F680: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Indexed position+normal strips over 28-byte vertex records whose packed
 * ARGB8888 colour is sent as two direct s16 texcoord pairs instead of a
 * colour: TEX0 = (byte 2, byte 1) and TEX1 = (byte 0, byte 3) of the word.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count takes its cull mode from the first
 * table, a positive one from the second. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_packed_uv_28: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; the vertex arrays are pointed at the records and each stream index is sent for GX to
 *   fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_packed_uv_28(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    colors = PosNrmClrColors(vertices);
    do {
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra;
            GXPosition1x16(index);
            GXNormal1x16(index);
            packed = PosNrmClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F86C: indexed position+normal+colour strips over 28-byte vertex records --- */

/* Indexed position+normal+colour strips over 28-byte vertex records; nonzero counts required. */
void strips_indexed_normal_colour_28(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    u16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(3, 3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    fn_8024DA00(11, &vertices->color, sizeof(PosNrmClrVertex));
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
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029F9F8: indexed strips over 24-byte records: position with a normal, two skipped index slots per vertex --- */

/* Indexed position+normal strips over 24-byte records (normal at +12).
 * Each stream vertex is one index followed by 2 + `extra` skipped halfwords; the
 * index selects both the position and the normal.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip (bits 14-15);
 * a negative strip count (reversed winding) takes its cull mode from the first table,
 * a positive one from the second. The stream contract requires nonzero counts. */
/*
 * strips_indexed_normal_24_skipping: indexed strips over 24-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; the vertex arrays are pointed at the records and each stream index is
 *   sent for GX to fetch. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_24_skipping(s16 *stream, const PosNrmVertex *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmVertex));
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029FB54: indexed strips over 12-byte records: position with the position sent again as the normal, two skipped index slots per vertex --- */

/* Indexed position+normal strips over 12-byte Vec3 records; the normal array
 * aliases the position array.
 * Each stream vertex is one index followed by 2 + `extra` skipped halfwords; the
 * index selects both the position and the normal.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip (bits 14-15);
 * a negative strip count (reversed winding) takes its cull mode from the first table,
 * a positive one from the second. The stream contract requires nonzero counts. */
/*
 * strips_indexed_selfnormal_12_skipping: indexed strips over 12-byte records: position with the position sent again as the normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 12-byte records; the vertex arrays are pointed at the
 *   records and each stream index is sent for GX to fetch. Each vertex takes the first of three
 *   index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_12_skipping(s16 *stream, const Vec3 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, sizeof(Vec3));
    fn_8024DA00(10, vertices, sizeof(Vec3));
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029FCB0: indexed strips over 16-byte records: position with the position sent again as the normal, two skipped index slots per vertex --- */

/* 16-byte position record; the fourth word is not read here. */

/* Indexed position+normal strips over 16-byte records; the normal array
 * aliases the position array.
 * Each stream vertex is one index followed by 2 + `extra` skipped halfwords; the
 * index selects both the position and the normal.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip (bits 14-15);
 * a negative strip count (reversed winding) takes its cull mode from the first table,
 * a positive one from the second. The stream contract requires nonzero counts. */
/*
 * strips_indexed_selfnormal_16_skipping: indexed strips over 16-byte records: position with the position sent again as the normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 16-byte records; the vertex arrays are pointed at the
 *   records and each stream index is sent for GX to fetch. Each vertex takes the first of three
 *   index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_16_skipping(s16 *stream, const StripPosition *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, sizeof(StripPosition));
    fn_8024DA00(10, vertices, sizeof(StripPosition));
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029FE0C: indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/*
 * strips_indexed_selfnormal_packed_uv_16_skipping: indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; the vertex arrays are pointed at the records and
 *   each stream index is sent for GX to fetch. Each vertex takes the first of three index slots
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
void strips_indexed_selfnormal_packed_uv_16_skipping(s16 *stream, const PosClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosClrVertex));
    fn_8024DA00(10, &vertices->pos, sizeof(PosClrVertex));
    colors = PosClrColors(vertices);
    do {
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            packed = PosClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x8029FFFC: indexed strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex --- */

/* Indexed position+normal+colour strips over 16-byte vertex records (position
 * and normal share the record base, colour at +12). Each stream vertex holds
 * three indices plus `extra` skipped halfwords; only the first index is read
 * and it selects all three attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_selfnormal_colour_16_skipping: indexed strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, a colour in 16-byte records; the vertex arrays are pointed
 *   at the records and each stream index is sent for GX to fetch. Each vertex takes the first of
 *   three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_colour_16_skipping(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(3, 3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 16);
    fn_8024DA00(10, vertices, 16);
    fn_8024DA00(11, vertices + 12, 16);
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A018C: indexed strips over 28-byte records: position with a normal, two skipped index slots per vertex --- */

/* Indexed position+normal strips over 28-byte records (normal at +12; the
 * colour word at +24 is not sent).
 * Each stream vertex is one index followed by 2 + `extra` skipped halfwords; the
 * index selects both the position and the normal.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip (bits 14-15);
 * a negative strip count (reversed winding) takes its cull mode from the first table,
 * a positive one from the second. The stream contract requires nonzero counts. */
/*
 * strips_indexed_normal_28_skipping: indexed strips over 28-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; the vertex arrays are pointed at the records and each stream index is
 *   sent for GX to fetch. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_28_skipping(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A02E8: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/* Indexed position+normal strips over 28-byte vertex records whose packed
 * ARGB8888 colour is sent as two direct s16 texcoord pairs instead of a
 * colour: TEX0 = (byte 2, byte 1) and TEX1 = (byte 0, byte 3) of the word.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count takes its cull mode from the first
 * table, a positive one from the second. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_packed_uv_28_skipping: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; the vertex arrays are pointed at the records and each stream index is sent for GX to
 *   fetch. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_packed_uv_28_skipping(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    colors = PosNrmClrColors(vertices);
    do {
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            packed = PosNrmClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A04D8: indexed strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex --- */

/* Indexed position+normal+colour strips over 28-byte vertex records (normal at
 * +12, colour at +24). Each stream vertex holds three indices plus `extra`
 * skipped halfwords; only the first index is read and it selects all three
 * attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_colour_28_skipping: indexed strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; the vertex arrays are pointed at the records and each stream
 *   index is sent for GX to fetch. Each vertex takes the first of three index slots in the
 *   stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_colour_28_skipping(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(3, 3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 28);
    fn_8024DA00(10, vertices + 12, 28);
    fn_8024DA00(11, vertices + 24, 28);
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
            stream += extra + 2;
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A0668: indexed strips over 16-byte records: position with the position sent again as the normal --- */

/* Indexed position+normal strips over 16-byte records; both attribute arrays
 * share the record base, and each vertex index selects both attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_selfnormal_16: indexed strips over 16-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 16-byte records; the vertex arrays are pointed at the
 *   records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_16(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 16);
    fn_8024DA00(10, vertices, 16);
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
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A07C0: indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Indexed position strips over 16-byte vertex records (position + packed
 * ARGB8888 colour); the normal array aliases the record base with the same
 * stride. The packed colour is sent as two direct s16 texcoord pairs:
 * TEX0 = (byte 2, byte 1) and TEX1 = (byte 0, byte 3) of the word.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count takes its cull mode from the first
 * table, a positive one from the second. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_selfnormal_packed_uv_16: indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; the vertex arrays are pointed at the records and
 *   each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_packed_uv_16(s16 *stream, const PosClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosClrVertex));
    fn_8024DA00(10, &vertices->pos, sizeof(PosClrVertex));
    colors = PosClrColors(vertices);
    do {
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra;
            GXPosition1x16(index);
            GXNormal1x16(index);
            packed = PosClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A09AC: indexed position+normal+colour strips over 16-byte vertex records --- */

/* Indexed position+normal+colour strips over 16-byte vertex records; nonzero counts required. */
void strips_indexed_normal_colour_16(s16 *stream, const PosClrVertex *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    u16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(3, 3, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    /* Normals are read from the position triple of each record. */
    fn_8024DA00(9, &vertices->pos, sizeof(PosClrVertex));
    fn_8024DA00(10, &vertices->pos, sizeof(PosClrVertex));
    fn_8024DA00(11, &vertices->color, sizeof(PosClrVertex));
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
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
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A0B38: indexed strips over 12-byte records: position with the position sent again as the normal --- */

/* Indexed position+normal strips over one packed Vec3 array; both attribute
 * arrays share the base, and each vertex index selects both attributes.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count (reversed winding) takes its cull
 * mode from the first table, a positive one from the second.
 * The stream contract requires nonzero strip and vertex counts. */
/*
 * strips_indexed_selfnormal_12: indexed strips over 12-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 12-byte records; the vertex arrays are pointed at the
 *   records and each stream index is sent for GX to fetch.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_selfnormal_12(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, vertices, 12);
    fn_8024DA00(10, vertices, 12);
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
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A0C90: indexed position+normal strips over 28-byte vertex records --- */

/* Indexed position+normal strips over 28-byte vertex records; nonzero counts required. */
void strips_indexed_normal_28(s16 *stream, const u8 *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    s16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal(3,3);
    fn_8024D294(0,9,1,4,0);
    fn_8024D294(0,10,0,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9,vertices,28);
    fn_8024DA00(10,vertices + 12,28);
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
            index = *stream++;
            stream += extra;
            GXPosition1x16(index);
            GXNormal1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A0DE8: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy) --- */

/* Indexed position+normal strips over 28-byte vertex records whose packed
 * ARGB8888 colour is sent as two direct s16 texcoord pairs instead of a
 * colour: TEX0 = (byte 2, byte 1) and TEX1 = (byte 0, byte 3) of the word.
 * `header` packs the strip count (low 14 bits) and the per-vertex skip
 * (bits 14-15); a negative strip count takes its cull mode from the first
 * table, a positive one from the second. The stream contract requires
 * nonzero strip and vertex counts. */
/*
 * strips_indexed_normal_packed_uv_28_second: indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; the vertex arrays are pointed at the records and each stream index is sent for GX to
 *   fetch. The same code as strips_indexed_normal_packed_uv_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_indexed_normal_packed_uv_28_second(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    const u32 *colors;
    s32 extra;
    s32 count;
    s32 length;
    s16 index;
    u32 packed;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 3);
    fn_8024CD94(10, 3);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    colors = PosNrmClrColors(vertices);
    do {
        length = *stream++;
        if (length < 0) {
            count = -length;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
            count = length;
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            index = *stream++;
            stream += extra;
            GXPosition1x16(index);
            GXNormal1x16(index);
            packed = PosNrmClrColorAt(colors, index);
            GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
            GXTexCoord2s16(packed >> 24, packed & 0xFF);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A0FD4: indexed position+normal+colour strips over 28-byte vertex records --- */

/* Indexed position+normal+colour strips over 28-byte vertex records; nonzero counts required. */
void strips_indexed_normal_colour_28_second(s16 *stream, const PosNrmClrVertex *vertices, s32 header, s32 mode)
{
    u32 total;
    u32 cull;
    s32 extra;
    s32 count;
    u16 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(3, 3, 3);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    fn_8024DA00(9, &vertices->pos, sizeof(PosNrmClrVertex));
    fn_8024DA00(10, &vertices->nrm, sizeof(PosNrmClrVertex));
    fn_8024DA00(11, &vertices->color, sizeof(PosNrmClrVertex));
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
            GXPosition1x16(index);
            GXNormal1x16(index);
            GXColor1x16(index);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}
