/* gxr's draws: decodes the game's vertices into a batch, and sends the batch with the state
 * it was made under when that state is about to change. */
#include "gl.h"
#include "state.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const u8 *gx_array_data(u32 i);

/* How one attribute is read: from the vertex itself or through an index, in what type, and
 * where it goes in the batch's vertex. */
typedef struct {
    u8 attribute;
    u8 mode;       /* 1 direct, 2 an 8-bit index, 3 a 16-bit one */
    u8 type;       /* 0 u8, 1 s8, 2 u16, 3 s16, 4 float; for a colour its own six */
    u8 count;      /* components used */
    u8 size;       /* bytes in the command's vertex */
    u8 want;       /* components written */
    s8 out;        /* offset in the batch's vertex in floats, -1 when the program ignores it */
    float scale;
} loader;

static loader loaders[VA_COUNT];
static int loader_count;
static int loader_format = -1;
static u32 loader_stride;      /* of the command's vertices */

/* Where each uniform's vec4s lie in a set of them. */
static const u8 u_at[U_COUNT + 1] = {0, 4, 34, 64, 88, 112, 116, 120, 122, 124, 164, 165, 166, 174, 180, 188};
#define U_VECTORS 188

/* Everything of the state a draw uses, in the form GL takes it. Draws in a row that come to
 * the same one are sent together. */
typedef struct {
    gl_program *program;
    const gl_texture *textures[8];
    u8 modes[8];
    u32 raster[4]; /* depth, blending, culling, whether the picture has alpha */
    float view[6];
    u32 scissor[4]; /* the two registers; or, with the first's top bit set, a box in the target's pixels */
    u32 want;       /* solid if this is found to hold (shader_alpha_wants), or 0 */
    float u[U_VECTORS][4];
} effective;
static effective batch, next;
static int batch_valid;
static u32 uniform_version[U_COUNT]; /* counts the batch's changes of each: a program that has this one's is up to date */
static u32 memory_seen;
static u32 raster_sent[4], scissor_sent[4];
static float view_sent[6];
static int raster_known, view_known; /* 0 after something else set GL's own */
gxr_breaks_t gxr_breaks;
u64 (*gxr_clock)(void);

#define MAX_VERTICES 65536
#define MAX_INDICES (65536 * 3)
static float *vertices;
static u16 *indices;
static u32 vertex_count, index_count;
static struct { /* the batch before the one held, when that may be a layer over it (may_be_layer) */
    effective state; /* but for its uniforms: they are the same */
    u32 vertices, indices; /* 0 without one */
} under;
static float *layered; /* the vertices of both */
enum { LAYERED_FLOATS = 48 * 1024 };
static unsigned line_mode, line_mode_sent; /* 0, or GL_LINES, GL_POINTS */

static int target_width, target_height;
static u32 pictures_shown;
static unsigned framebuffer, picture, depth_buffer, vertex_buffer, index_buffer;
static unsigned bound_program;
static u32 enabled_attributes;

static const u8 color_sizes[8] = {2, 3, 4, 2, 3, 4, 4, 4};
static const u8 type_sizes[8] = {1, 1, 2, 2, 4, 4, 4, 4};

void draw_format_changed(void) { loader_format = -1; }

void draw_forget(void) {
    batch_valid = 0;
    vertex_count = index_count = under.indices = 0;
    memset(&batch, 0, sizeof(batch));
    memset(&next, 0, sizeof(next));
    gx_dirty = ~0u;
}

/* Reads vertex format f out of CP's registers. */
static void make_loaders(u32 f) {
    const u32 vcd = gx.cp[0x50], vcd_tex = gx.cp[0x60];
    const u32 a = gx.cp[0x70 + f], b = gx.cp[0x80 + f], c = gx.cp[0x90 + f];
    const u32 tex[8] = {BITS(a, 21, 9), BITS(b, 0, 9), BITS(b, 9, 9), BITS(b, 18, 9), BITS(b, 27, 4) | BITS(c, 0, 5) << 4,
                        BITS(c, 5, 9), BITS(c, 14, 9), BITS(c, 23, 9)};
    u32 i;
    loader_count = 0;
    loader_stride = 0;
    for (i = 0; i < VA_COUNT; i++) {
        loader *l = &loaders[loader_count];
        u32 components = 1, bytes;
        const u32 mode = i < VA_POS ? BITS(vcd, i, 1) : i < VA_TEX0 ? BITS(vcd, 9 + (i - VA_POS) * 2, 2)
                                                                  : BITS(vcd_tex, (i - VA_TEX0) * 2, 2);
        if (mode == 0) {
            continue;
        }
        memset(l, 0, sizeof(*l));
        l->attribute = (u8)i;
        l->mode = (u8)mode;
        l->out = -1;
        l->scale = 1.0f;
        if (i < VA_POS) {
            bytes = 1;
        } else if (i == VA_POS) {
            components = BITS(a, 0, 1) ? 3 : 2;
            l->type = (u8)BITS(a, 1, 3);
            l->scale = l->type < 4 ? 1.0f / (float)(1u << BITS(a, 4, 5)) : 1.0f;
            l->want = 3;
            bytes = type_sizes[l->type] * components;
        } else if (i == VA_NRM) {
            components = BITS(a, 9, 1) ? 9 : 3;
            l->type = (u8)BITS(a, 10, 3);
            l->scale = l->type < 2 ? 1.0f / 64.0f : l->type < 4 ? 1.0f / 16384.0f : 1.0f;
            l->want = 3;
            bytes = type_sizes[l->type] * components;
        } else if (i < VA_TEX0) {
            l->type = (u8)(i == VA_CLR0 ? BITS(a, 14, 3) : BITS(a, 18, 3));
            bytes = color_sizes[l->type];
        } else {
            const u32 t = tex[i - VA_TEX0];
            components = (t & 1) ? 2 : 1;
            l->type = (u8)BITS(t, 1, 3);
            l->scale = l->type < 4 ? 1.0f / (float)(1u << BITS(t, 4, 5)) : 1.0f;
            l->want = 2;
            bytes = type_sizes[l->type] * components;
        }
        l->count = (u8)(components > 3 ? 3 : components);
        if (mode == 1) {
            l->size = (u8)bytes;
        } else {
            l->size = (u8)((mode == 2 ? 1 : 2) * (i == VA_NRM && BITS(a, 9, 1) && BITS(a, 31, 1) ? 3 : 1));
        }
        loader_stride += l->size;
        loader_count++;
    }
    loader_format = (int)f;
}

u32 draw_vertex_size(u32 format) {
    if (loader_format != (int)format) {
        make_loaders(format);
    }
    return loader_stride;
}

static int attribute_slot(u32 attribute) {
    return attribute == VA_PNMTXIDX ? A_MTX : attribute < VA_POS ? -1 : attribute == VA_POS ? A_POS : attribute == VA_NRM ? A_NRM
         : attribute < VA_TEX0 ? A_CLR0 + (int)(attribute - VA_CLR0) : A_TEX0 + (int)(attribute - VA_TEX0);
}

static void load_components(const loader *l, const u8 *p, int little, float *out) {
    u32 i;
    for (i = 0; i < l->count; i++) {
        float v;
        switch (l->type) {
        case 0: v = (float)p[i]; break;
        case 1: v = (float)(s8)p[i]; break;
        case 2: v = (float)(u16)(little ? p[i * 2] | p[i * 2 + 1] << 8 : p[i * 2 + 1] | p[i * 2] << 8); break;
        case 3: v = (float)(s16)(little ? p[i * 2] | p[i * 2 + 1] << 8 : p[i * 2 + 1] | p[i * 2] << 8); break;
        default: {
            u32 w;
            memcpy(&w, p + i * 4, 4);
            if (!little) {
                w = __builtin_bswap32(w);
            }
            memcpy(&v, &w, 4);
            break;
        }
        }
        out[i] = v * l->scale;
    }
    for (; i < l->want; i++) {
        out[i] = 0.0f;
    }
}

static void load_color(const loader *l, const u8 *p, int little, u8 *out) {
    u32 v;
    switch (l->type) {
    case 0:
        v = little ? (u32)(p[0] | p[1] << 8) : (u32)(p[1] | p[0] << 8);
        out[0] = (u8)((v >> 11) << 3 | v >> 13), out[1] = (u8)((v >> 5 & 63) << 2 | (v >> 9 & 3));
        out[2] = (u8)((v & 31) << 3 | (v >> 2 & 7)), out[3] = 255;
        break;
    case 1: case 2: out[0] = p[0], out[1] = p[1], out[2] = p[2], out[3] = 255; break;
    case 3:
        v = little ? (u32)(p[0] | p[1] << 8) : (u32)(p[1] | p[0] << 8);
        out[0] = (u8)((v >> 12) * 17), out[1] = (u8)((v >> 8 & 15) * 17), out[2] = (u8)((v >> 4 & 15) * 17);
        out[3] = (u8)((v & 15) * 17);
        break;
    case 4:
        v = (u32)p[0] << 16 | (u32)p[1] << 8 | p[2];
        out[0] = (u8)((v >> 18) << 2 | v >> 22), out[1] = (u8)((v >> 12 & 63) << 2 | (v >> 16 & 3));
        out[2] = (u8)((v >> 6 & 63) << 2 | (v >> 10 & 3)), out[3] = (u8)((v & 63) << 2 | (v >> 4 & 3));
        break;
    default: memcpy(out, p, 4); break;
    }
}

typedef struct {
    const u8 *in;         /* the attribute in the first vertex */
    u32 step;             /* bytes to the next vertex's */
    const u8 *data;       /* the array it indexes */
    u32 stride, size;
    int little;
} column;

static const u8 zeros[16];

static const u8 *past_array(u32 index) {
    gx_unsupported("a vertex index past its array", index);
    return zeros;
}

