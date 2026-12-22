/* gxr's decoder: GX commands into registers and draws. The command and register layouts are
 * the GameCube's, and the 0x50 commands aurora's (include/dolphin/gx/GXAurora.h). */
#include "state.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

gx_state gx;
u32 gx_dirty = ~0u;
gxr_stats gxr_counts;
int gxr_stop_at_done, gxr_draw_done;

void gx_touch(u32 dirty) { gx_dirty |= dirty; }

u32 gx_signature[2];
static u32 mixed(u32 where, u32 value, u32 by) {
    u32 x = value * by + where * 0x85EBCA6Bu;
    x = (x ^ x >> 15) * 0xC2B2AE35u;
    x = (x ^ x >> 13) * 0x27D4EB2Fu;
    return x ^ x >> 16;
}
/* Register `where` went from old to value; all zero is a signature of 0. */
static void sign(u32 where, u32 old, u32 value) {
    if (old != value) {
        gx_signature[0] ^= mixed(where, old, 0x9E3779B1u) ^ mixed(where, value, 0x9E3779B1u);
        gx_signature[1] ^= mixed(where, old, 0x165667B1u) ^ mixed(where, value, 0x165667B1u);
    }
}
static u32 bits_of(float f) {
    u32 v;
    memcpy(&v, &f, 4);
    return v;
}
enum { SIGN_XF = 0x100, SIGN_CP = 0x200, SIGN_TEV = 0x300, SIGN_KONST = 0x310 }; /* after the BP's own numbers */

void gx_unsupported(const char *what, u32 value) {
    static const char *seen[64];
    static int count;
    int i;
    gxr_counts.unsupported++;
    for (i = 0; i < count; i++) {
        if (seen[i] == what) {
            return;
        }
    }
    if (count < 64) {
        seen[count++] = what;
        fprintf(stderr, "gxr: not supported: %s (0x%x)\n", what, value);
    }
}

static u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u64 be64(const u8 *p) { return (u64)be32(p) << 32 | be32(p + 4); }
static float bef(const u8 *p) {
    u32 v = be32(p);
    float f;
    memcpy(&f, &v, 4);
    return f;
}
static u32 le32(const u8 *p) { return (u32)p[3] << 24 | (u32)p[2] << 16 | (u32)p[1] << 8 | p[0]; }

static float s11(u32 v) { return (float)((s32)(v << 21) >> 21) / 255.0f; }

/* What each BP register's change means for the draws after it. */
static u32 bp_dirty(u32 reg) {
    if (reg == 0x00) return D_KEY | D_RASTER;                    /* stage counts, culling */
    if (reg >= 0x06 && reg <= 0x0E) return D_UNIFORM;            /* indirect matrices */
    if (reg >= 0x10 && reg <= 0x1F) return D_KEY;                /* indirect stages */
    if (reg == 0x20 || reg == 0x21) return D_VIEW;               /* scissor */
    if (reg >= 0x25 && reg <= 0x2F) return D_KEY;                /* indirect, stage inputs */
    if (reg >= 0x30 && reg <= 0x3F) return D_UNIFORM;            /* texture coordinate scale */
    if (reg == 0x40 || reg == 0x41) return D_RASTER | D_KEY;     /* depth, blending: whether the alpha test matters */
    if (reg >= 0x40 && reg <= 0x43) return D_RASTER;             /* depth, blending, pixel format */
    if (reg >= 0x80 && reg <= 0xBF) return D_TEXTURE;            /* samplers; the detail bias in write_bp */
    if (reg >= 0xC0 && reg <= 0xDF) return D_KEY;                /* TEV stages */
    if (reg == 0xF1) return D_KEY | D_UNIFORM;                   /* fog type */
    if (reg >= 0xE8 && reg <= 0xF2) return D_UNIFORM;            /* fog */
    if (reg == 0xF3 || (reg >= 0xF6 && reg <= 0xFD)) return D_KEY; /* alpha test, constants */
    return 0;
}

