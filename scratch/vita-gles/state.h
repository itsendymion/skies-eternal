/* gxr's state: the GameCube's graphics registers as the game wrote them. Fields are read out
 * of them when a draw needs them. */
#ifndef GXR_STATE_H
#define GXR_STATE_H
#include "gxr.h"

#define BITS(v, shift, count) (((v) >> (shift)) & ((1u << (count)) - 1u))

/* Vertex attributes, as GX numbers them. */
enum {
    VA_PNMTXIDX = 0, VA_TEX0MTXIDX = 1, VA_POS = 9, VA_NRM = 10, VA_CLR0 = 11, VA_CLR1 = 12, VA_TEX0 = 13,
    VA_COUNT = 21
};

typedef struct {
    u64 address;
    u32 size;
    u8 little;
    const u8 *data; /* as of gxr_memory_changed == seen */
    u32 seen;
} gx_array;

typedef struct {
    u64 address;
    u32 width, height, format, tlut;
    u32 id; /* with gxr_object_ids */
    u8 mips;
} gx_texture;

typedef struct {
    u64 address;
    u32 format, entries;
    u32 id;
} gx_tlut;

typedef struct {
    float color[4], cos_att[3], dist_att[3], pos[3], dir[3];
} gx_light;

typedef struct {
    u32 bp[256], cp[256], xf[0x60];
    u32 bp_mask;
    float mtx[64][4];  /* XF 0x000: position and texture matrices, by row */
    float nrm[32][3];  /* XF 0x400 */
    float post[64][4]; /* XF 0x500 */
    gx_light lights[8];
    float tev[4][4];   /* the TEV's registers: previous, 0, 1, 2 */
    float konst[4][4];
    float proj[4][4];  /* by row */
    int persp;
    float vp[6];       /* left, top, width, height, near, far, on the 640x480 screen */
    int scissor_in_pixels; /* the scissor is the next four, in the target's, until the game sets its own */
    u32 scissor_box[4];    /* left, top, width, height */
    gx_array arrays[16]; /* from VA_POS */
    gx_texture textures[8];
    gx_tlut tluts[20];
    s32 copy_src[4];
    u32 copy_width, copy_height, copy_format, copy_mips;
    u64 copy_dest;
} gx_state;

extern gx_state gx;

/* What has been written since the last draw. The next draw works out what it needs of it, and
 * joins the batch held if that comes to the same. */
enum {
    D_KEY = 1, D_RASTER = 4, D_TEXTURE = 8, D_VIEW = 16,
    /* the program's uniforms, by what they are worked out from: a model's matrices change with nearly
     * every draw, the lights and the rest seldom */
    D_UNIFORM = 2 /* what is not below */, D_MATRIX = 32, D_POST = 64, D_PROJECTION = 128, D_LIGHT = 256, D_SIZE = 512,
    D_UNIFORMS = D_UNIFORM | D_MATRIX | D_POST | D_PROJECTION | D_LIGHT | D_SIZE
};
extern u32 gx_dirty;
/* A hash of every register that decides the program and whether a draw is solid, kept up as they are written:
 * a scene goes back and forth between a few dozen states, and what each came to is remembered by it (draw.c). */
extern u32 gx_signature[2];

void gx_touch(u32 dirty);

/* stream.c, for a thing the renderer does not do: counted, and logged the first time. */
void gx_unsupported(const char *what, u32 value);

/* draw.c */
void draw_init(int width, int height);
size_t draw_primitive(u32 command, u32 count, const u8 *vertices, size_t available, const u16 *indices,
                      u32 index_count);
/* GXR_STRIPS: triangle strips whose vertices are written out here (src/engine/render/strips_direct.c). */
size_t draw_strips(const u8 *command, size_t available);
u32 draw_vertex_size(u32 format);
void draw_flush(void);
void draw_copy(int clear);
void draw_clear_frame(void);
void draw_format_changed(void);
void draw_forget(void);

/* texture.c */
typedef struct {
    unsigned name;
    u32 width, height;
    u8 is_copy;
    u8 opaque; /* every texel of every level has all of its alpha */
    u32 drawn; /* the picture it was last drawn in through vitaGL (send_batch) */
} gl_texture;
const gl_texture *texture_get(u32 map);
/* A texture's texels short of full in a channel, as sums: at (x, y) how many there are left of and above it. NULL when
 * it is not one to ask this about. */