/* Runs the statement given for each vertex, with p the attribute's bytes and o where it goes. */
#define EACH(...)                                                                                                      \
    do {                                                                                                               \
        const u8 *q = c->in;                                                                                           \
        float *o = out;                                                                                                \
        u32 v;                                                                                                         \
        if (l->mode == 1) {                                                                                            \
            for (v = 0; v < count; v++, q += c->step, o += out_stride) {                                               \
                const u8 *p = q;                                                                                       \
                __VA_ARGS__                                                                                                   \
            }                                                                                                          \
        } else {                                                                                                       \
            const int wide = l->mode != 2;                                                                             \
            for (v = 0; v < count; v++, q += c->step, o += out_stride) {                                               \
                const u32 index = wide ? (u32)(q[0] << 8 | q[1]) : q[0], offset = index * c->stride;                   \
                const u8 *p = offset < c->size ? c->data + offset : past_array(index);                                 \
                __VA_ARGS__                                                                                                   \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

static inline u32 word(const u8 *p, int little) {
    u32 w;
    memcpy(&w, p, 4);
    return little ? w : __builtin_bswap32(w);
}

static inline float half(const u8 *p, int little) {
    u16 h;
    memcpy(&h, p, 2);
    return (float)(s16)(little ? h : __builtin_bswap16(h));
}

/* One attribute of count vertices. The formats the game draws most in have loops of their own:
 * an attribute at a time is what keeps the choices out of them. */
static void load_column(const loader *l, const column *c, u32 count, float *out, u32 out_stride) {
    const float scale = l->scale;
    const int little = c->little;
    if (l->attribute < VA_POS) {
        EACH({ const u8 m[4] = {p[0] & 63, 0, 0, 0}; memcpy(o, m, 4); });
    } else if (l->attribute == VA_CLR0 || l->attribute == VA_CLR1) {
        if (l->type == 5) {
            EACH({ memcpy(o, p, 4); });
        } else {
            EACH({ load_color(l, p, little, (u8 *)o); });
        }
    } else if (l->type >= 4 && l->count == 3) {
        if (little) {
            EACH({ const u32 w[3] = {word(p, 1), word(p + 4, 1), word(p + 8, 1)}; memcpy(o, w, 12); });
        } else {
            EACH({ const u32 w[3] = {word(p, 0), word(p + 4, 0), word(p + 8, 0)}; memcpy(o, w, 12); });
        }
    } else if (l->type >= 4 && l->count == 2 && l->want == 2) {
        if (little) {
            EACH({ const u32 w[2] = {word(p, 1), word(p + 4, 1)}; memcpy(o, w, 8); });
        } else {
            EACH({ const u32 w[2] = {word(p, 0), word(p + 4, 0)}; memcpy(o, w, 8); });
        }
    } else if (l->type == 3 && l->count == 3) {
        EACH({ o[0] = half(p, little) * scale; o[1] = half(p + 2, little) * scale; o[2] = half(p + 4, little) * scale; });
    } else if (l->type == 3 && l->count == 2 && l->want == 2) {
        EACH({ o[0] = half(p, little) * scale; o[1] = half(p + 2, little) * scale; });
    } else {
        EACH({ load_components(l, p, little, o); });
    }
}
#undef EACH

#if defined(__ARM_NEON)
#include <arm_neon.h>
/* The layout nearly all of a character comes in (strips_direct.c): a position and a normal in
 * floats and a texture coordinate in halves, all in the vertex itself. One vertex at a time in the
 * vector unit; 0 when the layout is another. */
static int load_characters(const u8 *in, u32 count, float *out, u32 out_stride) {
    const gl_program *p = batch.program;
    const loader *t = &loaders[2];
    const int at_position = p->out_at[A_POS], at_normal = p->out_at[A_NRM], at_coordinate = p->out_at[A_TEX0];
    float32x2_t scale;
    u32 v;
    if (loader_count != 3 || loader_stride != 28 || loaders[0].attribute != VA_POS || loaders[0].mode != 1 ||
        loaders[0].type < 4 || loaders[0].count != 3 || loaders[1].attribute != VA_NRM || loaders[1].mode != 1 ||
        loaders[1].type < 4 || loaders[1].count != 3 || loaders[1].size != 12 || t->attribute != VA_TEX0 || t->mode != 1 ||
        t->type != 3 || t->count != 2 || at_position < 0) {
        return 0;
    }
    scale = vdup_n_f32(t->scale);
    for (v = 0; v < count; v++, in += 28, out += out_stride) {
        const float32x4_t position = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(in)));
        const float32x4_t rest = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(in + 12)));
        __builtin_prefetch(in + 128);
        vst1_f32(out + at_position, vget_low_f32(position));
        vst1q_lane_f32(out + at_position + 2, position, 2);
        if (at_normal >= 0) {
            vst1_f32(out + at_normal, vget_low_f32(rest));
            vst1q_lane_f32(out + at_normal + 2, rest, 2);
        }
        if (at_coordinate >= 0) { /* rest's last word, whose halves the turn above exchanged */
            const int16x4_t halves = vrev32_s16(vreinterpret_s16_f32(vget_high_f32(rest)));
            const float32x2_t both = vcvt_f32_s32(vget_high_s32(vmovl_s16(halves)));
            vst1_f32(out + at_coordinate, vmul_f32(both, scale));
        }
    }
    return 1;
}
#endif

/* Decodes count vertices onto the end of the batch; 0 when an array they index is missing. */
#if defined(__ARM_NEON)
/* The same for scenery: a position, a normal, a colour and a texture coordinate. */
static int load_scenery(const u8 *in, u32 count, float *out, u32 out_stride) {
    const gl_program *p = batch.program;
    const loader *t = &loaders[3];
    const int at_position = p->out_at[A_POS], at_normal = p->out_at[A_NRM], at_colour = p->out_at[A_CLR0],
              at_coordinate = p->out_at[A_TEX0];
    float32x2_t scale;
    u32 v;
    if (loader_count != 4 || loader_stride != 32 || loaders[0].attribute != VA_POS || loaders[0].mode != 1 ||
        loaders[0].type < 4 || loaders[0].count != 3 || loaders[1].attribute != VA_NRM || loaders[1].mode != 1 ||
        loaders[1].type < 4 || loaders[1].count != 3 || loaders[1].size != 12 || loaders[2].attribute != VA_CLR0 ||
        loaders[2].mode != 1 || loaders[2].type != 5 || t->attribute != VA_TEX0 || t->mode != 1 || t->type != 3 ||
        t->count != 2 || at_position < 0) {
        return 0;
    }
    scale = vdup_n_f32(t->scale);
    for (v = 0; v < count; v++, in += 32, out += out_stride) {
        const float32x4_t position = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(in)));
        const uint8x16_t raw = vld1q_u8(in + 16);
        __builtin_prefetch(in + 128);
        vst1_f32(out + at_position, vget_low_f32(position));
        vst1q_lane_f32(out + at_position + 2, position, 2);
        if (at_normal >= 0) {
            vst1q_lane_f32(out + at_normal, position, 3);
            vst1_f32(out + at_normal + 1, vreinterpret_f32_u8(vrev32_u8(vget_low_u8(raw))));
        }
        if (at_colour >= 0) {
            vst1q_lane_u32((u32 *)(void *)(out + at_colour), vreinterpretq_u32_u8(raw), 2);
        }
        if (at_coordinate >= 0) {
            const int16x4_t halves = vreinterpret_s16_u8(vrev16_u8(vget_high_u8(raw)));
            vst1_f32(out + at_coordinate, vmul_f32(vcvt_f32_s32(vget_high_s32(vmovl_s16(halves))), scale));
        }
    }
    return 1;
}
#endif

static int load_vertices(const u8 *in, u32 count) {
    const u32 out_stride = batch.program->out_stride;
    float *out = vertices + (size_t)vertex_count * out_stride;
    column columns[VA_COUNT];
    int i;
#if defined(__ARM_NEON)
    if (load_characters(in, count, out, out_stride) || load_scenery(in, count, out, out_stride)) {
        return 1;
    }
#endif
    for (i = 0; i < loader_count; i++) {
        loader *l = &loaders[i];
        column *c = &columns[i];
        const int slot = attribute_slot(l->attribute);
        l->out = slot >= 0 ? batch.program->out_at[slot] : -1;
        c->in = in;
        c->step = loader_stride;
        c->little = 0;
        in += l->size;
        if (l->mode > 1 && l->out >= 0) {
            const u32 a = l->attribute - VA_POS;
            c->data = gx_array_data(a);
            c->stride = gx.cp[0xB0 + a] & 0xFF;
            c->size = gx.arrays[a].size;
            c->little = gx.arrays[a].little;
            if (c->data == NULL) {
                gx_unsupported("a vertex array the recording lacks", a);
                return 0;
            }
        }
    }
    for (i = 0; i < loader_count; i++) {
        if (loaders[i].out >= 0) {
            load_column(&loaders[i], &columns[i], count, out + loaders[i].out, out_stride);
        }
    }
    return 1;
}

/* --- state into GL --- */

/* The vec4s of uniform u that program p reads. */
static u32 uniform_size(const gl_program *p, u32 u) {
    return (u == U_PM || u == U_NM) && !p->key.has_pnmtx ? 3 : (u32)(u_at[u + 1] - u_at[u]);
}

static void uniform(u32 u, const float *values, u32 count) { memcpy(next.u[u_at[u]], values, count * 16); }