static void write_bp(u32 word) {
    const u32 reg = word >> 24;
    u32 value;
    if (reg == 0xFE) {
        gx.bp_mask = word & 0xFFFFFF;
        return;
    }
    value = ((gx.bp[reg] & ~gx.bp_mask) | (word & gx.bp_mask)) & 0xFFFFFF;
    gx.bp_mask = 0xFFFFFF;
    if (reg >= 0xE0 && reg <= 0xE7) { /* two banks behind one register */
        const u32 i = (reg - 0xE0) / 2;
        const int second = reg & 1;
        float a, b, *c;
        if (value & 0x800000) {
            c = gx.konst[i];
            a = (float)BITS(value, 0, 8) / 255.0f;
            b = (float)BITS(value, 12, 8) / 255.0f;
        } else {
            c = gx.tev[i];
            a = s11(value);
            b = s11(value >> 12);
        }
        if (c[second ? 2 : 0] != a || c[second ? 1 : 3] != b) {
            gx_touch(D_UNIFORM);
            if (value & 0x800000) { /* a constant's any part may go into alpha; of the others only their alpha */
                sign(SIGN_KONST + i * 4 + (second ? 2 : 0), bits_of(c[second ? 2 : 0]), bits_of(a));
                sign(SIGN_KONST + i * 4 + (second ? 1 : 3), bits_of(c[second ? 1 : 3]), bits_of(b));
            } else if (!second) {
                sign(SIGN_TEV + i, bits_of(c[3]), bits_of(b));
            }
            c[second ? 2 : 0] = a;
            c[second ? 1 : 3] = b;
        }
        gx.bp[reg] = value;
        return;
    }
    if (reg == 0x52) {
        draw_flush();
        gx.bp[reg] = value;
        if (value & 0x4000) {
            gx_unsupported("display copy", value);
        } else {
            draw_copy((value >> 11) & 1);
        }
        return;
    }
    if ((reg == 0x20 || reg == 0x21) && gx.scissor_in_pixels) {
        gx.scissor_in_pixels = 0;
        gx_touch(D_VIEW);
    }
    if (gx.bp[reg] != value) {
        const u32 changed = gx.bp[reg] ^ value;
        if (reg == 0 && (changed & ~0xC000u) == 0) { /* only culling; between its two sides nothing GL sees */
            if (((gx.bp[0] & 0xC000) != 0) != ((value & 0xC000) != 0)) {
                gx_touch(D_RASTER);
            }
        } else {
            const u32 dirty = bp_dirty(reg);
            gx_touch(dirty);
            if ((reg & 0xDC) == 0x80) { /* a map's mode: its detail bias, or none */
                const u32 old = BITS(gx.bp[reg], 9, 8), bias = BITS(value, 9, 8);
                if (old != bias) {
                    gx_touch(D_KEY);
                    sign(reg, old, bias);
                }
            } else if (reg == 0) {
                sign(reg, gx.bp[reg] & ~0xC000u, value & ~0xC000u);
            } else if (reg == 0xF1) {
                sign(reg, gx.bp[reg] >> 20, value >> 20);
            } else if (dirty & D_KEY) {
                sign(reg, gx.bp[reg], value);
            }
        }
        gx.bp[reg] = value;
    }
}

static void write_cp(u32 reg, u32 value) {
    if (gx.cp[reg] == value) {
        return;
    }
    if (reg == 0x30) {
        gx_touch(D_MATRIX);
    } else if (reg == 0x50 || reg == 0x60) {
        gx_touch(D_KEY);
        sign(SIGN_CP + reg, gx.cp[reg], value);
    }
    gx.cp[reg] = value;
    draw_format_changed();
}

/* Floats into XF memory, as matrices arrive; 1 when any changed. */
static int write_floats(u8 *slot, const u8 *data, u32 count, int little) {
    u32 changed = 0, i;
    for (i = 0; i < count; i++) {
        u32 value, old;
        memcpy(&value, data + i * 4, 4);
        value = little ? value : __builtin_bswap32(value);
        memcpy(&old, slot + i * 4, 4);
        changed |= old ^ value;
        memcpy(slot + i * 4, &value, 4);
    }
    return changed != 0;
}

