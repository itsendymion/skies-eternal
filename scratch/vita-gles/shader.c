/*
 * gxr's shaders: one GLSL ES 1.00 program for each set-up of the GameCube's transform unit
 * and texture environment. The arithmetic follows aurora's (extern/aurora/lib/gx/shader.cpp),
 * so the two renderers' pictures can be compared.
 */
#include "gl.h"
#include "state.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char text[48 * 1024];
    size_t length;
} text;

static text vs, fs; /* declarations go first: each is built in two parts */
static text vs_head, fs_head;

static void add(text *t, const char *format, ...) {
    va_list args;
    int n;
    va_start(args, format);
    n = vsnprintf(t->text + t->length, sizeof(t->text) - t->length, format, args);
    va_end(args);
    if (n > 0 && t->length + (size_t)n < sizeof(t->text)) {
        t->length += (size_t)n;
    } else {
        fprintf(stderr, "gxr: a shader is too long\n");
        abort();
    }
}

/* --- the key --- */

/* Whether the alpha test drops only pixels with no alpha at all. */
static int drops_only_clear(u32 reg) {
    static u32 asked = ~0u;
    static int answer;
    if (reg != asked) {
        u32 a;
        asked = reg;
        answer = 1;
        for (a = 1; a < 256 && answer; a++) {
            const u32 ref[2] = {BITS(reg, 0, 8), BITS(reg, 8, 8)}, compare[2] = {BITS(reg, 16, 3), BITS(reg, 19, 3)};
            const u32 op = BITS(reg, 22, 2);
            u32 pass[2], i;
            for (i = 0; i < 2; i++) { /* bits: less, equal, greater */
                pass[i] = compare[i] >> (a < ref[i] ? 0 : a == ref[i] ? 1 : 2) & 1;
            }
            answer = op == 0 ? pass[0] & pass[1] : op == 1 ? pass[0] | pass[1] : op == 2 ? pass[0] ^ pass[1] : pass[0] == pass[1];
        }
    }
    return answer;
}

/* Whether a pixel with no alpha changes nothing: blended by its alpha over what is there, or added
 * to it, and no depth written. Testing for it would cost the Vita's GPU its early depth test. */
static int clear_is_nothing(void) {
    const u32 z = gx.bp[0x40], mode = gx.bp[0x41], target = BITS(mode, 5, 3);
    static int keep = -1; /* env GXR_ALPHA_TESTS: every test made, to compare pictures */
    if (keep < 0) {
        keep = getenv("GXR_ALPHA_TESTS") != NULL;
    }
    return !keep && (mode & 0x801) == 1 && BITS(mode, 8, 3) == 4 && (target == 5 || target == 1) && (z & 0x11) != 0x11;
}

void shader_key_from_state(shader_key *k) {
    const u32 *bp = gx.bp;
    const u32 vcd = gx.cp[0x50], vcd_tex = gx.cp[0x60];
    u32 i;
    memset(k, 0, sizeof(*k));
    k->stages = (u8)(BITS(bp[0], 10, 4) + 1);
    k->ind_stages = (u8)BITS(bp[0], 16, 3);
    k->texgens = (u8)(gx.xf[0x3F] & 15);
    if (k->texgens > 8) {
        k->texgens = 8;
    }
    for (i = 0; i < k->stages; i++) {
        const u32 sel = bp[0xF6 + i / 2];
        k->tev_color[i] = bp[0xC0 + i * 2];
        k->tev_alpha[i] = bp[0xC1 + i * 2];
        k->tref[i] = (u16)BITS(bp[0x28 + i / 2], (i & 1) * 12, 10);
        k->ksel[i] = (u16)((i & 1) ? BITS(sel, 14, 10) : BITS(sel, 4, 10));
        k->tev_ind[i] = k->ind_stages != 0 ? BITS(bp[0x10 + i], 0, 21) : 0;
    }
    for (i = 0; i < 4; i++) {
        k->swap[i] = (u8)(BITS(bp[0xF6 + i * 2], 0, 4) | BITS(bp[0xF7 + i * 2], 0, 4) << 4);
        k->chan[i] = gx.xf[0x0E + i];
        if (!(k->chan[i] & 2)) {
            k->chan[i] &= 1; /* unlit: only the colour's source counts */
        }
    }
    for (i = 0; i < k->texgens; i++) {
        const u32 row = i < 4 ? BITS(gx.xf[0x18], 6 + i * 6, 6) : BITS(gx.xf[0x19], (i - 4) * 6, 6);
        k->texgen[i] = gx.xf[0x40 + i] & 0x3FFFF;
        k->tex_identity |= (u8)((row == 60) << i);
        k->post_identity |= (u8)(((gx.xf[0x50 + i] & 63) == 61) << i);
        k->post_normal |= (u8)(BITS(gx.xf[0x50 + i], 8, 1) << i);
    }
    if (k->ind_stages != 0) {
        k->ind_ref = bp[0x27];
        k->ind_scale[0] = bp[0x25];
        k->ind_scale[1] = bp[0x26];
    }
    k->alpha_test = clear_is_nothing() && drops_only_clear(bp[0xF3]) ? 0x3F0000 : bp[0xF3]; /* or always passed */
    k->fog = (u8)(BITS(bp[0xF1], 21, 3) | BITS(bp[0xF1], 20, 1) << 3);
    k->has_pnmtx = vcd & 1;
    k->has_texmtx = (u8)BITS(vcd, 1, 8);
    k->has_nrm = BITS(vcd, 11, 2) != 0;
    k->has_clr = (u8)((BITS(vcd, 13, 2) != 0) | (BITS(vcd, 15, 2) != 0) << 1);
    for (i = 0; i < 8; i++) {
        const u32 mode0 = bp[(i < 4 ? 0x80 : 0xA0 - 4) + i];
        k->has_tex |= (u8)((BITS(vcd_tex, i * 2, 2) != 0) << i);
        k->lod_bias |= (u8)((BITS(mode0, 9, 8) != 0) << i);
    }
}

/* --- draws with no see-through pixel --- */

int shader_test_passes_full(u32 reg) {
    const u32 ref[2] = {BITS(reg, 0, 8), BITS(reg, 8, 8)}, compare[2] = {BITS(reg, 16, 3), BITS(reg, 19, 3)};
    const u32 op = BITS(reg, 22, 2);
    u32 pass[2], i;
    for (i = 0; i < 2; i++) { /* bits: less, equal, greater */
        pass[i] = compare[i] >> (255 == ref[i] ? 1 : 2) & 1;
    }
    return (int)(op == 0 ? pass[0] & pass[1] : op == 1 ? pass[0] | pass[1] : op == 2 ? pass[0] ^ pass[1] : pass[0] == pass[1]);
}