static float fog_float(u32 v) {
    const u32 bits = BITS(v, 19, 1) << 31 | BITS(v, 11, 8) << 23 | BITS(v, 0, 11) << 12;
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

static void rgba(u32 v, float *out) {
    out[0] = (float)(v >> 24) / 255.0f;
    out[1] = (float)(v >> 16 & 255) / 255.0f;
    out[2] = (float)(v >> 8 & 255) / 255.0f;
    out[3] = (float)(v & 255) / 255.0f;
}

/* Which uniforms each of the state's parts goes into. */
static u32 uniforms_of(u32 dirty) {
    return (dirty & D_PROJECTION ? 1u << U_PROJ : 0) | (dirty & D_MATRIX ? 1u << U_PM | 1u << U_NM | 1u << U_TM : 0) |
           (dirty & D_POST ? 1u << U_PP : 0) | (dirty & D_LIGHT ? 1u << U_LIGHT : 0) | (dirty & D_SIZE ? 1u << U_SIZE : 0) |
           (dirty & D_UNIFORM ? 1u << U_TEV | 1u << U_KONST | 1u << U_AMB | 1u << U_MAT | 1u << U_FOG | 1u << U_FOGC | 1u << U_IND | 1u << U_SCALE : 0);
}

/* Works out the uniforms the next draw's program reads that hang on the parts given; the rest keep what
 * they had. */
static void gather_uniforms(u32 dirty) {
    const gl_program *p = next.program;
    float m[40][4];
    u32 i, j;
    if (dirty & D_PROJECTION) {
        for (j = 0; j < 4; j++) {
            m[0][j] = gx.proj[0][j];
            m[1][j] = -gx.proj[1][j];                        /* the picture's first row is its top */
            m[2][j] = 2.0f * gx.proj[2][j] + gx.proj[3][j];  /* depth: GX has -w to 0, GL -w to w */
            m[3][j] = gx.proj[3][j];
        }
        uniform(U_PROJ, m[0], 4);
    }
    if (!(dirty & D_MATRIX)) {
    } else if (p->key.has_pnmtx) {
        uniform(U_PM, gx.mtx[0], 30);
    } else {
        const u32 row = gx.cp[0x30] & 63;
        uniform(U_PM, gx.mtx[row < 62 ? row : 0], 3);
    }
    if ((dirty & D_MATRIX) && p->uniform[U_NM] >= 0) {
        const u32 rows = p->key.has_pnmtx ? 30 : 3, row = p->key.has_pnmtx ? 0 : gx.cp[0x30] & 63;
        for (i = 0; i < rows; i++) {
            memcpy(m[i], gx.nrm[(row + i) & 31], 12);
            m[i][3] = 0.0f;
        }
        uniform(U_NM, m[0], rows);
    }
    if ((dirty & D_MATRIX) && p->uniform[U_TM] >= 0 && p->key.texgens != 0) {
        for (i = 0; i < p->key.texgens; i++) {
            if (!((p->gens & ~p->key.tex_identity) >> i & 1)) {
                memset(m[i * 3], 0, 48);
                continue;
            }
            const u32 row = i < 4 ? BITS(gx.xf[0x18], 6 + i * 6, 6) : BITS(gx.xf[0x19], (i - 4) * 6, 6);
            memcpy(m[i * 3], gx.mtx[row < 62 ? row : 60], 48);
        }
        uniform(U_TM, m[0], p->key.texgens * 3u);
    }
    if ((dirty & D_POST) && p->uniform[U_PP] >= 0 && p->key.texgens != 0) {
        for (i = 0; i < p->key.texgens; i++) {
            const u32 row = gx.xf[0x50 + i] & 63;
            if (!((p->gens & ~p->key.post_identity) >> i & 1)) {
                memset(m[i * 3], 0, 48);
                continue;
            }
            memcpy(m[i * 3], gx.post[row < 62 ? row : 61], 48);
        }
        uniform(U_PP, m[0], p->key.texgens * 3u);
    }
    if ((dirty & D_LIGHT) && p->uniform[U_LIGHT] >= 0) {
        memset(m, 0, sizeof(m));
        for (i = 0; i < 8; i++) {
            const gx_light *l = &gx.lights[i];
            memcpy(m[i * 5], l->pos, 12);
            memcpy(m[i * 5 + 1], l->dir, 12);
            memcpy(m[i * 5 + 2], l->color, 16);
            memcpy(m[i * 5 + 3], l->cos_att, 12);
            memcpy(m[i * 5 + 4], l->dist_att, 12);
        }
        uniform(U_LIGHT, m[0], 40);
    }
    if ((dirty & D_SIZE) && p->uniform[U_SIZE] >= 0) {
        for (i = 0; i < 8; i++) {
            const u32 mode0 = gx.bp[(i < 4 ? 0x80 : 0xA0 - 4) + i];
            m[i][0] = (p->maps >> i & 1) && gx.textures[i].width != 0 ? (float)gx.textures[i].width : 1.0f;
            m[i][1] = (p->maps >> i & 1) && gx.textures[i].height != 0 ? (float)gx.textures[i].height : 1.0f;
            m[i][2] = (p->maps >> i & 1) ? (float)(s8)BITS(mode0, 9, 8) / 32.0f : 0.0f;
            m[i][3] = 0.0f;
        }
        uniform(U_SIZE, m[0], 8);
    }
    if (!(dirty & D_UNIFORM)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            m[i][j] = (p->registers >> (j == 3 ? i + 4 : i) & 1) ? gx.tev[i][j] : 0.0f;
            m[4 + i][j] = (p->konsts >> i & 1) ? gx.konst[i][j] : 0.0f;
        }
    }
    uniform(U_TEV, m[0], 4);
    uniform(U_KONST, m[4], 4);
    rgba(gx.xf[0x0A], m[0]);
    rgba(gx.xf[0x0B], m[1]);
    uniform(U_AMB, m[0], 2);
    rgba(gx.xf[0x0C], m[0]);
    rgba(gx.xf[0x0D], m[1]);
    uniform(U_MAT, m[0], 2);
    if (p->key.fog & 7) {
        const int shift = (int)(gx.bp[0xF0] & 31);
        const u32 c = gx.bp[0xF2];
        m[0][0] = (p->key.fog & 8) ? fog_float(gx.bp[0xEE]) : ldexpf(fog_float(gx.bp[0xEE]), shift);
        m[0][1] = ldexpf((float)gx.bp[0xEF] / 8388638.0f, shift - 1);
        m[0][2] = fog_float(gx.bp[0xF1]);
        m[0][3] = 0.0f;
        uniform(U_FOG, m[0], 1);
        rgba(c << 8 | 255, m[0]);
        uniform(U_FOGC, m[0], 1);
        if (BITS(gx.bp[0xE8], 10, 1)) {
            gx_unsupported("fog range adjustment", 0);
        }
    }
    if (p->uniform[U_IND] >= 0) {
        for (i = 0; i < 3; i++) { /* two rows of a 2x3 matrix, and its scale beside the first */
            const u32 *c = &gx.bp[6 + i * 3];
            const u32 exponent = BITS(c[0], 22, 2) | BITS(c[1], 22, 2) << 2 | BITS(c[2], 22, 1) << 4;
            for (j = 0; j < 3; j++) {
                m[i * 2][j] = (float)((s32)(c[j] << 21) >> 21) / 1024.0f;
                m[i * 2 + 1][j] = (float)((s32)(c[j] << 10) >> 21) / 1024.0f;
            }
            m[i * 2][3] = ldexpf(1.0f, (int)exponent - 17);
            m[i * 2 + 1][3] = 0.0f;
        }
        uniform(U_IND, m[0], 6);
    }
    if (p->uniform[U_SCALE] >= 0) {
        for (i = 0; i < 8; i++) {
            if (!(p->gens >> i & 1)) {
                memset(m[i], 0, 16);
                continue;
            }
            m[i][0] = (float)(gx.bp[0x30 + i * 2] & 0xFFFF) + 1.0f;
            m[i][1] = (float)(gx.bp[0x31 + i * 2] & 0xFFFF) + 1.0f;
            m[i][2] = m[i][3] = 0.0f;
        }
        uniform(U_SCALE, m[0], 8);
    }
}

static int has_alpha(void) { return (gx.bp[0x43] & 7) == 1; }

static void send_raster(void) {
    static const GLenum compares[8] = {GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS};
    const u32 z = batch.raster[0], mode = batch.raster[1], cull = batch.raster[2];
    const int alpha = batch.raster[3] != 0;
    if (z & 1) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(compares[BITS(z, 1, 3)]);
        glDepthMask((GLboolean)BITS(z, 4, 1));
    } else {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
    }
    if (!cull || line_mode != 0) {
        glDisable(GL_CULL_FACE);
    } else {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW); /* clockwise on the screen, in a picture stored top row first */
    }
    /* A picture without alpha keeps none, whatever is written there. The Vita's GPU draws what leaves a channel
     * as it was the way it draws what blends, hidden surfaces and all: so what does not blend writes all four. */
    glColorMask((GLboolean)BITS(mode, 3, 1), (GLboolean)BITS(mode, 3, 1), (GLboolean)BITS(mode, 3, 1),
                (GLboolean)(alpha ? BITS(mode, 4, 1) : BITS(mode, 3, 1) && (mode & 0x803) == 0));
    if (mode & 0x800) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_REVERSE_SUBTRACT);
        glBlendFunc(GL_ONE, GL_ONE);
    } else if (mode & 1) {
        const GLenum in_dst = alpha ? GL_DST_ALPHA : GL_ONE, out_dst = alpha ? GL_ONE_MINUS_DST_ALPHA : GL_ZERO;
        const GLenum source[8] = {GL_ZERO, GL_ONE, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA,
                                  GL_ONE_MINUS_SRC_ALPHA, in_dst, out_dst};
        const GLenum target[8] = {GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA,
                                  GL_ONE_MINUS_SRC_ALPHA, in_dst, out_dst};
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(source[BITS(mode, 8, 3)], target[BITS(mode, 5, 3)]);
    } else if (mode & 2) { /* of the logic operations, the three aurora does */
        const u32 op = BITS(mode, 12, 4);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(op == 3 ? GL_ONE : GL_ZERO, op == 5 ? GL_ONE : GL_ZERO);
        if (op != 0 && op != 3 && op != 5) {
            gx_unsupported("logic operation", op);
        }
    } else {
        glDisable(GL_BLEND);
    }
}

static void scaled(float left, float top, float right, float bottom, s32 out[4]) {
    const float sx = (float)target_width / 640.0f, sy = (float)target_height / 480.0f;
    s32 x0 = (s32)floorf(left * sx), y0 = (s32)floorf(top * sy), x1 = (s32)ceilf(right * sx), y1 = (s32)ceilf(bottom * sy);
    x0 = x0 < 0 ? 0 : x0 > target_width ? target_width : x0;
    y0 = y0 < 0 ? 0 : y0 > target_height ? target_height : y0;
    x1 = x1 < x0 ? x0 : x1 > target_width ? target_width : x1;
    y1 = y1 < y0 ? y0 : y1 > target_height ? target_height : y1;
    out[0] = x0, out[1] = y0, out[2] = x1 - x0, out[3] = y1 - y0;
}

static void send_view(void) {
    const float sx = (float)target_width / 640.0f, sy = (float)target_height / 480.0f;
    const u32 a = batch.scissor[0], b = batch.scissor[1];
    s32 box[4];
    const s32 x0 = (s32)lroundf(batch.view[0] * sx), y0 = (s32)lroundf(batch.view[1] * sy);
    glViewport(x0, y0, (GLsizei)lroundf((batch.view[0] + batch.view[2]) * sx) - x0, (GLsizei)lroundf((batch.view[1] + batch.view[3]) * sy) - y0);
    glDepthRangef(batch.view[4], batch.view[5]);
    if (a >> 31) {
        glScissor((GLint)(a & 0xFFFF), (GLint)b, (GLsizei)batch.scissor[2], (GLsizei)batch.scissor[3]);
        return;
    }
    scaled((float)BITS(a, 12, 11) - 342.0f, (float)BITS(a, 0, 11) - 342.0f, (float)BITS(b, 12, 11) - 341.0f,
           (float)BITS(b, 0, 11) - 341.0f, box);
    glScissor(box[0], box[1], box[2], box[3]);
}

static void attributes(u32 wanted) {
    u32 i;
    for (i = 0; i < A_COUNT; i++) {
        if (((wanted ^ enabled_attributes) >> i) & 1) {
            if ((wanted >> i) & 1) {
                glEnableVertexAttribArray(i);
            } else {
                glDisableVertexAttribArray(i);
            }
        }
    }
    enabled_attributes = wanted;
}

/* Draws with no see-through pixel. The game blends nearly everything by its alpha and drops the pixels
 * without any, solid scenery too. The Vita's GPU finds out what is hidden before it colours a pixel, but only
 * for draws that neither blend nor drop: every layer of a solid wall behind another was coloured in full
 * (session 24's dungeon waited 18 ms a frame for that). Where the texels and the colours leave an alpha of 1
 * everywhere, blending by it and testing it change nothing, and are left out. env GXR_NO_SOLID=1 keeps them. */
static int solid, vertex_alpha = 1; /* the next draw; whether its own colours all have their alpha */
enum { FULL = 254 }; /* the game's scenery often has 254, and shows 1 part in 255 of what is behind */
static int blends_by_alpha(void) {
    const u32 mode = gx.bp[0x41], source = BITS(mode, 8, 3), target = BITS(mode, 5, 3);
    return (mode & 0x801) == 1 && (source == 4 || source == 1) && (target == 5 || target == 0);
}
static int state_worth(void) {
    static int off = -1;
    if (off < 0) {
        off = getenv("GXR_NO_SOLID") != NULL;
    }
    return !off && (blends_by_alpha() || (gx.bp[0x41] & 0x803) == 0) && shader_test_passes_full(gx.bp[0xF3]);
}

/* What a state came to, by its signature (gx_signature). */
typedef struct {
    u32 signature[2];
    int known, worth;          /* worth looking whether a draw is solid */
    u32 reads;                 /* shader_alpha_reads */
    u32 asked, full, want;     /* the opaque maps and vertex_alpha last asked about, and the answers */
    gl_program *program[2];    /* solid: 1 */
} known_state;
static known_state states[256];
static known_state *state_of_draw(void) {
    known_state *s = &states[gx_signature[0] >> 24];
    if (!s->known || s->signature[0] != gx_signature[0] || s->signature[1] != gx_signature[1]) {
        s->signature[0] = gx_signature[0], s->signature[1] = gx_signature[1];
        s->known = 1;
        s->worth = state_worth();
        s->reads = s->worth ? shader_alpha_reads() : 0;
        s->asked = ~0u;
        s->program[0] = s->program[1] = NULL;
    }
    return s;
}
static gl_program *program_of_draw(known_state *s, int solid) {
    if (s->program[solid] == NULL) {
        shader_key key;
        shader_key_from_state(&key);
        if (solid) {
            key.alpha_test = 0x3F0000; /* always passed */
        }
        s->program[solid] = shader_get(&key);
        bound_program = 0; /* building one binds it */
        if (solid && s->program[1]->program == 0) { /* no compiler, and not brought: the other draws the same */
            s->program[1] = program_of_draw(s, 0);
        }
    }
    return s->program[solid];
}