/* XF memory, count words from address. */
static void write_xf(u32 address, const u8 *data, u32 count, int little) {
    u32 i;
    u8 *matrix = address + count <= 0x100 ? (u8 *)gx.mtx + address * 4
               : address >= 0x400 && address + count <= 0x460 ? (u8 *)gx.nrm + (address - 0x400) * 4
               : address >= 0x500 && address + count <= 0x600 ? (u8 *)gx.post + (address - 0x500) * 4 : NULL;
    if (matrix != NULL) {
        if (write_floats(matrix, data, count, little)) {
            gx_touch(address >= 0x500 ? D_POST : D_MATRIX);
        }
        return;
    }
    for (i = 0; i < count; i++, address++, data += 4) {
        const u32 value = little ? le32(data) : be32(data);
        float f, *slot = NULL;
        memcpy(&f, &value, 4);
        if (address < 0x100) {
            slot = &gx.mtx[address / 4][address % 4];
        } else if (address >= 0x400 && address < 0x460) {
            slot = &gx.nrm[(address - 0x400) / 3][(address - 0x400) % 3];
        } else if (address >= 0x500 && address < 0x600) {
            slot = &gx.post[(address - 0x500) / 4][address % 4];
        } else if (address >= 0x600 && address < 0x680) {
            gx_light *l = &gx.lights[(address - 0x600) / 16];
            const u32 field = address % 16;
            if (field == 3) {
                const float c[4] = {(float)(value >> 24) / 255.0f, (float)BITS(value, 16, 8) / 255.0f,
                                    (float)BITS(value, 8, 8) / 255.0f, (float)(value & 255) / 255.0f};
                if (memcmp(c, l->color, sizeof(c)) != 0) {
                    gx_touch(D_LIGHT);
                    memcpy(l->color, c, sizeof(c));
                }
            } else if (field >= 4) {
                slot = field < 7 ? &l->cos_att[field - 4] : field < 10 ? &l->dist_att[field - 7]
                     : field < 13 ? &l->pos[field - 10] : &l->dir[field - 13];
            }
        } else if (address == 0x101A && count - i >= 6) {
            const float sx = bef(data), sy = bef(data + 4), sz = bef(data + 8);
            const float ox = bef(data + 12), oy = bef(data + 16), oz = bef(data + 20);
            const float vp[6] = {ox - 340.0f - sx, oy - 340.0f + sy, sx * 2.0f, -sy * 2.0f,
                                 (oz - sz) / 16777215.0f, oz / 16777215.0f};
            if (memcmp(vp, gx.vp, sizeof(vp)) != 0) {
                gx_touch(D_VIEW);
                memcpy(gx.vp, vp, sizeof(vp));
            }
            i += 5, address += 5, data += 20;
        } else if (address == 0x1020 && count - i >= 7) {
            const float p[6] = {bef(data), bef(data + 4), bef(data + 8), bef(data + 12), bef(data + 16), bef(data + 20)};
            const int persp = be32(data + 24) == 0;
            float m[4][4];
            memset(m, 0, sizeof(m));
            m[0][0] = p[0];
            m[1][1] = p[2];
            m[2][2] = p[4];
            m[2][3] = p[5];
            if (persp) {
                m[0][2] = p[1];
                m[1][2] = p[3];
                m[3][2] = -1.0f;
            } else {
                m[0][3] = p[1];
                m[1][3] = p[3];
                m[3][3] = 1.0f;
            }
            if (memcmp(m, gx.proj, sizeof(m)) != 0) {
                gx_touch(D_PROJECTION);
                memcpy(gx.proj, m, sizeof(m));
                gx.persp = persp;
            }
            i += 6, address += 6, data += 24;
        } else if (address >= 0x1000 && address < 0x1060) {
            const u32 reg = address - 0x1000;
            if (gx.xf[reg] != value) {
                gx_touch((reg >= 0x0A && reg <= 0x0D) ? D_UNIFORM : D_KEY | D_UNIFORMS);
                if (reg == 0x0C) {
                    sign(SIGN_XF + reg, gx.xf[reg] & 255, value & 255); /* the material's alpha */
                } else if (reg < 0x0A || reg > 0x0D) {
                    sign(SIGN_XF + reg, gx.xf[reg], value);
                }
                gx.xf[reg] = value;
                if (reg == 0x18) {
                    gx.cp[0x30] = (gx.cp[0x30] & ~63u) | (value & 63u);
                }
            }
        }
        if (slot != NULL && memcmp(slot, &f, 4) != 0) {
            gx_touch(address >= 0x600 ? D_LIGHT : address >= 0x500 ? D_POST : D_MATRIX);
            *slot = f;
        }
    }
}

int gxr_object_ids;
const u8 *(*gxr_array_moved)(const u8 *data);
void (*gxr_frame_complete)(u32 number, int shown);

