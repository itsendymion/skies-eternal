/*
 * line_mesh: lines in the 3D scene drawn straight from arrays of positions and
 * colours (and texture coordinates, when the flags say textured): the effects' trails,
 * rays and outlines. The colours are packed words with alpha first and are rotated
 * for the hardware; the s16 texture coordinates are 1/256ths.
 *
 * The functions are in retail address order (0x802AA2F0 to 0x802AAE5C) and still
 * carry their address names.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Vec3;

typedef struct TexCoord {
    s16 s;
    s16 t;
} TexCoord;

/* The arrays a caller builds (host memory). */
typedef struct LineMesh {
    Vec3 *positions;
    u32 *colors;
    TexCoord *texcoords;
} LineMesh;

extern void fn_8024E478(u8 type, u8 format, u16 count);
extern void fn_8024E5F0(u8 width, u32 offsets);
extern void primitive_apply_pipeline_preset(s32 preset, s32 enabled);
extern void view_load_projection(void);

/* --- 0x802AA2F0: draw a line mesh: a strip, spokes and an outline, or pairs --- */

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32((unsigned int)(color));
}

static inline void GXTexCoord2f32(f32 s, f32 t)
{
    skies_fifo_f32((float)(s));
    skies_fifo_f32((float)(t));
}

static inline void DrawVertexTextured(Vec3 *position, u32 *color, TexCoord *texcoord)
{
    GXPosition3f32(position->x, position->y, position->z);
    GXColor1u32(__rlwinm(*color, 8, 0, 31));
    GXTexCoord2f32(0.00390625f * texcoord->s, 0.00390625f * texcoord->t);
}

static inline void DrawVertex(Vec3 *position, u32 *color)
{
    GXPosition3f32(position->x, position->y, position->z);
    GXColor1u32(__rlwinm(*color, 8, 0, 31));
}

/* Direct-mode line mesh: GXSetLineWidth(7), render preset 0 (textured,
 * flags bit 31) or 4, then by flags: bit 1 = one GX_LINESTRIP through all
 * vertices; bit 0 = GX_LINES spokes from vertex 0 plus the closed outline
 * 1..n-1 -> 1 (texcoord 0 on vertex 0, texcoord 1 everywhere else); else
 * GX_LINES over consecutive pairs. Colours are rotated left 8 bits; s16
 * texcoords are scaled by 1/256. flags bit 6 enables the preset option.
 * The spoke fan keeps vertex 0's position, colour and texcoord in "first"
 * pointers and advances the walkers past it, like the other two cursors. */
void line_mesh_draw(LineMesh *mesh, s32 count, u32 flags)
{
    s32 enabled;
    Vec3 *positions;
    u32 *colors;
    Vec3 *first_position;
    TexCoord *texcoords;
    Vec3 *second_position;
    u32 *first_color;
    u32 *second_color;
    s32 i;
    s32 pairs;
    TexCoord *first_texcoord;

    enabled = 0;
    positions = mesh->positions;
    colors = mesh->colors;
    if (flags & 0x40) {
        enabled = 1;
    }
    view_load_projection();
    fn_8024E5F0(7, 0);
    if (flags & 0x80000000) {
        texcoords = mesh->texcoords;
        primitive_apply_pipeline_preset(0, enabled);
        if (flags & 2) {
            fn_8024E478(0xB0, 0, count);
            for (i = 0; i < count; i++) {
                DrawVertexTextured(positions, colors, texcoords);
                positions++;
                colors++;
                texcoords++;
            }
        } else if (flags & 1) {
            first_position = positions;
            first_color = colors;
            first_texcoord = texcoords;
            positions++;
            colors++;
            texcoords++;
            second_position = positions;
            second_color = colors;
            fn_8024E478(0xA8, 0, (count - 1) * 4);
            for (i = count - 2; i > 0; i--) {
                DrawVertexTextured(first_position, first_color, first_texcoord);
                DrawVertexTextured(positions, colors, texcoords);
                DrawVertexTextured(positions, colors, texcoords);
                positions++;
                colors++;
                DrawVertexTextured(positions, colors, texcoords);
            }
            DrawVertexTextured(first_position, first_color, first_texcoord);
            DrawVertexTextured(positions, colors, texcoords);
            DrawVertexTextured(positions, colors, texcoords);
            DrawVertexTextured(second_position, second_color, texcoords);
        } else {
            pairs = count >> 1;
            fn_8024E478(0xA8, 0, count);
            for (i = 0; i < pairs; i++) {
                DrawVertexTextured(&positions[0], &colors[0], &texcoords[0]);
                DrawVertexTextured(&positions[1], &colors[1], &texcoords[1]);
                positions += 2;
                colors += 2;
                texcoords += 2;
            }
        }
    } else {
        primitive_apply_pipeline_preset(4, enabled);
        if (flags & 2) {
            fn_8024E478(0xB0, 0, count);
            for (i = 0; i < count; i++) {
                DrawVertex(positions, colors);
                positions++;
                colors++;
            }
        } else if (flags & 1) {
            first_position = positions;
            first_color = colors;
            positions++;
            colors++;
            second_position = positions;
            second_color = colors;
            fn_8024E478(0xA8, 0, (count - 1) * 4);
            for (i = count - 2; i > 0; i--) {
                DrawVertex(first_position, first_color);
                DrawVertex(positions, colors);
                DrawVertex(positions, colors);
                positions++;
                colors++;
                DrawVertex(positions, colors);
            }
            DrawVertex(first_position, first_color);
            DrawVertex(positions, colors);
            DrawVertex(positions, colors);
            DrawVertex(second_position, second_color);
        } else {
            pairs = count >> 1;
            fn_8024E478(0xA8, 0, count);
            for (i = 0; i < pairs; i++) {
                DrawVertex(&positions[0], &colors[0]);
                DrawVertex(&positions[1], &colors[1]);
                positions += 2;
                colors += 2;
            }
        }
    }
}