static int solid_now(known_state *s) {
    u32 reads, map, opaque = 0;
    if (!s->worth) {
        return 0;
    }
    for (reads = s->reads & 255, map = 0; reads != 0; reads >>= 1, map++) {
        if (reads & 1) {
            const gl_texture *t = texture_get(map);
            opaque |= (u32)(!t->is_copy && t->opaque) << map;
        }
    }
    opaque |= (u32)vertex_alpha << 8;
    if (s->asked != opaque) {
        s->asked = opaque;
        s->full = (u32)shader_alpha_full(opaque & 255, vertex_alpha);
        s->want = s->full ? 0 : shader_alpha_wants(opaque & 255, vertex_alpha);
    }
    return (int)s->full;
}
#ifdef GXR_CHECK /* what is remembered is what would be worked out */
static void check_state(const known_state *s, const gl_program *program) {
    shader_key key;
    shader_key_from_state(&key);
    if (solid) {
        key.alpha_test = 0x3F0000;
    }
    if (shader_get(&key) != program || s->worth != state_worth() || (s->worth && (s->reads != shader_alpha_reads() ||
        (int)s->full != shader_alpha_full(s->asked & 255, vertex_alpha)))) {
        fprintf(stderr, "GXR_CHECK: a state remembered is not the one here\n");
        abort();
    }
}
#else
#define check_state(s, program) ((void)0)
#endif

/* Whether the next draw's state asks about its colours' alpha at all: 0 leaves them unread. */
static int colours_matter(void) { return (state_of_draw()->reads & 0x100) != 0; }
static void set_vertex_alpha(int full) {
    if (vertex_alpha != full) {
        vertex_alpha = full;
        gx_dirty |= D_RASTER;
    }
}

/* Two layers in one. The game paints scenery with a pattern over its texture (the ruins of session 39) as two
 * draws of the same triangles: the texture, then the pattern blended over it. Each cost the GPU all of its pixels
 * and the reader a batch. Where the first is solid, both come out the same drawn once: the program works
 * out the two colours and blends them, and the draw is solid. So a batch that may be the layer under the next is
 * not sent but left before it in the same buffers, until the next is whole and can be compared. env
 * GXR_NO_LAYERS=1 sends each. */
/* Whether the draw of state next may be a layer over the batch held. */
static int may_be_layer(void) {
    static int off = -1;
    const shader_key *a = &batch.program->key;
    if (off < 0) {
        off = getenv("GXR_NO_LAYERS") != NULL;
    }
    if (off || under.indices != 0 || index_count == 0 || line_mode != 0 || (batch.raster[1] & 0x803) != 0 || a->alpha_test != 0x3F0000 ||
        a->layered || (next.raster[1] & 0x807) != 1 || BITS(next.raster[1], 8, 3) != 4 || BITS(next.raster[1], 5, 3) != 5 ||
        (next.raster[1] & 0x18) != (batch.raster[1] & 0x18) || next.raster[3] != 0 || batch.raster[3] != 0 ||
        next.raster[0] != batch.raster[0] || next.raster[2] != batch.raster[2] || (batch.raster[0] & 0x1F) != 0x17) {
        return 0;
    }
    if (next.program->under != batch.program) {
        shader_key same = next.program->key;
        same.alpha_test = 0x3F0000;
        next.program->under = batch.program;
        next.program->under_fits = memcmp(&same, a, sizeof(same)) == 0;
    }
    if (!next.program->under_fits || a->ind_stages != 0 || a->lod_bias != 0 || a->texgens > 4 || (batch.program->maps & 0xF0) != 0 ||
        (batch.program->coords & 0xF0) != 0 || batch.program->coords == 0) {
        return 0;
    }
    memcpy(&under.state, &batch, offsetof(effective, u));
    under.vertices = vertex_count;
    under.indices = index_count;
    return 1;
}

/* Works out what the next draw uses, and sends the batch held if that differs from its. */
static void settle(void) {
    const int first = !batch_valid;
    u32 dirty = gx_dirty, why = 0, differ = 0, i;
    int textures = (dirty & D_TEXTURE) || memory_seen != gxr_memory_changed;
    if (first) {
        dirty = ~0u;
        textures = 1;
    }
    if (dirty & D_TEXTURE) {
        dirty |= D_SIZE; /* the textures' sizes and detail biases */
    }
    if (textures || (dirty & (D_KEY | D_UNIFORM | D_RASTER))) {
        known_state *s = state_of_draw();
        const int now = solid_now(s);
        const gl_program *before = next.program;
        if (now != solid) {
            solid = now;
            dirty |= D_RASTER;
        }
        next.program = program_of_draw(s, solid);
        next.want = s->worth && !solid ? s->want : 0;
        check_state(s, next.program);
        if (next.program != before) {
            textures = 1;
            if (before == NULL || next.program->uses != before->uses) {
                dirty |= D_UNIFORMS;
            }
        }
        why |= next.program != batch.program;
    }
    if (dirty & D_UNIFORMS) {
        const u32 looked = uniforms_of(dirty);
        gather_uniforms(dirty);
        for (i = 0; i < U_COUNT; i++) {
            if ((looked >> i & 1) && next.program->uniform[i] >= 0 &&
                memcmp(next.u[u_at[i]], batch.u[u_at[i]], (size_t)uniform_size(next.program, i) * 16) != 0) {
                why |= i == U_PM || i == U_NM ? 4 : 2;
                differ |= 1u << i;
            }
        }
    }
    if (textures) {
        for (i = 0; i < 8; i++) {
            const int used = next.program->maps >> i & 1;
            next.textures[i] = used ? texture_get(i) : NULL;
            next.modes[i] = used ? (u8)texture_mode(i) : 0;
        }
        if (memcmp(next.textures, batch.textures, sizeof(next.textures)) != 0 ||
            memcmp(next.modes, batch.modes, sizeof(next.modes)) != 0) {
            why |= 8;
        }
    }
    if (dirty & D_RASTER) {
        const u32 z = gx.bp[0x40], mode = gx.bp[0x41];
        next.raster[0] = (z & 1) ? z & 0x1F : 0; /* without the test nothing is written either */
        next.raster[1] = (mode & 0x800) ? mode & 0x818 : (mode & 1) ? mode & 0x7F9 : (mode & 2) ? mode & 0xF01A : mode & 0x18;
        if (solid && (mode & 1)) {
            next.raster[1] = mode & 0x18; /* one of itself and none of what is there */
        }
        next.raster[2] = BITS(gx.bp[0], 14, 2) != 0; /* which side is the indices' order */
        next.raster[3] = (u32)has_alpha();
        if (has_alpha() && BITS(gx.bp[0x42], 8, 1) && BITS(mode, 4, 1)) {
            gx_unsupported("constant alpha written to the frame buffer", gx.bp[0x42]);
        }
        if (memcmp(next.raster, batch.raster, sizeof(next.raster)) != 0) {
            why |= 16;
        }
    }
    if (dirty & D_VIEW) {
        memcpy(next.view, gx.vp, sizeof(next.view));
        next.scissor[0] = gx.bp[0x20];
        next.scissor[1] = gx.bp[0x21];
        next.scissor[2] = next.scissor[3] = 0;
        if (gx.scissor_in_pixels) {
            memcpy(next.scissor, gx.scissor_box, sizeof(next.scissor));
            next.scissor[0] |= 1u << 31;
        }
        if (memcmp(next.view, batch.view, sizeof(next.view)) != 0 ||
            memcmp(next.scissor, batch.scissor, sizeof(next.scissor)) != 0) {
            why |= 32;
        }
    }
    memory_seen = gxr_memory_changed;
    if (why != 0 || first) {
        if (index_count != 0) {
            gxr_breaks.by[why & 63]++;
        }
        if (first || differ != 0 || (why & ~25u) != 0 || !may_be_layer()) {
            draw_flush();
        }
        memcpy(&batch, &next, offsetof(effective, u));
        for (i = 0; differ >> i != 0; i++) { /* the rest are as the last batch's, or not read */
            if (differ >> i & 1) {
                memcpy(batch.u[u_at[i]], next.u[u_at[i]], (size_t)uniform_size(next.program, i) * 16);
                uniform_version[i]++;
            }
        }
        batch_valid = 1;
    } else if (next.want != batch.want) {
        batch.want = 0; /* its draws ask for different things: none is looked into */
    }
    gx_dirty = 0;
}

#ifdef __vita__
/* vitaGL would allocate and free GPU memory for every glBufferData, so each frame fills buffers
 * made at the start: a run of small ones for vertices (Vita3K copies a buffer from its beginning
 * for every draw), one for indices. A set comes round again after three more pictures have been
 * shown; vitaGL itself takes the GPU to be done with memory after four frames. */
enum { RING = 4, RING_CHUNKS = 32, RING_VERTICES = 64 * 1024, RING_INDICES = 256 * 1024 };
static struct {
    unsigned vertices[RING_CHUNKS], indices;
    u8 *vertex_data[RING_CHUNKS], *index_data;
    u32 chunk, vertex_at, index_at, shown;
} ring[RING], *pair = &ring[0];

static void ring_init(void) {
    int i, j;
    for (i = 0; i < RING; i++) {
        glGenBuffers(RING_CHUNKS, ring[i].vertices);
        for (j = 0; j < RING_CHUNKS; j++) {
            glBindBuffer(GL_ARRAY_BUFFER, ring[i].vertices[j]);
            glBufferData(GL_ARRAY_BUFFER, RING_VERTICES, NULL, GL_DYNAMIC_DRAW);
            ring[i].vertex_data[j] = glMapBuffer(GL_ARRAY_BUFFER, GL_WRITE_ONLY);
        }
        glGenBuffers(1, &ring[i].indices);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ring[i].indices);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, RING_INDICES, NULL, GL_DYNAMIC_DRAW);
        ring[i].index_data = glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, GL_WRITE_ONLY);
    }
}

static void ring_next(void) {
    pair->shown = pictures_shown;
    pair = pair == &ring[RING - 1] ? &ring[0] : pair + 1;
    if (pair->index_at != 0 && pictures_shown - pair->shown < RING - 1) {
        glFinish(); /* frames played without being shown */
    }
    pair->chunk = pair->vertex_at = pair->index_at = 0;
}
#endif

/* Puts the batch's vertices and indices where the GPU reads them, and binds the buffers.
 * Returns where the indices start in theirs. */
static int in_ring; /* whether the last vertices went into the Vita's ring of buffers */
static u32 send_vertices(const float *vertices, u32 stride) {
    const u32 vertex_bytes = vertex_count * stride, index_bytes = index_count * 2;
#ifdef __vita__
    /* The batch's place goes into its indices and not into the attributes' offsets: vitaGL hands
     * those to the GPU in 16 bits, and makes a new vertex program for each set of them. */
    u32 base = (pair->vertex_at + stride - 1) / stride;
    if (base * stride + vertex_bytes > RING_VERTICES && pair->chunk + 1 < RING_CHUNKS) {
        pair->chunk++;
        pair->vertex_at = base = 0;
    }
    if (pair->vertex_data[pair->chunk] != NULL && pair->index_data != NULL &&
        base * stride + vertex_bytes <= RING_VERTICES && pair->index_at + index_bytes <= RING_INDICES) {
        const u32 index_at = pair->index_at;
        u16 *out = (u16 *)(void *)(pair->index_data + index_at);
        u32 i;
        memcpy(pair->vertex_data[pair->chunk] + base * stride, vertices, vertex_bytes);
        i = 0;
#if defined(__ARM_NEON) /* the buffer is not cached: few wide writes */
        for (; i + 8 <= index_count; i += 8) {
            vst1q_u16(out + i, vaddq_u16(vld1q_u16(indices + i), vdupq_n_u16((u16)base)));
        }
#endif
        for (; i < index_count; i++) {
            out[i] = (u16)(indices[i] + base);
        }
        pair->vertex_at = base * stride + vertex_bytes;
        pair->index_at += (index_bytes + 15) & ~15u;
        glBindBuffer(GL_ARRAY_BUFFER, pair->vertices[pair->chunk]);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pair->indices);
        in_ring = 1;
        return index_at;
    }
    in_ring = 0;