const u8 *gx_array_data(u32 i) {
    gx_array *a = &gx.arrays[i];
    if (a->seen != gxr_memory_changed || a->data == NULL) {
        u32 version;
        a->data = a->address != 0 ? gxr_memory(a->address, a->size, &version) : NULL;
        a->seen = gxr_memory_changed;
        if (gxr_array_moved != NULL && i >= 4 && i < 12 && a->data != NULL) {
            a->data = gxr_array_moved(a->data);
        }
    }
    return a->data;
}

/* An aurora command after its 0x50; returns its length, 0 when it is not all there. */
static size_t aurora_command(const u8 *p, size_t size) {
    const u32 sub = be16(p);
    const u8 *a = p + 2;
    u32 i;
    if (sub >= 0x10 && sub <= 0x1F) {
        gx_array *array = &gx.arrays[sub - 0x10];
        array->address = be64(a);
        array->size = be32(a + 8);
        array->little = a[12] == 1;
        array->data = NULL;
        return 2 + 13;
    }
    switch (sub) {
    case 0x01: gx_unsupported("viewport in target pixels", 0); return 2 + 24;
    case 0x02: /* widescreen's, around the 2D (src/features/graphics/widescreen.c) */
        gx_touch(D_VIEW);
        gx.scissor_in_pixels = 1;
        for (i = 0; i < 4; i++) {
            gx.scissor_box[i] = be32(a + i * 4);
        }
        return 2 + 16;
    case 0x03:
        gx_touch(D_PROJECTION);
        for (i = 0; i < 16; i++) {
            gx.proj[i / 4][i % 4] = bef(a + i * 4);
        }
        gx.persp = gx.proj[3][2] != 0.0f;
        return 2 + 64;
    case 0x30: {
        gx_texture t;
        const u32 map = a[0] & 7;
        memset(&t, 0, sizeof(t));
        t.address = be64(a + 1);
        t.width = be32(a + 9);
        t.height = be32(a + 13);
        t.format = be32(a + 17);
        t.tlut = be32(a + 21);
        t.mips = a[25] != 0;
        if (gxr_object_ids) {
            t.id = be32(a + 26) + be32(a + 30) * 0x9E3779B1u;
        } /* else the bytes' own version serves */
        if (memcmp(&t, &gx.textures[map], sizeof(t)) != 0) {
            gx_touch(D_TEXTURE);
            gx.textures[map] = t;
        }
        return 2 + 34;
    }
    case 0x31: {
        gx_tlut t;
        const u32 slot = a[0];
        memset(&t, 0, sizeof(t));
        t.address = be64(a + 1);
        t.format = be32(a + 9);
        t.entries = be16(a + 13);
        if (gxr_object_ids) {
            t.id = be32(a + 15) + be32(a + 19) * 0x9E3779B1u;
        }
        if (slot < 20 && memcmp(&t, &gx.tluts[slot], sizeof(t)) != 0) {
            gx_touch(D_TEXTURE);
            gx.tluts[slot] = t;
        }
        return 2 + 23;
    }
    case 0x32: case 0x33: return 2 + 4;
    case 0x34: texture_drop_copy(be64(a)); return 2 + 8;
    case 0x35:
        for (i = 0; i < 4; i++) {
            gx.copy_src[i] = (s32)be32(a + i * 4);
        }
        return 2 + 16;
    case 0x36:
        gx.copy_width = be32(a);
        gx.copy_height = be32(a + 4);
        gx.copy_format = be32(a + 8);
        gx.copy_mips = a[12];
        return 2 + 13;
    case 0x37: gx.copy_dest = be64(a); return 2 + 8;
    case 0x38: return 2;
    case 0x39: gx_unsupported("offscreen pass", 0); return 2 + 8;
    case 0x3A: return 2;
    case 0x40: {
        const u32 command = a[0];
        const u32 length = be32(a + 1);
        const u32 stride = draw_vertex_size(command & 7);
        if (size < 7 + (size_t)length) {
            return 0;
        }
        if (length != 0 && stride != 0) {
            draw_primitive(command, length / stride, a + 5, length, NULL, 0);
        }
        return 2 + 5 + length;
    }
    case 0x41: {
        const u32 command = a[0];
        const u32 vertices = be16(a + 1);
        const u32 indices = be32(a + 3);
        const u32 stride = draw_vertex_size(command & 7);
        const size_t length = 2 + 7 + (size_t)indices * 2 + (size_t)vertices * stride;
        if (size < length) {
            return 0;
        }
        draw_primitive(command, vertices, a + 7 + indices * 2, (size_t)vertices * stride, (const u16 *)(const void *)(a + 7),
                       indices);
        return length;
    }
    case 0x20: case 0x22: /* debug labels: a u16 length and the text */
        return 2 + 2 + (size_t)be16(a);
    case 0x21: return 2;
    case 0x50: return a[0] != 0 ? 2 + 1 + 48 : 2 + 1;
    case 0x51: return 2 + 8;
    case 0x52: return 2 + 1;
    default: break;
    }
    if (sub == 0x2000 && gxr_frame_complete != NULL) {
        gxr_frame_complete(be32(a), a[4]);
        return 2 + 5;
    }
    if (sub == 0x2001) {
        const size_t used = draw_strips(p - 1, size + 1);
        return used != 0 ? used - 1 : 0;
    }
    if (sub == 0x1000) {
        gx_unsupported("polygon offset", sub);
        return 2 + 20;
    }
    fprintf(stderr, "gxr: unknown aurora command 0x%04x\n", sub);
    return 0;
}