u32 shader_alpha_reads(void) {
    const u32 stages = BITS(gx.bp[0], 10, 4) + 1;
    u32 i, j, reads = 0;
    for (i = 0; i < stages; i++) {
        const u32 a = gx.bp[0xC1 + i * 2], tref = BITS(gx.bp[0x28 + i / 2], (i & 1) * 12, 10);
        for (j = 0; j < 4; j++) {
            const u32 arg = BITS(a, 4 + j * 3, 3);
            if (arg == 4 && BITS(tref, 6, 1)) {
                reads |= 1u << BITS(tref, 0, 3);
            } else if (arg == 5 && BITS(tref, 7, 3) == 0 && (gx.xf[0x10] & 3) == 1) {
                reads |= 0x100;
            }
        }
    }
    return reads;
}

/* The stages worked through with what is known: a value outside 0 to 1, or -1, is not. */
static int alpha_full(u32 opaque_maps, int vertex_alpha, u32 *wants) {
    const u32 stages = BITS(gx.bp[0], 10, 4) + 1;
    float held[4];
    u32 i, j, last = 0;
    for (i = 0; i < 4; i++) {
        held[i] = gx.tev[i][3];
    }
    for (i = 0; i < stages; i++) {
        const u32 a = gx.bp[0xC1 + i * 2], tref = BITS(gx.bp[0x28 + i / 2], (i & 1) * 12, 10), chan = BITS(tref, 7, 3);
        const u32 bias = BITS(a, 16, 2), scale = BITS(a, 20, 2), sel = gx.bp[0xF6 + i / 2];
        const u32 konst_of = (i & 1) ? BITS(sel, 19, 5) : BITS(sel, 9, 5);
        float in[4], mixed, value; /* d, c, b, a */
        if (bias == 3) {
            return 0;
        }
        for (j = 0; j < 4; j++) {
            const u32 arg = BITS(a, 4 + j * 3, 3), table = arg == 4 ? BITS(a, 2, 2) : BITS(a, 0, 2);
            const int straight = BITS(gx.bp[0xF7 + table * 2], 2, 2) == 3; /* the swap table leaves alpha as alpha */
            in[j] = -1.0f;
            if (arg < 4) {
                in[j] = held[arg];
            } else if (arg == 4) {
                in[j] = !BITS(tref, 6, 1) || (straight && (opaque_maps >> BITS(tref, 0, 3) & 1)) ? 1.0f : -1.0f;
                if (wants != NULL && in[j] < 0.0f && !straight) {
                    const u32 want = WANTS | BITS(tref, 0, 3) | BITS(tref, 3, 3) << 4 | BITS(gx.bp[0xF7 + table * 2], 2, 2) << 8;
                    if (*wants != 0 && *wants != want) {
                        return 0; /* only one is looked after */
                    }
                    *wants = want;
                    in[j] = 1.0f;
                }
            } else if (arg == 5) {
                if (chan >= 5) {
                    in[j] = 0.0f;
                } else if (chan == 0 && straight && !(gx.xf[0x10] & 2)) {
                    in[j] = (gx.xf[0x10] & 1) ? (vertex_alpha ? 1.0f : -1.0f) : (float)(gx.xf[0x0C] & 255) / 255.0f;
                }
            } else if (arg == 6) {
                in[j] = konst_of < 8 ? (float)(8 - konst_of) / 8.0f : konst_of < 16 ? 0.0f : gx.konst[konst_of & 3][(konst_of - 16) / 4];
            } else {
                in[j] = 0.0f;
            }
            if (!(in[j] >= 0.0f && in[j] <= 1.0f)) {
                in[j] = -1.0f;
            } else if (in[j] > 0.996f) { /* 254 of 255 is as good (draw.c, FULL) */
                in[j] = 1.0f;
            }
        }
        if (in[3] == in[2] || in[1] == 0.0f) {
            mixed = in[3];
        } else if (in[1] == 1.0f) {
            mixed = in[2];
        } else {
            mixed = in[1] >= 0.0f && in[2] >= 0.0f && in[3] >= 0.0f ? in[3] * (1.0f - in[1]) + in[2] * in[1] : -1.0f;
        }
        if (mixed < 0.0f || in[0] < 0.0f) {
            value = -1.0f;
        } else {
            static const float biases[3] = {0.0f, 0.5f, -0.5f}, scales[4] = {1.0f, 2.0f, 4.0f, 0.5f};
            value = (in[0] + (BITS(a, 18, 1) ? -mixed : mixed) + biases[bias]) * scales[scale];
            if (BITS(a, 19, 1)) {
                value = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
            } else if (value < 0.0f || value > 1.0f) {
                value = -1.0f;
            }
        }
        last = BITS(a, 22, 2);
        held[last] = value;
    }
    return held[last] == 1.0f;
}
int shader_alpha_full(u32 opaque_maps, int vertex_alpha) { return alpha_full(opaque_maps, vertex_alpha, NULL); }
u32 shader_alpha_wants(u32 opaque_maps, int vertex_alpha) {
    u32 wants = 0;
    return BITS(gx.bp[0], 16, 3) == 0 && alpha_full(opaque_maps, vertex_alpha, &wants) ? wants : 0;
}

/* --- the vertex program --- */

static const char *channel_color(const shader_key *k, u32 c) {
    static const char *const names[2] = {"a_clr0", "a_clr1"};
    return (k->has_clr >> c) & 1 ? names[c] : "vec4(0.0)";
}

/* One of a colour channel's two halves: its colour (alpha 0) or its alpha (1). */
static void channel(const shader_key *k, u32 c, int alpha) {
    const u32 control = k->chan[c + (alpha ? 2 : 0)];
    const char *swizzle = alpha ? "a" : "rgb";
    const u32 lights = BITS(control, 2, 4) | BITS(control, 11, 4) << 4;
    const u32 diffuse = BITS(control, 7, 2);
    const int none = BITS(control, 10, 1) && !BITS(control, 9, 1), specular = !BITS(control, 10, 1);
    char material[32];
    u32 i;
    if (control & 1) {
        snprintf(material, sizeof(material), "%s", channel_color(k, c));
    } else {
        snprintf(material, sizeof(material), "u_mat[%u]", c);
    }
    if (!(control & 2)) {
        add(&vs, "  v_c%u.%s = %s.%s;\n", c, swizzle, material, swizzle);
        return;
    }
    if (BITS(control, 6, 1)) {
        add(&vs, "  l = %s;\n", channel_color(k, c));
    } else {
        add(&vs, "  l = u_amb[%u];\n", c);
    }
    for (i = 0; i < 8; i++) {
        if (!((lights >> i) & 1)) {
            continue;
        }
        add(&vs, "  d = u_light[%u].xyz - mv; d2 = dot(d, d); dl = sqrt(d2); d /= dl;\n", i * 5);
        if (none) {
            add(&vs, "  at = 1.0;\n");
        } else if (specular) {
            add(&vs, "  at = dot(n, d) >= 0.0 ? max(0.0, dot(n, u_light[%u].xyz)) : 0.0;\n", i * 5 + 1);
            add(&vs, "  at = max(0.0, dot(u_light[%u].xyz, vec3(1.0, at, at * at)) / max(0.0, dot(%su_light[%u].xyz%s, "
                     "vec3(1.0, at, at * at))));\n",
                i * 5 + 3, diffuse != 0 ? "normalize(" : "", i * 5 + 4, diffuse != 0 ? ")" : "");
        } else {
            add(&vs, "  at = max(0.0, dot(d, u_light[%u].xyz));\n", i * 5 + 1);
            add(&vs, "  at = max(0.0, dot(u_light[%u].xyz, vec3(1.0, at, at * at)) / dot(u_light[%u].xyz, vec3(1.0, dl, "
                     "d2)));\n",
                i * 5 + 3, i * 5 + 4);
        }
        if (diffuse == 1) {
            add(&vs, "  at *= dot(d, n);\n");
        } else if (diffuse == 2) {
            add(&vs, "  at *= max(0.0, dot(d, n));\n");
        }
        add(&vs, "  l += at * u_light[%u];\n", i * 5 + 2);
    }
    add(&vs, "  v_c%u.%s = (%s * clamp(l, 0.0, 1.0)).%s;\n", c, swizzle, material, swizzle);
}