#endif
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vertex_bytes, vertices, GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)index_bytes, indices, GL_STREAM_DRAW);
    return 0;
}

static void flush_batch(const float *from);

/* The batch held and the one under it as one: 0 when their triangles are not the same. */
static int flush_layers(void) {
    gl_program *p = batch.program;
    const u32 stride = p->out_stride, count = under.vertices, corners = under.indices;
    u32 plain = stride, i, v, more;
    float *out;
    const float *a = vertices, *b = vertices + (size_t)count * stride;
    if (vertex_count != count * 2 || index_count != corners * 2) {
        return 0;
    }
    for (i = 0; i < 4; i++) { /* the texture coordinates come last in a vertex */
        if (p->out_at[A_TEX0 + i] >= 0 && (u32)p->out_at[A_TEX0 + i] < plain) {
            plain = (u32)p->out_at[A_TEX0 + i];
        }
    }
    more = stride - plain;
    if (count * (stride + more) > LAYERED_FLOATS) {
        return 0;
    }
    i = 0;
#if defined(__ARM_NEON)
    {
        const uint16x8_t step = vdupq_n_u16((u16)count);
        uint16x8_t other = vdupq_n_u16(0);
        uint32x2_t any;
        for (; i + 8 <= corners; i += 8) {
            other = vorrq_u16(other, veorq_u16(vld1q_u16(indices + corners + i), vaddq_u16(vld1q_u16(indices + i), step)));
        }
        any = vreinterpret_u32_u16(vorr_u16(vget_low_u16(other), vget_high_u16(other)));
        if ((vget_lane_u32(any, 0) | vget_lane_u32(any, 1)) != 0) {
            return 0;
        }
    }
#endif
    for (; i < corners; i++) {
        if (indices[corners + i] != indices[i] + count) {
            return 0;
        }
    }
    out = layered;
    v = 0;
#if defined(__ARM_NEON)
    if (plain == 4 && more == 2) { /* a position, a colour and one texture coordinate: most scenery */
        uint32x4_t other = vdupq_n_u32(0);
        uint32x2_t any;
        for (; v < count; v++, a += 6, b += 6, out += 8) {
            const uint32x4_t x = vld1q_u32((const u32 *)(const void *)a), y = vld1q_u32((const u32 *)(const void *)b);
            __builtin_prefetch(a + 24);
            __builtin_prefetch(b + 24);
            other = vorrq_u32(other, veorq_u32(x, y));
            vst1q_u32((u32 *)(void *)out, x);
            vst1q_f32(out + 4, vcombine_f32(vld1_f32(a + 4), vld1_f32(b + 4)));
        }
        any = vorr_u32(vget_low_u32(other), vget_high_u32(other));
        if ((vget_lane_u32(any, 0) | vget_lane_u32(any, 1)) != 0) {
            return 0;
        }
    }
#endif
    for (; v < count; v++, a += stride, b += stride, out += stride + more) {
        const u32 *x = (const u32 *)(const void *)a, *y = (const u32 *)(const void *)b;
        u32 *z = (u32 *)(void *)out, other = 0;
        for (i = 0; i < plain; i++) {
            other |= x[i] ^ y[i];
            z[i] = x[i];
        }
        if (other != 0) {
            return 0;
        }
        for (; i < stride; i++) {
            z[i] = x[i];
            z[i + more] = y[i];
        }
    }
    if (p->layers == NULL) {
        shader_key key = p->key;
        key.layered = 1;
        p->layers = shader_get(&key);
        bound_program = 0;
    }
    if (p->layers->program == 0) { /* no compiler, and not brought: drawn as two */
        return 0;
    }
    batch.program = p->layers;
    if (batch.program->out_stride != stride + more) {
        gx_unsupported("a layered program's vertices", batch.program->out_stride);
        batch.program = p;
        return 0;
    }
    for (i = 0; i < 4; i++) {
        batch.textures[i + 4] = batch.textures[i];
        batch.modes[i + 4] = batch.modes[i];
        batch.textures[i] = under.state.textures[i];
        batch.modes[i] = under.state.modes[i];
    }
    memcpy(batch.raster, under.state.raster, sizeof(batch.raster));
    under.indices = 0;
    vertex_count = count;
    index_count = corners;
    gxr_counts.layered++;
    flush_batch(layered);
    gx_dirty |= D_KEY; /* the batch's state is no draw's: settle again */
    return 1;
}

void draw_flush(void) {
    if (under.indices != 0 && !flush_layers()) {
        const u32 count = under.vertices, corners = under.indices, rest = vertex_count - count, more = index_count - corners;
        effective *over = &under.state;
        const gl_program *p = batch.program;
        const size_t header = offsetof(effective, u);
        u8 kept[offsetof(effective, u)];
        u32 i;
        memcpy(kept, &batch, header);
        memcpy(&batch, over, header);
        vertex_count = count;
        index_count = corners;
        under.indices = 0;
        flush_batch(vertices);
        memcpy(&batch, kept, header);
        memmove(vertices, vertices + (size_t)count * p->out_stride, (size_t)rest * p->out_stride * 4);
        for (i = 0; i < more; i++) {
            indices[i] = (u16)(indices[corners + i] - count);
        }
        vertex_count = rest;
        index_count = more;
    }
    flush_batch(vertices);
}

/* Whether the texels under every triangle of the batch are full in the channel its alpha comes from. */
static int want_holds(const gl_program *p, const float *from) {
    const u32 map = batch.want & 7, coord = batch.want >> 4 & 7, reg = p->key.texgen[coord], row = BITS(reg, 7, 5), stride = p->out_stride;
    const texture_holes *h;
    const float *at;
    u32 i;
    if (coord >= p->key.texgens || BITS(reg, 4, 3) != 0 || BITS(reg, 1, 1) || row < 5 || row > 12 || p->out_at[A_TEX0 + row - 5] < 0 ||
        !(p->key.tex_identity >> coord & 1) || !(p->key.post_identity >> coord & 1) || (p->key.post_normal >> coord & 1) || line_mode != 0 ||
        (h = texture_channel(batch.textures[map], batch.want >> 8 & 3)) == NULL) {
        return 0;
    }
    at = from + p->out_at[A_TEX0 + row - 5];
    for (i = 0; i + 2 < index_count; i += 3) {
        const float *a = at + indices[i] * stride, *b = at + indices[i + 1] * stride, *c = at + indices[i + 2] * stride;
        const float w = (float)h->width, t = (float)h->height;
        const float u0 = fminf(a[0], fminf(b[0], c[0])), u1 = fmaxf(a[0], fmaxf(b[0], c[0]));
        const float v0 = fminf(a[1], fminf(b[1], c[1])), v1 = fmaxf(a[1], fmaxf(b[1], c[1]));
        u32 x0, x1, y0, y1;
        if (!(u0 >= 0.0f && v0 >= 0.0f && u1 <= 1.0f && v1 <= 1.0f)) {
            return 0;
        }
        x0 = (u32)fmaxf(u0 * w - 0.5f, 0.0f), x1 = (u32)fminf(u1 * w + 1.5f, w); /* the texels a sample may mix */
        y0 = (u32)fmaxf(v0 * t - 0.5f, 0.0f), y1 = (u32)fminf(v1 * t + 1.5f, t);
#define HOLES(x, y) h->sum[(y) * (h->width + 1) + (x)]
        if (HOLES(x1, y1) - HOLES(x0, y1) - HOLES(x1, y0) + HOLES(x0, y0) != 0) {
            if (texture_listing()) {
                fprintf(stderr, "holes: triangle %u of %u, %u,%u to %u,%u has %u of %u\n", i / 3, index_count / 3, x0, y0, x1, y1,
                        HOLES(x1, y1) - HOLES(x0, y1) - HOLES(x1, y0) + HOLES(x0, y0), HOLES(h->width, h->height));
            }
            return 0;
        }
#undef HOLES
    }
    return 1;
}

static void send_batch(const float *from);
static void flush_batch(const float *from) {
    gl_program *p = batch.program;
    if (index_count != 0 && batch.want != 0 && (p->solid == NULL || p->solid->program != 0) && want_holds(p, from)) {
        const u32 raster = batch.raster[1];
        if (p->solid == NULL) {
            shader_key key = p->key;
            key.alpha_test = 0x3F0000;
            p->solid = shader_get(&key);
            bound_program = 0;
            if (p->solid->program == 0) {
                send_batch(from);
                return;
            }
        }
        batch.program = p->solid;
        batch.raster[1] = raster & 1 ? raster & 0x18 : raster;
        gxr_counts.found_solid++;
        send_batch(from);
        batch.program = p;
        batch.raster[1] = raster;
        return;
    }
    send_batch(from);
}

static void send_through_gl(const gl_program *p, u32 index_at) {
    u32 i, wanted = 0;
    for (i = 0; i < A_COUNT; i++) {
        if (p->out_at[i] >= 0) {
            const void *offset = (const void *)(uintptr_t)(p->out_at[i] * 4);
            const GLsizei stride = (GLsizei)p->out_stride * 4;
            wanted |= 1u << i;
            if (i == A_CLR0 || i == A_CLR1) {
                glVertexAttribPointer(i, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, offset);
            } else if (i == A_MTX) {
                glVertexAttribPointer(i, 4, GL_UNSIGNED_BYTE, GL_FALSE, stride, offset);
            } else {
                glVertexAttribPointer(i, i < A_TEX0 ? 3 : 2, GL_FLOAT, GL_FALSE, stride, offset);
            }
        }
    }
    attributes(wanted);
    glDrawElements(line_mode != 0 ? line_mode : GL_TRIANGLES, (GLsizei)index_count, GL_UNSIGNED_SHORT,
                   (const void *)(uintptr_t)index_at);
}

#ifdef __vita__
/* A batch that differs from the one before it in nothing but its textures goes to the GPU by itself: its textures and
 * its triangles, past vitaGL, whose draw call sets everything again. Along the rail out of the Valuan fortress 700
 * batches a frame are mostly that. The GPU keeps the rest from the draw before (programs, uniforms, vertex streams),
 * and vitaGL sets all of it in its next draw. A texture's first draw in a picture goes through vitaGL, which takes
 * the note there that keeps its memory until the GPU is done with it. env VITA_NO_QUICK=1 sends all through vitaGL. */
#include <psp2/gxm.h>
extern SceGxmContext *gxm_context; /* vitaGL's */
extern SceGxmTexture *vglGetGxmTexture(GLenum target);
extern int __real_sceGxmSetFragmentTexture(SceGxmContext *context, unsigned int index, const SceGxmTexture *texture);
static const SceGxmTexture *fragment_textures[16]; /* what vitaGL's last draw set, by the GPU's number */
int __wrap_sceGxmSetFragmentTexture(SceGxmContext *context, unsigned int index, const SceGxmTexture *texture) {
    if (index < 16) {
        fragment_textures[index] = texture;
    }
    return __real_sceGxmSetFragmentTexture(context, index, texture);
}