typedef struct {
    u32 width, height;
    const u32 *sum; /* (width + 1) by (height + 1) */
} texture_holes;
const texture_holes *texture_channel(const gl_texture *texture, u32 channel);
extern u32 texture_epoch; /* changes when a texture_get may answer otherwise for the same registers */
u32 texture_mode(u32 map);            /* the sampler settings of map, for texture_bind */
void texture_bind(u32 unit, const gl_texture *texture, u32 mode);
gl_texture *texture_copy_target(u64 address, u32 width, u32 height); /* width, height in pixels */
unsigned texture_copy_rest(u64 address, u32 format, u32 width, u32 height); /* in texels */
void texture_forget_bindings(void);
void texture_drop_copy(u64 address);

/* shader.c */
typedef struct {
    u32 tev_color[16], tev_alpha[16], tev_ind[16];
    u16 tref[16], ksel[16];
    u32 texgen[8];
    u32 chan[4];
    u32 alpha_test;
    u32 ind_ref, ind_scale[2];
    u8 swap[4];           /* each two bits a channel: red, green, blue, alpha */
    u8 stages, ind_stages, texgens, fog;
    u8 has_pnmtx, has_nrm, has_clr, has_tex; /* vertex attributes; bit per colour, texture coordinate */
    u8 has_texmtx;        /* bit per texture coordinate with a matrix index of its own */
    u8 tex_identity, post_identity, post_normal; /* bit per texgen */
    u8 lod_bias;          /* bit per map */
    u8 layered;           /* a second layer over the first (draw.c): the same stages on the maps and coordinates 4 above */
} shader_key;

enum {
    U_PROJ, U_PM, U_NM, U_TM, U_PP, U_TEV, U_KONST, U_AMB, U_MAT, U_LIGHT, U_FOG, U_FOGC, U_SIZE, U_IND, U_SCALE, U_COUNT
};
/* Whether every pixel's alpha comes out as 1, from the registers as they are: opaque_maps has a bit for each map whose
 * texels are all opaque, vertex_alpha says that the draw's own first colours are. */
int shader_alpha_full(u32 opaque_maps, int vertex_alpha);
/* When not, whether it would with a colour channel of a map full, which a stage takes as its alpha (a light map keeps a
 * place's alpha so): the map, the coordinate << 4 and the channel << 8, or 0. */
u32 shader_alpha_wants(u32 opaque_maps, int vertex_alpha);
enum { WANTS = 1 << 16 }; /* set in it */
/* The maps whose alpha that asks about, and whether it asks about the vertices' colours (bit 8). */
u32 shader_alpha_reads(void);
int shader_test_passes_full(u32 reg); /* the alpha test in reg lets an alpha of 1 through */
/* Vertex attribute locations. */
enum { A_POS, A_NRM, A_CLR0, A_CLR1, A_MTX, A_TEX0, A_COUNT = A_TEX0 + 8 };

typedef struct gl_program {
    shader_key key;
    u64 hash;
    unsigned program;
    int uniform[U_COUNT];
    u8 maps;      /* texture maps sampled, a bit each */
    u8 coords;    /* vertex texture coordinates read */
    u8 colors;    /* vertex colours read */
    u8 normal;    /* reads the normal */
    u8 gens;      /* texture coordinates made, a bit each */
    u8 konsts;    /* constants read, a bit each */
    u8 registers; /* TEV registers read before a stage writes them: colour, then alpha, a bit each */
    s8 out_at[A_COUNT]; /* each attribute's place in a vertex, in floats; -1 without */
    u32 out_stride;
    float shadow[U_COUNT][120 * 4];
    u8 sent[U_COUNT];
    u32 uses;                   /* a hash of what decides which uniforms it takes, and how much of each */
    struct gl_program *solid;   /* the program without its alpha test, once wanted */
    struct gl_program *layers;  /* the program for this one's draw as a layer over another, once wanted */
    const struct gl_program *under; /* the last program looked at for the layer under it, and what was found */
    int under_fits;
    u32 version[U_COUNT]; /* uniform_version of what was last looked at (draw.c) */
    s8 sampler[8]; /* on the Vita, the GPU's own number of each map it samples, plus 1; 0 not known */
} gl_program;

void shader_key_from_state(shader_key *key);
gl_program *shader_get(const shader_key *key);
int shader_count(void);
unsigned shader_build(const char *vertex, const char *fragment);

int texture_listing(void);
void texture_list(const gl_texture *texture, u32 mode);
#endif