static int lit(const shader_key *k, u32 c) { return ((k->chan[c] | k->chan[c + 2]) & 2) != 0; }

/* A texture coordinate's type, from its XF register. */
enum { TG_2X4, TG_3X4, TG_BUMP, TG_SRTG };
static int texgen_type(u32 reg) {
    const u32 type = BITS(reg, 4, 3);
    return type == 0 ? (BITS(reg, 1, 1) ? TG_3X4 : TG_2X4) : type == 1 ? TG_BUMP : TG_SRTG;
}

static void texgen(const shader_key *k, u32 i, u32 layer, gl_program *p) {
    const u32 reg = k->texgen[i], row = BITS(reg, 7, 5);
    const int type = texgen_type(reg);
    if (type == TG_BUMP) {
        gx_unsupported("emboss texture coordinates", reg);
        add(&vs, "  v_t%u = vec2(0.0);\n", i + layer);
        return;
    }
    if (type == TG_SRTG) {
        add(&vs, "  t = vec3(v_c%u.xy, 1.0);\n", BITS(reg, 4, 3) == 2 ? 0 : 1);
    } else {
        if (row == 0) {
            add(&vs, "  s = vec4(a_pos, 1.0);\n");
        } else if (row == 1) {
            p->normal |= k->has_nrm;
            add(&vs, "  s = vec4(%s, 1.0);\n", k->has_nrm ? "a_nrm" : "1.0, 0.0, 0.0");
        } else if (row == 2) {
            add(&vs, "  s = %s;\n", channel_color(k, 0));
        } else if (row >= 5 && row <= 12 && ((k->has_tex >> (row - 5)) & 1)) {
            p->coords |= (u8)(1 << (row - 5 + layer));
            add(&vs, "  s = vec4(a_t%u, 1.0, 1.0);\n", row - 5 + layer);
        } else {
            gx_unsupported("texture coordinate source", row);
            add(&vs, "  s = vec4(0.0, 0.0, 1.0, 1.0);\n");
        }
        if ((k->has_texmtx >> i) & 1) {
            gx_unsupported("texture matrix index in a vertex", i);
        }
        if ((k->tex_identity >> i) & 1) {
            add(&vs, "  t = s.xyz;\n");
        } else {
            add(&vs, "  t = vec3(dot(u_tm[%u], s), dot(u_tm[%u], s), dot(u_tm[%u], s));\n", i * 3, i * 3 + 1, i * 3 + 2);
        }
        if (type == TG_2X4) {
            add(&vs, "  t.z = 1.0;\n");
        }
    }
    if ((k->post_normal >> i) & 1) {
        add(&vs, "  t = normalize(t);\n");
    }
    if (!((k->post_identity >> i) & 1)) {
        add(&vs, "  s = vec4(t, 1.0);\n  t = vec3(dot(u_pp[%u], s), dot(u_pp[%u], s), dot(u_pp[%u], s));\n", i * 3,
            i * 3 + 1, i * 3 + 2);
    }
    add(&vs, "  v_t%u = t%s;\n", i + layer, type == TG_3X4 ? "" : ".xy");
}

/* --- the fragment program --- */

static const char *const tev_register[4] = {"prev", "r0", "r1", "r2"};

static void swizzle_of(u8 swap, char out[5]) {
    int i;
    for (i = 0; i < 4; i++) {
        out[i] = "rgba"[(swap >> (i * 2)) & 3];
    }
    out[4] = 0;
}

/* The colour maths is written in the types tev, tev3 and tev4: half precision where that is enough
 * for eight bits of colour, which the Vita's GPU works out about twice as fast. Wrapping a value
 * past eight bits or comparing several bytes at once is not. */
static int full_precision;

/* A constant colour or alpha's selector. */
static u32 konst(u32 sel, int alpha, char *out, size_t size) { /* the constant it reads, a bit each */
    if (sel < 8) {
        snprintf(out, size, alpha ? "%.3f" : "tev3(%.3f)", (double)(8 - sel) / 8.0);
    } else if (sel >= 16) {
        snprintf(out, size, alpha ? "tev(u_k[%u].%c)" : "tev3(u_k[%u].%c)", sel & 3, "rgba"[(sel - 16) / 4]);
    } else if (sel >= 12 && !alpha) {
        snprintf(out, size, "tev3(u_k[%u].rgb)", sel & 3);
    } else {
        snprintf(out, size, alpha ? "0.0" : "tev3(0.0)");
        return 0;
    }
    return sel >= 12 ? 1u << (sel & 3) : 0;
}

/* norm: bit i set while register i's colour (low four bits) or alpha (next four) is known
 * to lie in 0 to 1. The console's A, B and C inputs are eight bits wide, so any other
 * wraps. */