static const SceGxmTexture *texture_of_unit(u32 unit) {
    glActiveTexture(GL_TEXTURE0 + unit);
    return vglGetGxmTexture(GL_TEXTURE_2D);
}

/* After a draw of p's through vitaGL: which of the GPU's numbers each map has, seen by its texture. */
static void find_samplers(gl_program *p) {
    u32 i, k, found;
    for (i = 0; i < 8; i++) {
        if ((p->maps >> i & 1) && p->sampler[i] == 0) {
            const SceGxmTexture *t = texture_of_unit(i);
            for (k = found = 0; k < 16; k++) {
                if (fragment_textures[k] == t) {
                    p->sampler[i] = (s8)(k + 1);
                    found++;
                }
            }
            if (found != 1) { /* two maps with the same texture this time: another draw may tell */
                p->sampler[i] = 0;
            }
        }
    }
}

static int samplers_known(const gl_program *p) {
    u32 i;
    for (i = 0; i < 8; i++) {
        if ((p->maps >> i & 1) && p->sampler[i] == 0) {
            return 0;
        }
    }
    return 1;
}

static u32 quick_chunk; /* the vertices' buffer of the draw before, plus 1 */

static int send_quickly(gl_program *p, u32 index_at) {
    static int off = -1;
    const u32 now = pictures_shown + 1;
    u32 i;
    if (off < 0) {
        off = getenv("VITA_NO_QUICK") != NULL;
    }
    if (off || line_mode != 0 || quick_chunk != pair->chunk + 1 || !samplers_known(p)) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if ((p->maps >> i & 1) && (batch.textures[i]->is_copy || batch.textures[i]->drawn != now)) {
            return 0;
        }
    }
    for (i = 0; i < 8; i++) {
        if (p->maps >> i & 1) {
            __real_sceGxmSetFragmentTexture(gxm_context, (unsigned)p->sampler[i] - 1, texture_of_unit(i));
        }
    }
    sceGxmDraw(gxm_context, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16, pair->index_data + index_at, index_count);
    gxr_counts.quick++;
    return 1;
}
#endif

static void send_batch(const float *from) {
    gl_program *p = batch.program;
    int changed = 0; /* anything but textures, vertices and indices since the draw before */
    const u64 start = gxr_clock != NULL ? gxr_clock() : 0;
    u32 i, index_at;
    if (index_count == 0 || p->program == 0) { /* no program: shader_build */
        vertex_count = index_count = 0;
        return;
    }
    if (bound_program != p->program) {
        glUseProgram(p->program);
        bound_program = p->program;
        gxr_counts.programs++;
        changed = 1;
    }
    for (i = 0; i < U_COUNT; i++) {
        const u32 count = uniform_size(p, i);
        const float *values = batch.u[u_at[i]];
        if (p->uniform[i] < 0 || (p->sent[i] && p->version[i] == uniform_version[i])) {
            continue;
        }
        p->version[i] = uniform_version[i];
        if (!p->sent[i] || memcmp(p->shadow[i], values, count * 16) != 0) {
            memcpy(p->shadow[i], values, count * 16);
            p->sent[i] = 1;
            glUniform4fv(p->uniform[i], (GLsizei)count, values);
            gxr_counts.uniforms++;
            changed = 1;
        }
    }
    if (!raster_known || line_mode != line_mode_sent || memcmp(raster_sent, batch.raster, sizeof(raster_sent)) != 0) {
        send_raster();
        memcpy(raster_sent, batch.raster, sizeof(raster_sent));
        line_mode_sent = line_mode;
        raster_known = 1;
        gxr_counts.rasters++;
        changed = 1;
    }
    if (!view_known || memcmp(view_sent, batch.view, sizeof(view_sent)) != 0 ||
        memcmp(scissor_sent, batch.scissor, sizeof(scissor_sent)) != 0) {
        send_view();
        memcpy(view_sent, batch.view, sizeof(view_sent));
        memcpy(scissor_sent, batch.scissor, sizeof(scissor_sent));
        view_known = 1;
        changed = 1;
    }
    for (i = 0; i < 8; i++) {
        if ((p->maps >> i) & 1) {
            texture_bind(i, batch.textures[i], batch.modes[i]);
        }
    }
    if (texture_listing()) {
        fprintf(stderr, "batch: %u indices, program %u, z %x blend %x, %u stages", (unsigned)index_count, p->program, (unsigned)batch.raster[0],
                (unsigned)batch.raster[1], (unsigned)p->key.stages);
        for (i = 0; i < 8; i++) {
            if ((p->maps >> i) & 1) {
                texture_list(batch.textures[i], batch.modes[i]);
            }
        }
        fprintf(stderr, "\n");
    }
    index_at = send_vertices(from, p->out_stride * 4);
#ifdef __vita__
    if (changed || !in_ring || !send_quickly(p, index_at)) {
        const int known = samplers_known(p);
        if (!known) {
            memset(fragment_textures, 0, sizeof(fragment_textures));
        }
        send_through_gl(p, index_at);
        quick_chunk = in_ring ? pair->chunk + 1 : 0;
        if (!known) {
            find_samplers(p);
        }
    }
    for (i = 0; i < 8; i++) {
        if (p->maps >> i & 1) {
            ((gl_texture *)(uintptr_t)batch.textures[i])->drawn = pictures_shown + 1;
        }
    }
#else
    (void)changed;
    send_through_gl(p, index_at);
#endif
    gxr_counts.batches++;
    gxr_counts.indices += index_count;
    vertex_count = index_count = 0;
    if (gxr_clock != NULL) {
        gxr_counts.gl_time += (u32)(gxr_clock() - start);
    }
}

/* Draws count vertices of the game's: decoded onto the batch held, or a new one. Returns the
 * bytes they took. */
/* --- draws wholly off screen (step 39 of the Mac's 12-17 speed climb, in gxr's own form) --- */

int gxr_cull_off_screen = 1;

/* Whether the box lo..hi of positions in a model's own space lies wholly beyond one side of the clip
 * volume. Its eight corners go through the matrices the program gets (gather_uniforms: the position
 * matrix at row cp 0x30, then the projection as GL takes it); a corner counts as beyond a plane only by
 * more than 2% of its w, as on the Mac, so rounding never leaves out a draw that would show a pixel. Every
 * vertex lies in the box, and a triangle whose corners are all beyond one plane draws nothing. */
int gxr_log_culls; /* VITA_CULL_LOG=FRAME (stream_vita.c): each draw left out on that frame, to stderr */
static int box_off_screen(const float lo[3], const float hi[3]) {
    const u32 at = gx.cp[0x30] & 63, row = at < 62 ? at : 0;
    float c[4][4];
    u32 beyond = 0x3F, k, j;
    for (j = 0; j < 4; j++) {
        c[0][j] = gx.proj[0][j];
        c[1][j] = -gx.proj[1][j];
        c[2][j] = 2.0f * gx.proj[2][j] + gx.proj[3][j];
        c[3][j] = gx.proj[3][j];
    }
    for (k = 0; k < 8 && beyond != 0; k++) {
        const float p[3] = {(k & 1) ? hi[0] : lo[0], (k & 2) ? hi[1] : lo[1], (k & 4) ? hi[2] : lo[2]};
        float v[4], q[4];
        u32 i, here = 0;
        for (i = 0; i < 3; i++) {
            const float *m = gx.mtx[row + i];
            v[i] = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
        }
        v[3] = 1.0f;
        for (i = 0; i < 4; i++) {
            q[i] = c[i][0] * v[0] + c[i][1] * v[1] + c[i][2] * v[2] + c[i][3];
        }
        {
            const float margin = 0.02f * (q[3] < 0.0f ? -q[3] : q[3]);
            for (i = 0; i < 3; i++) {
                here |= (q[3] - q[i] < -margin) << (i * 2);     /* beyond +1 */
                here |= (q[3] + q[i] < -margin) << (i * 2 + 1); /* beyond -1 */
            }
        }
        beyond &= here;
        if (gxr_log_culls) {
            fprintf(stderr, "  corner %u: view %.2f %.2f %.2f clip %.2f %.2f %.2f %.2f beyond %x\n", k, v[0], v[1], v[2], q[0], q[1], q[2], q[3], here);
        }
    }
    if (gxr_log_culls) {
        fprintf(stderr, "box %.2f %.2f %.2f - %.2f %.2f %.2f row %u persp %d: %s\n", lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], row, gx.persp, beyond ? "LEFT OUT" : "drawn");
    }
    return beyond != 0;
}

/* Whether all three are numbers, by their bits: this file is built with -ffast-math, which takes every float
 * for finite. A character's strips send every record from the lowest they use to the highest, and a record
 * none of them uses can hold anything: a NaN there left Vyse's torso out in a Valuan corridor (playthrough
 * session 30, frame 129,700), where the test then had no box. A finite stray only makes the box bigger. */
static int finite3(const float p[3]) {
    u32 bits[3];
    memcpy(bits, p, 12);
    return ((bits[0] & 0x7F800000u) != 0x7F800000u) & ((bits[1] & 0x7F800000u) != 0x7F800000u) & ((bits[2] & 0x7F800000u) != 0x7F800000u);
}

static void box_add(float lo[3], float hi[3], const float p[3]) {
    u32 i;
    for (i = 0; i < 3; i++) {
        lo[i] = p[i] < lo[i] ? p[i] : lo[i];
        hi[i] = p[i] > hi[i] ? p[i] : hi[i];
    }
}

/* Whether a draw of triangles, its vertices as the command has them, is wholly off screen. Only a draw
 * whose positions all take the one matrix (no matrix index of their own) is tested; the positions are
 * read as load_vertices would, into a box. */
static int draw_off_screen(const u8 *in, u32 count) {
    static float scratch[4096 * 3];
    float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
    const loader *l = NULL;
    column c;
    u32 offset = 0, v;
    int i;
    if (count > 4096) {
        return 0;
    }
    for (i = 0; i < loader_count; i++) {
        if (loaders[i].attribute == VA_PNMTXIDX) {
            return 0;
        }
        if (loaders[i].attribute == VA_POS) {
            l = &loaders[i];
            break;
        }
        offset += loaders[i].size;
    }
    if (l == NULL) {
        return 0;
    }
    c.in = in + offset;
    c.step = loader_stride;
    c.little = 0;
    if (l->mode > 1) {
        c.data = gx_array_data(0);
        c.stride = gx.cp[0xB0] & 0xFF;
        c.size = gx.arrays[0].size;
        c.little = gx.arrays[0].little;
        if (c.data == NULL) {
            return 0;
        }
    }
#if defined(__ARM_NEON)
    if (l->mode == 1 && l->type >= 4 && l->count == 3 && offset + 16 <= loader_stride && count != 0) { /* floats in the command itself */
        const u8 *p = c.in;
        float32x4_t low = vdupq_n_f32(1e30f), high = vdupq_n_f32(-1e30f), size = vdupq_n_f32(0.0f);
        float each[4];
        for (v = 0; v < count; v++, p += loader_stride) {
            const float32x4_t at = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(p)));
            low = vminq_f32(low, at);
            high = vmaxq_f32(high, at);
            size = vreinterpretq_f32_u32(vmaxq_u32(vreinterpretq_u32_f32(size), vandq_u32(vreinterpretq_u32_f32(at), vdupq_n_u32(0x7FFFFFFF))));
        }
        vst1q_f32(each, size); /* the largest exponent: an infinity or no number at all */
        if (!finite3(each)) {
            return 0;
        }
        vst1q_f32(each, low);
        memcpy(lo, each, 12);
        vst1q_f32(each, high);
        memcpy(hi, each, 12);
        return box_off_screen(lo, hi);
    }