/* --- 0x802AAE5C: draw a line mesh as an alternating strip or a closed loop --- */

/* Draw a textured or untextured alternating strip or closed line loop. */

static inline void draw_strip_textured(LineMesh *mesh, s32 count, u32 flags)
{
    TexCoord *uv;
    s32 remaining;
    s32 lo;
    s32 hi;
    s32 index;
    s32 n;
    Vec3 *positions;
    u32 *colors;
    TexCoord *texcoords;

    lo = 0;
    positions = mesh->positions;
    colors = mesh->colors;
    remaining = count;
    texcoords = mesh->texcoords;
    hi = count;
    index = lo;
    n = lo;

    view_load_projection();
    primitive_apply_pipeline_preset(0, flags & 0x40);
    fn_8024E478(0x98, 0, count);
    do {
        uv = &texcoords[index];
        GXPosition3f32(positions[index].x, positions[index].y, positions[index].z);
        GXColor1u32(__rlwinm(colors[index], 8, 0, 31));
        GXTexCoord2f32(0.00390625f * uv->s, 0.00390625f * uv->t);
        if (++n & 1) {
            index = --hi;
        } else {
            index = ++lo;
        }
    } while (--remaining > 0);
}

static inline void draw_loop_textured(LineMesh *mesh, s32 count, u32 flags)
{
    s32 remaining;
    Vec3 *positions;
    u32 *colors;
    Vec3 *first_position;
    u32 *first_color;
    TexCoord *texcoords;
    TexCoord *first_texcoord;

    positions = mesh->positions;
    remaining = count;
    colors = mesh->colors;
    texcoords = mesh->texcoords;
    first_position = positions;
    first_color = colors;
    first_texcoord = texcoords;

    view_load_projection();
    primitive_apply_pipeline_preset(0, flags & 0x40);
    fn_8024E5F0(7, 0);
    fn_8024E478(0xB0, 0, count + 1);
    do {
        GXPosition3f32(positions->x, positions->y, positions->z);
        positions++;
        GXColor1u32(__rlwinm(*colors, 8, 0, 31));
        colors++;
        GXTexCoord2f32(0.00390625f * texcoords->s, 0.00390625f * texcoords->t);
        texcoords++;
    } while (--remaining > 0);
    GXPosition3f32(first_position->x, first_position->y, first_position->z);
    GXColor1u32(__rlwinm(*first_color, 8, 0, 31));
    GXTexCoord2f32(0.00390625f * first_texcoord->s, 0.00390625f * first_texcoord->t);
}

static inline void draw_strip(LineMesh *mesh, s32 count, u32 flags)
{
    s32 hi;
    s32 lo;
    s32 index;
    s32 n;
    Vec3 *positions;
    u32 *colors;

    lo = 0;
    positions = mesh->positions;
    colors = mesh->colors;
    hi = count;
    index = lo;
    n = lo;

    view_load_projection();
    primitive_apply_pipeline_preset(4, flags & 0x40);
    fn_8024E478(0x98, 0, count);
    do {
        GXPosition3f32(positions[index].x, positions[index].y, positions[index].z);
        GXColor1u32(__rlwinm(colors[index], 8, 0, 31));
        if (++n & 1) {
            index = --hi;
        } else {
            index = ++lo;
        }
    } while (--count > 0);
}

static inline void draw_loop(LineMesh *mesh, s32 count, u32 flags)
{
    Vec3 *positions;
    u32 *colors;
    Vec3 *first_position;
    u32 *first_color;

    positions = mesh->positions;
    colors = mesh->colors;
    first_position = positions;
    first_color = colors;

    view_load_projection();
    primitive_apply_pipeline_preset(4, flags & 0x40);
    fn_8024E5F0(7, 0);
    fn_8024E478(0xB0, 0, count + 1);
    do {
        GXPosition3f32(positions->x, positions->y, positions->z);
        positions++;
        GXColor1u32(__rlwinm(*colors, 8, 0, 31));
        colors++;
    } while (--count > 0);
    GXPosition3f32(first_position->x, first_position->y, first_position->z);
    GXColor1u32(__rlwinm(*first_color, 8, 0, 31));
}

void line_mesh_draw_strip_or_loop(LineMesh *mesh, s32 count, u32 flags)
{
    if (flags & 0x80000000) {
        if (flags & 0x20) {
            draw_strip_textured(mesh, count, flags);
        } else {
            draw_loop_textured(mesh, count, flags);
        }
    } else {
        if (flags & 0x20) {
            draw_strip(mesh, count, flags);
        } else {
            draw_loop(mesh, count, flags);
        }
    }
}