static void color_input(const shader_key *k, gl_program *p, u32 stage, u32 arg, u32 norm, int wrap, char *out, size_t size) {
    const u32 tref = k->tref[stage], chan = BITS(tref, 7, 3);
    const int textured = BITS(tref, 6, 1), zero = chan == 7, bump = chan == 5 || chan == 6;
    char sw[5], value[64];
    int wide = 0;
    switch (arg) {
    case 0: case 2: case 4: case 6:
        snprintf(value, sizeof(value), "%s.rgb", tev_register[arg / 2]);
        wide = !((norm >> (arg / 2)) & 1);
        break;
    case 1: case 3: case 5: case 7:
        snprintf(value, sizeof(value), "tev3(%s.a)", tev_register[arg / 2]);
        wide = !((norm >> (4 + arg / 2)) & 1);
        break;
    case 8: case 9:
        swizzle_of(k->swap[BITS(k->tev_alpha[stage], 2, 2)], sw);
        if (!textured) {
            snprintf(value, sizeof(value), "tev3(1.0)");
        } else if (arg == 8) {
            snprintf(value, sizeof(value), "x%u.%.3s", stage, sw);
        } else {
            snprintf(value, sizeof(value), "tev3(x%u.%c)", stage, sw[3]);
        }
        break;
    case 10: case 11:
        swizzle_of(k->swap[BITS(k->tev_alpha[stage], 0, 2)], sw);
        if (bump) {
            gx_unsupported("bump alpha", chan);
        }
        if (zero || bump) {
            snprintf(value, sizeof(value), "tev3(0.0)");
        } else if (arg == 10) {
            snprintf(value, sizeof(value), "l%u.%.3s", chan & 1, sw);
        } else {
            snprintf(value, sizeof(value), "tev3(l%u.%c)", chan & 1, sw[3]);
        }
        break;
    case 12: snprintf(value, sizeof(value), "tev3(1.0)"); break;
    case 13: snprintf(value, sizeof(value), "tev3(0.5)"); break;
    case 14: p->konsts |= (u8)konst(k->ksel[stage] & 31, 0, value, sizeof(value)); break;
    default: snprintf(value, sizeof(value), "tev3(0.0)"); break;
    }
    full_precision |= wide && wrap;
    snprintf(out, size, wide && wrap ? "wrap3(%s)" : "%s", value);
}

static void alpha_input(const shader_key *k, gl_program *p, u32 stage, u32 arg, u32 norm, int wrap, char *out, size_t size) {
    const u32 tref = k->tref[stage], chan = BITS(tref, 7, 3);
    char sw[5], value[64];
    int wide = 0;
    if (arg < 4) {
        snprintf(value, sizeof(value), "%s.a", tev_register[arg]);
        wide = !((norm >> (4 + arg)) & 1);
    } else if (arg == 4) {
        swizzle_of(k->swap[BITS(k->tev_alpha[stage], 2, 2)], sw);
        if (BITS(tref, 6, 1)) {
            snprintf(value, sizeof(value), "x%u.%c", stage, sw[3]);
        } else {
            snprintf(value, sizeof(value), "1.0");
        }
    } else if (arg == 5) {
        swizzle_of(k->swap[BITS(k->tev_alpha[stage], 0, 2)], sw);
        if (chan >= 5) {
            snprintf(value, sizeof(value), "0.0");
        } else {
            snprintf(value, sizeof(value), "l%u.%c", chan & 1, sw[3]);
        }
    } else if (arg == 6) {
        p->konsts |= (u8)konst(k->ksel[stage] >> 5, 1, value, sizeof(value));
    } else {
        snprintf(value, sizeof(value), "0.0");
    }
    full_precision |= wide && wrap;
    snprintf(out, size, wide && wrap ? "wrap1(%s)" : "%s", value);
}

static const char *const compare_value[4] = {
    "floor(%s.r * 255.0 + 0.5)",
    "floor(dot(%s.rg, vec2(255.0, 65280.0)) + 0.5)",
    "floor(dot(%s.rgb, vec3(255.0, 65280.0, 16711680.0)) + 0.5)",
    "floor(%s * 255.0 + 0.5)",
};

/* The expression of a stage's colour or alpha before its clamp. ca and cb are the colour
 * inputs, which the alpha's first six comparisons read too. */
static void tev_expression(u32 reg, int alpha, const char *a, const char *b, const char *c, const char *d,
                           const char *ca, const char *cb, char *out, size_t size) {
    const u32 bias = BITS(reg, 16, 2), subtract = BITS(reg, 18, 1), scale = BITS(reg, 20, 2);
    static const char *const scales[4] = {"", " * 2.0", " * 4.0", " * 0.5"};
    static const char *const biases[3] = {"", " + 0.5", " - 0.5"};
    if (bias != 3) {
        const int no_mix = strcmp(a, alpha ? "0.0" : "tev3(0.0)") == 0 && (strcmp(b, a) == 0 || strcmp(c, a) == 0);
        if (no_mix) {
            snprintf(out, size, "(%s%s)%s", d, biases[bias], scales[scale]);
        } else {
            snprintf(out, size, "(%smix(%s, %s, %s) + %s%s)%s", subtract ? "-" : "", a, b, c, d, biases[bias],
                     scales[scale]);
        }
    } else {
        char left[160], right[160];
        full_precision |= scale == 1 || scale == 2; /* two or three bytes side by side */
        const char *zero = alpha ? "0.0" : "tev3(0.0)";
        const char *x = alpha && scale != 3 ? ca : a, *y = alpha && scale != 3 ? cb : b;
        snprintf(left, sizeof(left), compare_value[scale], x);
        snprintf(right, sizeof(right), compare_value[scale], y);
        if (scale == 3 && !alpha) {
            snprintf(out, size, "%s * tev3(%s(%s, %s)) + %s", c, subtract ? "equal" : "greaterThan", left, right, d);
        } else {
            snprintf(out, size, "(%s %s %s ? %s : %s) + %s", left, subtract ? "==" : ">", right, c, zero, d);
        }
    }
}

/* One half of the alpha test: 1 always, 0 never, or -1 with the test in out. */
static int alpha_half(u32 compare, u32 ref, char *out, size_t size) {
    static const char *const operators[8] = {"", "<", "==", "<=", ">", "!=", ">=", ""};
    if (compare == 0 || (compare == 1 && ref == 0) || (compare == 4 && ref == 255)) {
        return 0;
    }
    if (compare == 7 || (compare == 3 && ref == 255) || (compare == 6 && ref == 0)) {
        return 1;
    }
    snprintf(out, size, "at %s %u.0", operators[compare], ref);
    return -1;
}

static u32 layer; /* of a layered program: 4 while its second layer is written out, whose maps and coordinates lie 4 above */

static void alpha_test(u32 reg) {
    char x[32] = "", y[32] = "", test[96];
    const int a = alpha_half(BITS(reg, 16, 3), BITS(reg, 0, 8), x, sizeof(x));
    const int b = alpha_half(BITS(reg, 19, 3), BITS(reg, 8, 8), y, sizeof(y));
    const u32 op = BITS(reg, 22, 2); /* and, or, xor, xnor */
    int known = -1;
    if (a >= 0 && b >= 0) {
        known = op == 0 ? a && b : op == 1 ? a || b : op == 2 ? a != b : a == b;
    } else if (op == 0 && (a == 0 || b == 0)) {
        known = 0;
    } else if (op == 1 && (a == 1 || b == 1)) {
        known = 1;
    }
    if (known == 1) {
        return;
    }
    if (known == 0) {
        add(&fs, layer != 0 ? "  prev.a = 0.0;\n" : "  discard;\n");
        return;
    }
    if (a >= 0 || b >= 0) {
        const int k = a >= 0 ? a : b;
        const char *rest = a >= 0 ? y : x;
        const int invert = op == 2 ? k == 1 : op == 3 ? k == 0 : 0;
        snprintf(test, sizeof(test), invert ? "!(%s)" : "%s", rest);
    } else {
        static const char *const joins[4] = {"&&", "||", "!=", "=="};
        snprintf(test, sizeof(test), "(%s) %s (%s)", x, joins[op], y);
    }
    add(&fs, "  tev at = floor(clamp(prev.a, 0.0, 1.0) * 255.0 + 0.5);\n  if (!(%s)) %s;\n", test, layer != 0 ? "prev.a = 0.0" : "discard");
}