#endif
    load_column(l, &c, count, scratch, 3);
    if (gxr_log_culls) {
        fprintf(stderr, "primitive: %u vertices, position mode %u\n", count, (unsigned)l->mode);
    }
    for (v = 0; v < count; v++) {
        if (!finite3(scratch + v * 3)) {
            return 0;
        }
        box_add(lo, hi, scratch + v * 3);
    }
    return box_off_screen(lo, hi);
}

/* Whether the first colour of every vertex has all of its alpha. */
static int colours_full(const u8 *in, u32 count) {
    u32 offset = 0, v, least = 255;
    int i;
    for (i = 0; i < loader_count; i++) {
        const loader *l = &loaders[i];
        if (l->attribute == VA_CLR0) {
            if (l->type <= 2) {
                return 1; /* a format without alpha */
            }
            if (l->mode != 1 || l->type != 5) {
                return 0; /* not looked into */
            }
            for (v = 0, in += offset + 3; v < count; v++, in += loader_stride) {
                least = *in < least ? *in : least;
            }
            return least >= FULL;
        }
        offset += l->size;
    }
    return 0; /* no colour: the program takes a clear black */
}

u32 gxr_draw_seen;
size_t draw_primitive(u32 command, u32 count, const u8 *data, size_t available, const u16 *given, u32 given_count) {
    const u32 kind = command & 0xF8;
    const u32 stride = draw_vertex_size(command & 7);
    const size_t length = (size_t)count * stride;
    const unsigned mode = kind == 0xA8 || kind == 0xB0 ? GL_LINES : kind == 0xB8 ? GL_POINTS : 0;
    u32 needed, i, base;
    u16 *out;
    if (length > available) {
        fprintf(stderr, "gxr: a draw of %u vertices runs past its data\n", count);
        return 0;
    }
    gxr_counts.draws++;
    if (count == 0) {
        return length;
    }
    if (BITS(gx.bp[0], 14, 2) == 3 && mode == 0) {
        return length; /* all culled */
    }
    if (mode == 0 && gxr_cull_off_screen && !gxr_draw_seen && draw_off_screen(data, count)) {
        gxr_counts.off_screen++;
        return length; /* left out before settle(): the state it set waits for the next draw */
    }
    if (colours_matter()) {
        set_vertex_alpha(colours_full(data, count));
    }
    needed = given != NULL ? given_count : count * 3;
    if (vertex_count + count > MAX_VERTICES || index_count + needed > MAX_INDICES || mode != line_mode) {
        draw_flush();
    }
    if (gxr_clock == NULL) {
        if (gx_dirty != 0 || memory_seen != gxr_memory_changed || !batch_valid) {
            settle();
        }
        line_mode = mode;
        if (!load_vertices(data, count)) {
            return length;
        }
    } else {
        const u64 start = gxr_clock();
        const u32 drawn = gxr_counts.gl_time;
        u64 settled;
        int loaded;
        if (gx_dirty != 0 || memory_seen != gxr_memory_changed || !batch_valid) {
            settle();
        }
        line_mode = mode;
        settled = gxr_clock();
        loaded = load_vertices(data, count);
        gxr_counts.settle_time += (u32)(settled - start) - (gxr_counts.gl_time - drawn);
        gxr_counts.vertex_time += (u32)(gxr_clock() - settled);
        if (!loaded) {
            return length;
        }
    }
    base = vertex_count;
    out = indices + index_count;
#define INDEX(i) (*out++ = (u16)(base + (i)))
    if (given != NULL) {
        for (i = 0; i < given_count; i++) {
            INDEX(given[i]);
        }
    } else if (kind == 0x80 || kind == 0x88) {
        for (i = 0; i + 3 < count; i += 4) {
            INDEX(i), INDEX(i + 1), INDEX(i + 2), INDEX(i + 2), INDEX(i + 3), INDEX(i);
        }
        if (i + 2 < count) {
            INDEX(i), INDEX(i + 1), INDEX(i + 2);
        }
    } else if (kind == 0x98) { /* turned round here when front faces are culled */
        const u32 turn = BITS(gx.bp[0], 14, 2) == 2;
        for (i = 2; i < count; i++) {
            const u32 odd = (i & 1) ^ turn;
            out[0] = (u16)(base + i - 2);
            out[1] = (u16)(base + i - 1 + odd);
            out[2] = (u16)(base + i - odd);
            out += 3;
        }
    } else if (kind == 0xA0) {
        for (i = 2; i < count; i++) {
            INDEX(0), INDEX(i - 1), INDEX(i);
        }
    } else if (kind == 0xB0) {
        for (i = 1; i < count; i++) {
            INDEX(i - 1), INDEX(i);
        }
    } else {
        for (i = 0; i < count; i++) {
            INDEX(i);
        }
    }
#undef INDEX
    if (mode == 0 && kind != 0x98 && BITS(gx.bp[0], 14, 2) == 2) { /* front faces culled: turn them round, as the state stays the same */
        u16 *t;
        for (t = indices + index_count; t + 2 < out; t += 3) {
            const u16 swap = t[1];
            t[1] = t[2];
            t[2] = swap;
        }
    }
    index_count = (u32)(out - indices);
    vertex_count += count;
    gxr_counts.vertices += count;
    return length;
}

/* What follows a GXR_STRIPS command's name, all in the machine's own order but the texture
 * coordinates: its size in bytes, the primitive's command byte, then in halves how many strips, the
 * halves of a strip's vertex, the first record and how many there are, and the vertices. Then the
 * strips (a count, negative when the triangles are turned round, and for each vertex its record,
 * its texture coordinates and what else the model keeps there) and the records: a position and a
 * normal, and in those of 28 bytes a colour or two texture coordinates of byte halves. */
typedef struct {
    u32 size, format, strips, step, records, vertices, record_size, seen; /* seen: tested already, and not off screen */
    s32 first;
    const u8 *stream, *record;
} strips_command;

static int read_strips(const u8 *p, size_t available, strips_command *c) {
    u16 head[6];
    if (available < 20) {
        return 0;
    }
    memcpy(&c->size, p + 3, 4);
    memcpy(head, p + 8, sizeof(head));
    c->format = p[7] & 7;
    c->strips = head[0], c->step = head[1], c->first = (s16)head[2], c->records = head[3], c->vertices = head[4], c->record_size = head[5] & 0x7FFF, c->seen = head[5] >> 15;
    c->stream = p + 20;
    c->record = p + c->size - (size_t)c->records * c->record_size;
    return c->size <= available;
}

size_t draw_strips(const u8 *command, size_t available) {
    strips_command c;
    const gl_program *p;
    const loader *t;
    const u8 *at;
    u32 strip, needed, turn, out_stride, coloured, bare, packed;
    float *out;
    u16 *index;
    u64 start = 0, settled = 0;
    u32 drawn = 0;
    if (!read_strips(command, available, &c)) {
        return 0;
    }
    gxr_counts.draws++;
    draw_vertex_size(c.format);
    if (BITS(gx.bp[0], 14, 2) == 3) {
        return c.size; /* all culled */
    }
    packed = c.record_size == 28 && loader_count == 5; /* the record's last word is two more texture coordinates */
    coloured = c.record_size == 28 && !packed;
    t = &loaders[2 + coloured];
    bare = loader_count == 2 && loader_stride == 24 && !coloured; /* no texture coordinates */
    if (loaders[1].attribute != VA_NRM ||
        (packed && (loader_stride != 36 || t[1].attribute != VA_TEX0 + 1 || t[1].type != 3 || t[2].attribute != VA_TEX0 + 2 || t[2].type != 3)) ||
        (!bare && (loader_count != 3 + (int)coloured + 2 * (int)packed || loader_stride != 28 + 4 * coloured + 8 * packed || t->attribute != VA_TEX0 ||
                   t->type != 3 || (coloured && (loaders[2].attribute != VA_CLR0 || loaders[2].type != 5))))) {
        gx_unsupported("strips in another layout", loader_stride);
        return c.size;
    }
    if (gxr_cull_off_screen && !c.seen && c.records != 0) { /* the records hold every position the strips use */
        float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
        u32 r, finite = 1;
        for (r = 0; r < c.records; r++) {
            float position[3];
            memcpy(position, c.record + (size_t)r * c.record_size, 12);
            finite &= finite3(position);
            box_add(lo, hi, position);
        }
        if (gxr_log_culls) {
            fprintf(stderr, "strips: %u records, format %x\n", c.records, (unsigned)c.format);
        }
        if (finite && box_off_screen(lo, hi)) {
            gxr_counts.off_screen++;
            return c.size;
        }
    }
    if (colours_matter()) { /* its records' too, though none may use some of them */
        u32 r, least = coloured ? 255 : 0;
        for (r = 0; coloured && r < c.records; r++) {
            const u32 alpha = c.record[(size_t)r * 28 + 24]; /* the word's low byte */
            least = alpha < least ? alpha : least;
        }
        set_vertex_alpha(least >= FULL);
    }
    needed = c.vertices * 3;
    if (vertex_count + c.vertices > MAX_VERTICES || index_count + needed > MAX_INDICES || line_mode != 0) {
        draw_flush();
    }
    if (gxr_clock != NULL) {
        start = gxr_clock();
        drawn = gxr_counts.gl_time;
    }
    if (gx_dirty != 0 || memory_seen != gxr_memory_changed || !batch_valid) {
        settle();
    }
    line_mode = 0;
    if (gxr_clock != NULL) {
        settled = gxr_clock();
        gxr_counts.settle_time += (u32)(settled - start) - (gxr_counts.gl_time - drawn);
    }
    p = batch.program;
    out_stride = p->out_stride;
    out = vertices + (size_t)vertex_count * out_stride;
    index = indices + index_count;
    turn = BITS(gx.bp[0], 14, 2) == 2;
    at = c.stream;
    for (strip = 0; strip < c.strips; strip++) {
        const int at_position = p->out_at[A_POS], at_normal = p->out_at[A_NRM], at_coordinate = bare ? -1 : p->out_at[A_TEX0],
                  at_colour = coloured ? p->out_at[A_CLR0] : -1, at_second = packed ? p->out_at[A_TEX0 + 1] : -1,
                  at_third = packed ? p->out_at[A_TEX0 + 2] : -1;
        const u32 base = vertex_count;
        s16 many;
        u32 count, turned, i;
        memcpy(&many, at, 2);
        at += 2;
        count = (u32)(many < 0 ? -many : many);
        turned = turn ^ (many < 0);
        for (i = 0; i < count; i++, at += c.step * 2, out += out_stride) {
            s16 number;
            const u8 *record;
            memcpy(&number, at, 2);
            record = c.record + (size_t)(number - c.first) * c.record_size;
            if (at_colour >= 0) {
                const u32 colour = word(record + 24, 0); /* red first, as the vertex takes it */
                memcpy(out + at_colour, &colour, 4);
            }
            if (packed) { /* strips_direct_normal_stream_uv_colour_28 */
                const u8 *b = record + 24;
                if (at_second >= 0) {
                    out[at_second] = (float)b[1] * t[1].scale, out[at_second + 1] = (float)b[2] * t[1].scale;
                }
                if (at_third >= 0) {
                    out[at_third] = (float)b[3] * t[2].scale, out[at_third + 1] = (float)b[0] * t[2].scale;
                }
            }
#if defined(__ARM_NEON)
            {
                const uint8x16_t whole = vld1q_u8(record); /* x y z nx */
                vst1_u8((u8 *)(out + at_position), vget_low_u8(whole));
                vst1q_lane_u32((u32 *)(void *)(out + at_position + 2), vreinterpretq_u32_u8(whole), 2);
                if (at_normal >= 0) {
                    vst1q_lane_u32((u32 *)(void *)(out + at_normal), vreinterpretq_u32_u8(whole), 3);
                    vst1_u8((u8 *)(out + at_normal + 1), vld1_u8(record + 16));
                }
                if (at_coordinate >= 0) {
                    u32 both;
                    int16x4_t halves;
                    memcpy(&both, at + 2, 4);
                    halves = vreinterpret_s16_u8(vrev16_u8(vreinterpret_u8_u32(vdup_n_u32(both))));
                    vst1_f32(out + at_coordinate, vmul_n_f32(vcvt_f32_s32(vget_low_s32(vmovl_s16(halves))), t->scale));
                }
            }
#else
            memcpy(out + at_position, record, 12);
            if (at_normal >= 0) {
                memcpy(out + at_normal, record + 12, 12);
            }
            if (at_coordinate >= 0) {
                out[at_coordinate] = half(at + 2, 0) * t->scale;
                out[at_coordinate + 1] = half(at + 4, 0) * t->scale;
            }
#endif
        }
        for (i = 2; i < count; i++) {
            const u32 odd = (i & 1) ^ turned;
            index[0] = (u16)(base + i - 2);
            index[1] = (u16)(base + i - 1 + odd);
            index[2] = (u16)(base + i - odd);
            index += 3;
        }
        vertex_count += count;
    }
    index_count = (u32)(index - indices);
    gxr_counts.vertices += c.vertices;
    if (gxr_clock != NULL) {
        gxr_counts.vertex_time += (u32)(gxr_clock() - settled);
    }
    return c.size;
}