size_t gxr_stream(const u8 *data, size_t size) {
    const u8 *p = data, *end = data + size;
    while (p < end) {
        u32 command = p[0];
        const size_t left = (size_t)(end - p);
        if (command >= 0x80) {
            gxr_draw_seen = command >> 6 & 1; /* the game looked whether it is off screen (skies_gx_seen, src/sdk/gx_draw.c) */
            command &= ~0x40u;
            const u32 count = left >= 3 ? be16(p + 1) : 0;
            const size_t used = draw_primitive(command, count, p + 3, left - 3, NULL, 0);
            if (count != 0 && used == 0) {
                break;
            }
            gxr_draw_seen = 0;
            p += 3 + used;
        } else if (command == 0x61 && left >= 5) {
            write_bp(be32(p + 1));
            p += 5;
            if (gxr_stop_at_done && p[-4] == 0x45) { /* the game waits for a draw-done */
                gxr_draw_done = 1;
                break;
            }
        } else if (command == 0x08 && left >= 6) {
            write_cp(p[1], be32(p + 2));
            p += 6;
        } else if (command == 0x10 && left >= 5) {
            const u32 header = be32(p + 1);
            const u32 count = (header >> 16) + 1;
            if (left < 5 + (size_t)count * 4) {
                break;
            }
            write_xf(header & 0xFFFF, p + 5, count, 0);
            p += 5 + count * 4;
        } else if ((command == 0x20 || command == 0x28 || command == 0x30 || command == 0x38) && left >= 5) {
            /* a block of XF memory out of one of the four matrix and light arrays */
            const u32 array = 12 + (command - 0x20) / 8;
            const u32 index = be16(p + 1), where = be16(p + 3);
            const u32 stride = gx.cp[0xB0 + array] & 0xFF, count = (where >> 12) + 1;
            const u8 *source = gx_array_data(array);
            if (source != NULL && (size_t)index * stride + count * 4 <= gx.arrays[array].size) {
                write_xf(where & 0xFFF, source + index * stride, count, gx.arrays[array].little);
            }
            p += 5;
        } else if (command == 0x50 && left >= 3) {
            const size_t used = aurora_command(p + 1, left - 1);
            if (used == 0) {
                break;
            }
            p += 1 + used;
        } else if (command == 0x00 || command == 0x48) {
            p++;
        } else {
            fprintf(stderr, "gxr: unknown command 0x%02x at %zu\n", command, (size_t)(p - data));
            break;
        }
    }
    return (size_t)(p - data);
}

int gxr_init(int width, int height) {
    int i;
    memset(&gx, 0, sizeof(gx));
    gx_signature[0] = gx_signature[1] = 0;
    gx.bp_mask = 0xFFFFFF;
    for (i = 0; i < 3; i++) {
        gx.mtx[i][i] = gx.nrm[i][i] = 1.0f;
    }
    gx_dirty = ~0u;
    draw_init(width, height);
    return 1;
}

void gxr_frame_begin(void) {
    memset(&gxr_counts, 0, sizeof(gxr_counts));
    draw_clear_frame();
}

void gxr_frame_end(void) { draw_flush(); }

int gxr_program_count(void) { return shader_count(); }