/* A texture sample of map with its level-of-detail bias, if it has one. */
static void sample(const shader_key *k, u32 map, const char *uv, char *out, size_t size) {
    if (getenv("GXR_NO_TEXTURES") != NULL) { /* to see what reading them costs the GPU */
        snprintf(out, size, "vec4(0.5 + 0.0 * %s.x)", uv);
    } else if ((k->lod_bias >> map) & 1) {
        snprintf(out, size, "texture2D(t%u, %s, u_size[%u].z)", map, uv, map);
    } else {
        snprintf(out, size, "texture2D(t%u, %s)", map + layer, uv);
    }
}

static void indirect_wrap(u32 wrap, const char *value, char *out, size_t size) {
    static const char *const widths[6] = {NULL, "256.0", "128.0", "64.0", "32.0", "16.0"};
    if (wrap == 0) {
        snprintf(out, size, "%s", value);
    } else if (wrap < 6) {
        snprintf(out, size, "mod(%s, %s)", value, widths[wrap]);
    } else {
        snprintf(out, size, "0.0");
    }
}

/* Where stage samples its texture: its own coordinate, or that moved by an indirect one. */
static void stage_coordinate(const shader_key *k, u32 stage, char *out, size_t size) {
    const u32 ind = k->tev_ind[stage], coord = BITS(k->tref[stage], 3, 3), map = BITS(k->tref[stage], 0, 3);
    const u32 source = BITS(ind, 0, 2), format = BITS(ind, 2, 2), bias = BITS(ind, 4, 3), matrix = BITS(ind, 9, 4);
    const u32 wrap_s = BITS(ind, 13, 3), wrap_t = BITS(ind, 16, 3), add_previous = BITS(ind, 20, 1);
    char s[64], t[64];
    if (k->ind_stages == 0 || (matrix == 0 && wrap_s == 0 && wrap_t == 0 && !add_previous)) {
        snprintf(out, size, "c%u", coord + layer);
        return;
    }
    indirect_wrap(wrap_s, "w.x", s, sizeof(s));
    indirect_wrap(wrap_t, "w.y", t, sizeof(t));
    add(&fs, "  w = c%u * u_scale[%u].xy;\n  w = vec2(%s, %s);\n", coord, coord, s, t);
    if (matrix != 0 && source < k->ind_stages) {
        static const char *const shifts[4] = {"", " / 8.0", " / 16.0", " / 32.0"};
        const u32 m = (matrix & 3) - 1;
        const char *amount = format == 0 ? "-128.0" : "1.0";
        if (format == 0) {
            add(&fs, "  o = i%u;\n", source);
        } else {
            add(&fs, "  o = floor(i%u%s);\n", source, shifts[format]);
        }
        if (bias != 0) {
            add(&fs, "  o += vec3(%d.0, %d.0, %d.0) * %s;\n", bias & 1, (bias >> 1) & 1, (bias >> 2) & 1, amount);
        }
        if (matrix < 4) {
            add(&fs, "  w += vec2(dot(u_ind[%u].xyz, o), dot(u_ind[%u].xyz, o)) * u_ind[%u].w;\n", m * 2, m * 2 + 1,
                m * 2);
        } else {
            add(&fs, "  w += c%u * u_scale[%u].xy * o.%c * u_ind[%u].w / 256.0;\n", coord, coord,
                (matrix & 8) ? 'y' : 'x', m * 2);
        }
    }
    add(&fs, add_previous ? "  q += w;\n" : "  q = w;\n");
    snprintf(out, size, "q / u_size[%u].xy", map);
}

static void fog(u32 type) {
    add(&fs, (type & 8) ? "  float f = u_fog.x * gl_FragCoord.z;\n" : "  float f = u_fog.x / (u_fog.y - gl_FragCoord.z);\n");
    add(&fs, "  f = clamp(f - u_fog.z, 0.0, 1.0);\n");
    switch (type & 7) {
    case 4: add(&fs, "  f = 1.0 - exp2(-8.0 * f);\n"); break;
    case 5: add(&fs, "  f = 1.0 - exp2(-8.0 * f * f);\n"); break;
    case 6: add(&fs, "  f = exp2(-8.0 * (1.0 - f));\n"); break;
    case 7: add(&fs, "  f = 1.0 - f;\n  f = exp2(-8.0 * f * f);\n"); break;
    default: break;
    }
    add(&fs, "  prev.rgb = mix(prev.rgb, tev3(u_fogc.rgb), tev(f));\n");
}