/* --- frame-buffer copies --- */

/* A copy's colours in each format, from the sample c. Aurora's own rules
 * (lib/gfx/tex_copy_conv.cpp). */
static unsigned copy_program(u32 format, int opaque, int *where) {
    static struct {
        u32 format;
        int opaque, where;
        unsigned program;
    } made[16];
    static int count;
    const char *colour = NULL;
    char source[1024];
    int i;
    for (i = 0; i < count; i++) {
        if (made[i].format == format && made[i].opaque == opaque) {
            *where = made[i].where;
            return made[i].program;
        }
    }
    switch (format) {
    case 0x00: colour = "vec4(floor(i * 16.0) / 15.0)"; break;
    case 0x01: colour = "vec4(i)"; break;
    case 0x02: colour = "vec4(vec3(floor(i * 16.0) / 15.0), floor(c.a * 16.0) / 15.0)"; break;
    case 0x03: colour = "vec4(vec3(i), c.a)"; break;
    case 0x04: colour = "vec4(c.rgb, 1.0)"; break;
    case 0x05: case 0x06: colour = "c"; break;
    case 0x20: colour = "vec4(floor(c.r * 16.0) / 15.0)"; break;
    case 0x22: colour = "vec4(vec3(floor(c.r * 16.0) / 15.0), floor(c.a * 16.0) / 15.0)"; break;
    case 0x23: colour = "c.rrra"; break;
    case 0x27: colour = "c.aaaa"; break;
    case 0x28: colour = "c.rrrr"; break;
    case 0x29: colour = "c.gggg"; break;
    case 0x2A: colour = "c.bbbb"; break;
    case 0x2B: colour = "c.rrrg"; break;
    case 0x2C: colour = "c.gggb"; break;
    default: gx_unsupported("frame-buffer copy format", format); colour = "c"; break;
    }
    snprintf(source, sizeof(source),
             "#version 100\nprecision highp float;\nvarying vec2 uv;\nuniform sampler2D t0;\nvoid main() {\n"
             "  vec4 c = texture2D(t0, uv);\n%s  float i = dot(c.rgb, vec3(0.257, 0.504, 0.098)) + 16.0 / 255.0;\n"
             "  gl_FragColor = %s;\n}\n",
             opaque ? "  c.a = 1.0;\n" : "", colour);
    i = count < 16 ? count++ : 15;
    made[i].format = format;
    made[i].opaque = opaque;
    made[i].program = shader_build("#version 100\nprecision highp float;\nattribute vec3 a_pos;\nuniform vec4 u_from;\n"
                                   "varying vec2 uv;\nvoid main() {\n  uv = u_from.xy + a_pos.xy * u_from.zw;\n"
                                   "  gl_Position = vec4(a_pos.xy * 2.0 - 1.0, 0.0, 1.0);\n}\n",
                                   source);
    made[i].where = made[i].program != 0 ? glGetUniformLocation(made[i].program, "u_from") : -1;
    *where = made[i].where;
    return made[i].program;
}

/* Clears part of the picture as a copy or a frame's start does, honouring what may be
 * written. */
static void clear_box(const s32 box[4], int color, int alpha, int depth) {
    const u32 ra = gx.bp[0x4F], gb = gx.bp[0x50];
    const GLbitfield bits = (GLbitfield)((color || alpha ? GL_COLOR_BUFFER_BIT : 0) | (depth ? GL_DEPTH_BUFFER_BIT : 0));
    glScissor(box[0], box[1], box[2], box[3]);
    glColorMask((GLboolean)color, (GLboolean)color, (GLboolean)color, (GLboolean)alpha);
    glDepthMask((GLboolean)depth);
    glClearColor((float)(ra & 255) / 255.0f, (float)(gb >> 8 & 255) / 255.0f, (float)(gb & 255) / 255.0f,
                 (float)(ra >> 8 & 255) / 255.0f);
    glDepthRangef(0.0f, 1.0f);
    glClearDepthf((float)gx.bp[0x51] / 16777215.0f);
    if (bits != 0) {
        glClear(bits);
    }
    raster_known = view_known = 0;
}

/* The whole viewport from part of a texture. */
static void copy_quad(unsigned texture, unsigned program, int where, float x, float y, float w, float h) {
    static const float corners[12] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0};
    if (program == 0) {
        return;
    }
    glUseProgram(program);
    bound_program = 0;
    glUniform4f(where, x, y, w, h);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STREAM_DRAW);
    glVertexAttribPointer(A_POS, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    attributes(1u << A_POS);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void draw_copy(int clear) {
    const s32 *src = gx.copy_src;
    s32 box[4];
    gxr_counts.copies++;
    scaled((float)src[0], (float)src[1], (float)(src[0] + src[2]), (float)(src[1] + src[3]), box);
    if (box[2] > 0 && box[3] > 0 && gx.copy_width != 0 && gx.copy_height != 0) {
        const float sx = (float)target_width / 640.0f, sy = (float)target_height / 480.0f;
        u32 w = (u32)lroundf((float)gx.copy_width * sx);
        u32 h = (u32)lroundf((float)gx.copy_height * sy);
        /* The pixels go over one to one from the texture's first; a texture larger than them keeps the
         * rest (the battle intro's swirl copies 640x480 into 1024x512). src/sdk/gx_copy.cpp. */
        const u32 across = (u32)((src[0] + src[2] < 640 ? src[0] + src[2] : 640) - (src[0] > 0 ? src[0] : 0));
        const u32 down = (u32)((src[1] + src[3] < 480 ? src[1] + src[3] : 480) - (src[1] > 0 ? src[1] : 0));
        const int part = !gx.copy_mips && (gx.copy_format & 0x10) == 0 && (across < gx.copy_width || down < gx.copy_height);
        unsigned rest = 0;
        int where;
        const unsigned program = copy_program(gx.copy_format, !has_alpha(), &where);
        w = w != 0 ? w : 1, h = h != 0 ? h : 1;
        texture_copy_target(gx.copy_dest, w, h);
        if (part) {
            rest = texture_copy_rest(gx.copy_dest, gx.copy_format, gx.copy_width, gx.copy_height);
        }
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glViewport(0, 0, (GLsizei)w, (GLsizei)h);
        if (part) { /* cleared even when the rest is drawn over it: without that all of it came out black */
            glClearColor(0, 0, 0, 0);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        if (rest != 0) {
            int plain_where;
            const unsigned plain = copy_program(0x06, 0, &plain_where);
            copy_quad(rest, plain, plain_where, 0, 0, 1, 1);
        }
        if (part) {
            const u32 pw = (u32)lroundf((float)across * sx), ph = (u32)lroundf((float)down * sy);
            glViewport(0, 0, (GLsizei)(pw < w ? pw : w), (GLsizei)(ph < h ? ph : h));
        }
        copy_quad(picture, program, where, (float)box[0] / (float)target_width, (float)box[1] / (float)target_height,
                  (float)box[2] / (float)target_width, (float)box[3] / (float)target_height);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glEnable(GL_SCISSOR_TEST);
        texture_forget_bindings();
        raster_known = view_known = 0;
        gx_dirty |= D_TEXTURE; /* a texture may now be this copy */
    }
    if (clear) {
        const u32 mode = gx.bp[0x41];
        clear_box(box, (int)BITS(mode, 3, 1), BITS(mode, 4, 1) && has_alpha(), (int)BITS(gx.bp[0x40], 4, 1));
    }
}

void draw_clear_frame(void) {
    const s32 box[4] = {0, 0, target_width, target_height};
    draw_flush();
#ifdef __vita__
    ring_next();
#endif
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glEnable(GL_SCISSOR_TEST);
    clear_box(box, 1, 1, 1);
}

void draw_init(int width, int height) {
    target_width = width;
    target_height = height;
    vertices = malloc((size_t)MAX_VERTICES * 25 * sizeof(float));
    indices = malloc(MAX_INDICES * sizeof(u16));
    layered = malloc(LAYERED_FLOATS * sizeof(float));
    glGenTextures(1, &picture);
    glBindTexture(GL_TEXTURE_2D, picture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenRenderbuffers(1, &depth_buffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depth_buffer);
#ifdef GL_DEPTH_COMPONENT24
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
#else
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
#endif
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth_buffer);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "gxr: the frame buffer is not complete\n");
    }
#ifdef __vita__
    vglSetFramebufferStoreLoadMode(framebuffer, GL_TRUE, GL_TRUE); /* or depth is lost at each copy */
#endif
    glGenBuffers(1, &vertex_buffer);
    glGenBuffers(1, &index_buffer);
#ifdef __vita__
    ring_init();
#endif
    glEnable(GL_SCISSOR_TEST);
    texture_forget_bindings();
}

unsigned gxr_picture(void) { return picture; }

/* Draws the picture over a width x height part of the caller's frame buffer, its bottom left
 * corner at x, y. */
void gxr_show(int x, int y, int width, int height) {
    static const float corners[12] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0};
    int where;
    const unsigned program = copy_program(0x06, 1, &where);
    pictures_shown++;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUseProgram(program);
    bound_program = 0;
    glUniform4f(where, 0.0f, 1.0f, 1.0f, -1.0f);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (x > 0 || y > 0) { /* the bars beside a 4:3 picture: without this they kept whatever the screen last had there */
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glViewport(x, y, width, height);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, picture);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STREAM_DRAW);
    glVertexAttribPointer(A_POS, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    attributes(1u << A_POS);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    texture_forget_bindings();
    raster_known = view_known = 0;
}

void gxr_read(u8 *out) {
    draw_flush();
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
#ifndef __vita__ /* vitaGL has no setting for it, and packs tightly */
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
#endif
    glReadPixels(0, 0, target_width, target_height, GL_RGBA, GL_UNSIGNED_BYTE, out);
}