static void fragment(const shader_key *k, gl_program *p, u8 *coords, u8 *channels) {
    u32 i, norm = 0, ind_used = 0, written = 0;

    for (i = 0; i < k->stages; i++) {
        if (k->ind_stages != 0 && BITS(k->tev_ind[i], 9, 4) != 0) {
            ind_used |= 1u << BITS(k->tev_ind[i], 0, 2);
        }
    }

    for (i = 0; i < k->ind_stages; i++) {
        const u32 map = BITS(k->ind_ref, i * 6, 3), coord = BITS(k->ind_ref, i * 6 + 3, 3);
        const u32 scale = k->ind_scale[i / 2] >> ((i & 1) * 8);
        char uv[128], call[192];
        if (!((ind_used >> i) & 1)) {
            continue;
        }
        p->maps |= (u8)(1 << map);
        *coords |= (u8)(1 << coord);
        snprintf(uv, sizeof(uv), "c%u * u_scale[%u].xy * vec2(%.8f, %.8f) / u_size[%u].xy", coord, coord,
                 1.0 / (1 << (scale & 15)), 1.0 / (1 << ((scale >> 4) & 15)), map);
        sample(k, map, uv, call, sizeof(call));
        add(&fs, "  vec3 i%u = 255.0 * %s.abg;\n", i, call);
    }
    if (k->ind_stages != 0) {
        add(&fs, "  vec2 q = vec2(0.0), w;\n  vec3 o;\n");
    }
    add(&fs, "  tev4 prev = tev4(u_c[0]), r0 = tev4(u_c[1]), r1 = tev4(u_c[2]), r2 = tev4(u_c[3]);\n");
    for (i = 0; i < k->stages; i++) {
        const u32 c = k->tev_color[i], a = k->tev_alpha[i], tref = k->tref[i];
        const u32 out_c = BITS(c, 22, 2), out_a = BITS(a, 22, 2);
        char in[4][80], alpha[4][80], expression[640], alpha_expression[640];
        const u32 chan = BITS(tref, 7, 3);
        u32 j;
        int samples = 0;
        for (j = 0; j < 4; j++) {
            const u32 ca = BITS(c, j * 4, 4), aa = BITS(a, 4 + j * 3, 3);
            samples |= ca == 8 || ca == 9 || aa == 4;
            if ((ca == 10 || ca == 11 || aa == 5) && chan < 5) {
                *channels |= (u8)(1 << (chan & 1));
            }
        }
        if (samples && BITS(tref, 6, 1)) {
            const u32 map = BITS(tref, 0, 3);
            char uv[64], call[128];
            p->maps |= (u8)(1 << (map + layer));
            *coords |= (u8)(1 << (BITS(tref, 3, 3) + layer));
            stage_coordinate(k, i, uv, sizeof(uv));
            sample(k, map, uv, call, sizeof(call));
            add(&fs, "  tev4 x%u = tev4(%s);\n", i, call);
        }
        for (j = 0; j < 4; j++) { /* d, c, b, a, from the low bits up; d is wide and does not wrap */
            color_input(k, p, i, BITS(c, j * 4, 4), norm, j != 0, in[j], sizeof(in[j]));
        }
        /* The alpha's inputs are read as they were before this stage wrote its colour; a
         * comparison reads the colour inputs, so its result is worked out first. */
        for (j = 0; j < 4; j++) {
            alpha_input(k, p, i, BITS(a, 4 + j * 3, 3), norm, j != 0, alpha[j], sizeof(alpha[j]));
        }
        for (j = 0; j < 4; j++) {
            const u32 ca = BITS(c, j * 4, 4), aa = BITS(a, 4 + j * 3, 3);
            const u32 reads = (ca < 8 ? 1u << (ca / 2 + (ca & 1) * 4) : 0) | (aa < 4 ? 16u << aa : 0);
            p->registers |= (u8)(reads & ~written);
        }
        written |= 1u << out_c | 16u << out_a;
        tev_expression(c, 0, in[3], in[2], in[1], in[0], NULL, NULL, expression, sizeof(expression));
        tev_expression(a, 1, alpha[3], alpha[2], alpha[1], alpha[0], in[3], in[2], alpha_expression,
                       sizeof(alpha_expression));
        add(&fs, "  nc = clamp(%s, %s);\n", expression, BITS(c, 19, 1) ? "0.0, 1.0" : "-4.0, 4.0");
        add(&fs, "  na = clamp(%s, %s);\n", alpha_expression, BITS(a, 19, 1) ? "0.0, 1.0" : "-4.0, 4.0");
        add(&fs, "  %s.rgb = nc; %s.a = na;\n", tev_register[out_c], tev_register[out_a]);
        norm = (norm & ~(1u << out_c)) | BITS(c, 19, 1) << out_c;
        norm = (norm & ~(16u << out_a)) | (u32)BITS(a, 19, 1) << (4 + out_a);
        if (i + 1 == k->stages) {
            if (out_c != 0) {
                add(&fs, "  prev.rgb = %s.rgb;\n", tev_register[out_c]);
            }
            if (out_a != 0) {
                add(&fs, "  prev.a = %s.a;\n", tev_register[out_a]);
            }
            if (!((norm >> out_c) & 1)) {
                add(&fs, "  prev.rgb = wrap3(prev.rgb);\n");
                full_precision = 1;
            }
            if (!((norm >> (4 + out_a)) & 1)) {
                add(&fs, "  prev.a = wrap1(prev.a);\n");
                full_precision = 1;
            }
        }
    }
    alpha_test(k->alpha_test);
    if (k->fog & 7) {
        fog(k->fog);
    }
    if (getenv("GXR_FLAT") != NULL) { /* and what everything else in the program does */
        add(&fs, "  prev = tev4(0.5);\n");
    }
}

/* --- programs --- */

static unsigned compile(unsigned type, const char *source) {
    const unsigned shader = glCreateShader(type);
    int ok = 0;
    glShaderSource(shader, 1, (const GLchar *const *)&source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "gxr: a shader failed to compile:\n%s\n%s\n", log, source);
    }
    return shader;
}

const char *gxr_shader_folder;
int gxr_no_compiler;
u32 gxr_shaders_compiled, gxr_shaders_loaded, gxr_shaders_missing;

#ifdef __vita__
/* Compiling a program takes the Vita a tenth of a second or more, so each is kept on its card, in
 * a file named by a hash of its sources. */
static void kept_name(const char *vertex, const char *fragment_source, char *name, size_t size) {
    const char *const texts[2] = {vertex, fragment_source};
    u64 hash = 0xCBF29CE484222325u;
    int i;
    for (i = 0; i < 2; i++) {
        const char *c = texts[i];
        do {
            hash = (hash ^ (u8)*c) * 0x100000001B3u;
        } while (*c++ != 0);
    }
    snprintf(name, size, "%s%08x%08x.gxp", gxr_shader_folder, (unsigned)(hash >> 32), (unsigned)hash);
}
enum { KEPT_MOST = 256 * 1024 };
static int load_kept(unsigned program, FILE *f, size_t most) {
    u8 *bytes;
    size_t size;
    int ok = 0;
    if (f == NULL) {
        return 0;
    }
    bytes = malloc(KEPT_MOST);
    size = fread(bytes, 1, most < KEPT_MOST ? most : KEPT_MOST, f);
    fclose(f);
    if (size > 8 && memcmp(bytes, "GXP1", 4) == 0) {
        GLenum format;
        memcpy(&format, bytes + 4, 4);
        glProgramBinary(program, format, bytes + 8, (GLsizei)size - 8);
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
    }
    free(bytes);
    return ok;
}
/* The ones the installer brings, all in one file (bubble.py): VitaShell takes minutes over hundreds of small ones. "GXS1", how
 * many, then for each its name's two words, where its bytes start and how many there are. */
static FILE *installed(const char *name, size_t *size) {
    static struct { u32 high, low, start, size; } *list;
    static u32 count;
    static int looked;
    FILE *f = NULL;
    unsigned high, low;
    u32 i;
    if (!looked) {
        u32 head[2];
        looked = 1;
        f = fopen("app0:shaders.bin", "rb");
        if (f == NULL) {
            return NULL;
        }
        if (fread(head, 4, 2, f) == 2 && memcmp(head, "GXS1", 4) == 0 && head[1] < 65536) {
            list = malloc(head[1] * sizeof(*list));
            count = list != NULL && fread(list, sizeof(*list), head[1], f) == head[1] ? head[1] : 0;
        }
        fclose(f);
    }
    if (sscanf(name + strlen(gxr_shader_folder), "%8x%8x", &high, &low) != 2) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        if (list[i].high == high && list[i].low == low) {
            f = fopen("app0:shaders.bin", "rb");
            if (f != NULL && fseek(f, (long)list[i].start, SEEK_SET) != 0) {
                fclose(f);
                return NULL;
            }
            *size = list[i].size;
            return f;
        }
    }
    return NULL;
}
static void keep(unsigned program, const char *name) {
    u8 *bytes = malloc(KEPT_MOST);
    GLsizei length = 0;
    GLenum format = 0;
    glGetProgramBinary(program, KEPT_MOST - 8, &length, &format, bytes + 8);
    if (length > 0) {
        FILE *f = fopen(name, "wb");
        memcpy(bytes, "GXP1", 4);
        memcpy(bytes + 4, &format, 4);
        if (f != NULL) {
            fwrite(bytes, 1, (size_t)length + 8, f);
            fclose(f);
        }
    }
    free(bytes);
}
#endif

unsigned shader_build(const char *vertex, const char *fragment_source) {
    static const char *const names[A_COUNT] = {"a_pos", "a_nrm", "a_clr0", "a_clr1", "a_mtx", "a_t0", "a_t1",
                                               "a_t2",  "a_t3",  "a_t4",   "a_t5",   "a_t6",  "a_t7"};
    const unsigned program = glCreateProgram();
    int ok = 0, i;
#ifdef __vita__
    char name[160] = "";
    if (gxr_shader_folder != NULL) {
        kept_name(vertex, fragment_source, name, sizeof(name));
        size_t size = 0;
        FILE *brought;
        if (load_kept(program, fopen(name, "rb"), KEPT_MOST) || ((brought = installed(name, &size)) != NULL && load_kept(program, brought, size))) {
            gxr_shaders_loaded++;
            return program;
        }
    }
    if (gxr_no_compiler) { /* what it would draw is left out (send_batch, copy_quad) */
        gxr_shaders_missing++;
        fprintf(stderr, "gxr: no compiler for the program %s\n", name);
        glDeleteProgram(program);
        return 0;
    }
#endif
    gxr_shaders_compiled++;
    glAttachShader(program, compile(GL_VERTEX_SHADER, vertex));
    glAttachShader(program, compile(GL_FRAGMENT_SHADER, fragment_source));
    for (i = 0; i < A_COUNT; i++) {
        glBindAttribLocation(program, (GLuint)i, names[i]);
    }
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "gxr: a program failed to link:\n%s\n%s\n%s\n", log, vertex, fragment_source);
    }
#ifdef __vita__
    if (ok && name[0] != 0) {
        keep(program, name);
    }
#endif
    return program;
}

static void build(gl_program *p) {
    const shader_key *k = &p->key;
    static const char *const uniforms[U_COUNT] = {"u_proj", "u_pm",  "u_nm",  "u_tm",  "u_pp",   "u_c",    "u_k",    "u_amb",
                                                  "u_mat",  "u_light", "u_fog", "u_fogc", "u_size", "u_ind", "u_scale"};
    const int matrices = k->has_pnmtx ? 30 : 3;
    u8 coords = 0, channels = 0;
    u32 i;
    vs.length = fs.length = vs_head.length = fs_head.length = 0;
    full_precision = getenv("GXR_FULL_PRECISION") != NULL; /* to compare pictures and times */
    layer = 0;
    if (k->layered) {
        shader_key below = *k;
        below.alpha_test = 0x3F0000;
        add(&fs, "  tev4 below;\n  {\n");
        fragment(&below, p, &coords, &channels);
        add(&fs, "  below = prev;\n  }\n  {\n");
        layer = 4;
        fragment(k, p, &coords, &channels);
        add(&fs, "  gl_FragColor = tev4(mix(below.rgb, prev.rgb, prev.a), 1.0);\n  }\n}\n");
        layer = 0;
    } else {
        fragment(k, p, &coords, &channels);
        add(&fs, "  gl_FragColor = prev;\n}\n");
    }
    coords &= (u8)(((1u << k->texgens) - 1) * (k->layered ? 0x11 : 1));
    p->gens = coords;
    for (i = 0; i < k->texgens; i++) { /* a coordinate made from a lit colour */
        if (((coords >> i) & 1) && texgen_type(k->texgen[i]) == TG_SRTG) {
            channels |= BITS(k->texgen[i], 4, 3) == 2 ? 1 : 2;
        }
    }

    add(&vs, "void main() {\n  vec4 p = vec4(a_pos, 1.0), s, l;\n  vec3 t, d;\n  float at, d2, dl;\n");
    if (k->has_pnmtx) {
        add(&vs, "  int m = int(a_mtx.x + 0.5);\n");
        add(&vs, "  vec3 mv = vec3(dot(u_pm[m], p), dot(u_pm[m + 1], p), dot(u_pm[m + 2], p));\n");
    } else {
        add(&vs, "  vec3 mv = vec3(dot(u_pm[0], p), dot(u_pm[1], p), dot(u_pm[2], p));\n");
    }
    add(&vs, "  p = vec4(mv, 1.0);\n"
             "  gl_Position = vec4(dot(u_proj[0], p), dot(u_proj[1], p), dot(u_proj[2], p), dot(u_proj[3], p));\n");
    if (((channels & 1) && lit(k, 0)) || ((channels & 2) && lit(k, 1))) {
        const char *m = k->has_pnmtx ? "m + " : "";
        p->normal |= k->has_nrm;
        add(&vs, "  vec3 n = %s;\n", k->has_nrm ? "a_nrm" : "vec3(1.0, 0.0, 0.0)");
        add(&vs, "  n = vec3(dot(u_nm[%s0].xyz, n), dot(u_nm[%s1].xyz, n), dot(u_nm[%s2].xyz, n));\n", m, m, m);
        add(&vs, "  if (dot(n, n) > 1e-10) n = normalize(n);\n");
    }
    for (i = 0; i < 2; i++) {
        if ((channels >> i) & 1) {
            p->colors |= (u8)(1 << i);
            channel(k, i, 0);
            channel(k, i, 1);
        }
    }
    for (i = 0; i < k->texgens; i++) {
        if ((coords >> i) & 1) {
            if (BITS(k->texgen[i], 7, 5) == 2) {
                p->colors |= 1;
            }
            texgen(k, i, 0, p);
        }
        if ((coords >> i) & 0x10 && k->layered) {
            texgen(k, i, 4, p);
        }
    }
    add(&vs, "}\n");

    add(&vs_head, "#version 100\nprecision highp float;\nattribute vec3 a_pos;\n");
    /* One declaration to a line, and only of what is read: vitaGL's translator wants that. */
    if (p->normal) {
        add(&vs_head, "attribute vec3 a_nrm;\n");
    }
    for (i = 0; i < 2; i++) {
        if ((p->colors >> i & 1) && (k->has_clr >> i & 1)) {
            add(&vs_head, "attribute vec4 a_clr%u;\n", i);
        }
    }
    if (k->has_pnmtx) {
        add(&vs_head, "attribute vec4 a_mtx;\n");
    }
    add(&vs_head, "uniform vec4 u_proj[4];\nuniform vec4 u_pm[%d];\nuniform vec4 u_nm[%d];\nuniform vec4 u_tm[24];\n"
                  "uniform vec4 u_pp[24];\nuniform vec4 u_amb[2];\nuniform vec4 u_mat[2];\nuniform vec4 u_light[40];\n",
        matrices, matrices);
    add(&fs_head, "#version 100\nprecision highp float;\n");
#ifdef __vita__ /* vitaGL drops GLSL's precisions; the compiler behind it knows these names */
    add(&fs_head, full_precision ? "#define tev float\n#define tev3 float3\n#define tev4 float4\n"
                                 : "#define tev half\n#define tev3 half3\n#define tev4 half4\n");
#else
    add(&fs_head, "#define tev float\n#define tev3 vec3\n#define tev4 vec4\n");
#endif
    add(&fs_head, "uniform vec4 u_c[4];\nuniform vec4 u_k[4];\nuniform vec4 u_fog;\nuniform vec4 u_fogc;\n"
                  "uniform vec4 u_size[8];\nuniform vec4 u_ind[6];\nuniform vec4 u_scale[8];\n");
    for (i = 0; i < 8; i++) {
        if ((p->coords >> i) & 1) {
            add(&vs_head, "attribute vec2 a_t%u;\n", i);
        }
        if ((coords >> i) & 1) {
            const char *size = texgen_type(k->texgen[k->layered ? i & 3 : i]) == TG_3X4 ? "vec3" : "vec2";
            add(&vs_head, "varying %s v_t%u;\n", size, i);
            add(&fs_head, "varying %s v_t%u;\n", size, i);
        }
        if ((p->maps >> i) & 1) {
            add(&fs_head, "uniform sampler2D t%u;\n", i);
        }
    }
    for (i = 0; i < 2; i++) {
        if ((channels >> i) & 1) {
            add(&vs_head, "varying vec4 v_c%u;\n", i);
            add(&fs_head, "varying vec4 v_c%u;\n", i);
        }
    }
    add(&fs_head, "vec3 wrap3(vec3 v) { v *= 255.0; return (v - floor(v / 256.0) * 256.0) / 255.0; }\n"
                  "float wrap1(float v) { v *= 255.0; return (v - floor(v / 256.0) * 256.0) / 255.0; }\n"
                  "void main() {\n  tev3 nc;\n  tev na;\n");
    for (i = 0; i < 2; i++) {
        if ((channels >> i) & 1) {
            add(&fs_head, "  tev4 l%u = tev4(v_c%u);\n", i, i);
        }
    }
    for (i = 0; i < 8; i++) {
        if ((coords >> i) & 1) {
            add(&fs_head, texgen_type(k->texgen[k->layered ? i & 3 : i]) == TG_3X4 ? "  vec2 c%u = v_t%u.xy / v_t%u.z;\n" : "  vec2 c%u = v_t%u;\n",
                i, i, i);
        }
    }
    add(&vs_head, "%s", vs.text);
    add(&fs_head, "%s", fs.text);
    memset(p->out_at, -1, sizeof(p->out_at));
    p->out_at[A_POS] = 0;
    p->out_stride = 3;
    if (p->normal) {
        p->out_at[A_NRM] = (s8)p->out_stride, p->out_stride += 3;
    }
    for (i = 0; i < 2; i++) {
        if ((p->colors >> i & 1) && (k->has_clr >> i & 1)) {
            p->out_at[A_CLR0 + i] = (s8)p->out_stride, p->out_stride += 1;
        }
    }
    if (k->has_pnmtx) {
        p->out_at[A_MTX] = (s8)p->out_stride, p->out_stride += 1;
    }
    for (i = 0; i < 8; i++) {
        if (p->coords >> i & 1) {
            p->out_at[A_TEX0 + i] = (s8)p->out_stride, p->out_stride += 2;
        }
    }
    if (getenv("GXR_SHADERS") != NULL) {
        fprintf(stderr, "---- program %d\n%s\n%s\n", shader_count(), vs_head.text, fs_head.text);
    }
    {
        const u32 what[] = {p->gens & ~k->tex_identity, p->gens & ~k->post_identity, p->maps, p->konsts, p->registers, k->texgens, k->has_pnmtx, k->fog};
        p->uses = 0x811C9DC5u;
        for (i = 0; i < sizeof(what) / 4; i++) {
            p->uses = (p->uses ^ what[i]) * 0x01000193u;
        }
    }
    p->program = shader_build(vs_head.text, fs_head.text);
    if (getenv("GXR_SHADERS") != NULL) {
        fprintf(stderr, "---- that was %u\n", p->program);
    }
    if (p->program == 0) {
        memset(p->uniform, -1, sizeof(p->uniform));
        return;
    }
    glUseProgram(p->program);
    for (i = 0; i < U_COUNT; i++) {
        p->uniform[i] = glGetUniformLocation(p->program, uniforms[i]);
        p->uses = (p->uses ^ (u32)(p->uniform[i] >= 0)) * 0x01000193u;
    }
    for (i = 0; i < 8; i++) {
        if ((p->maps >> i) & 1) {
            char name[3] = {'t', (char)('0' + i), 0};
            glUniform1i(glGetUniformLocation(p->program, name), (GLint)i);
        }
    }
}

#define PROGRAMS 1024 /* a power of two */
static gl_program *programs[PROGRAMS];
static int program_total;

int shader_count(void) { return program_total; }

gl_program *shader_get(const shader_key *key) {
    const u32 *words = (const u32 *)key;
    u64 hash = 0xCBF29CE484222325u;
    size_t i;
    u32 slot;
    _Static_assert(sizeof(shader_key) % 4 == 0, "shader_key is hashed by words");
    for (i = 0; i < sizeof(*key) / 4; i++) {
        hash = (hash ^ words[i]) * 0x100000001B3u;
    }
    slot = (u32)(hash ^ hash >> 32) & (PROGRAMS - 1);
    while (programs[slot] != NULL) {
        if (programs[slot]->hash == hash && memcmp(&programs[slot]->key, key, sizeof(*key)) == 0) {
            return programs[slot];
        }
        slot = (slot + 1) & (PROGRAMS - 1);
    }
    if (program_total == PROGRAMS - 1) {
        fprintf(stderr, "gxr: more than %d programs\n", PROGRAMS - 1);
        abort();
    }
    programs[slot] = calloc(1, sizeof(gl_program));
    programs[slot]->key = *key;
    programs[slot]->hash = hash;
    build(programs[slot]);
    program_total++;
    return programs[slot];
}
