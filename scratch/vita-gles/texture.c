/* gxr's textures: the GameCube's tiled formats to ones GL takes, kept until their bytes
 * change. CMPR goes over as DXT1, which the Vita's GPU samples itself; the rest become
 * RGBA8 for now. Frame-buffer copies live here too, by the address the game copied to. */
#include "gl.h"
#include "state.h"

#ifdef __vita__
#include <psp2/gxm.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The last four are aurora's own: plain rows of bytes, and DXT1 as it is. */
enum { TF_I4, TF_I8, TF_IA4, TF_IA8, TF_RGB565, TF_RGB5A3, TF_RGBA8, TF_C4 = 8, TF_C8, TF_C14X2, TF_CMPR = 14,
       TF_PC_R8 = 0x41, TF_PC_RG8 = 0x43, TF_PC_RGBA8 = 0x46, TF_PC_BC1 = 0x4E };

typedef struct {
    u64 address, tlut_address;
    u32 width, height, format, levels, tlut_format, tlut_entries;
} texture_key;

enum { SERVED = 4 };
typedef struct {
    texture_key key;
    u32 version, tlut_version;
    struct served { u32 version, tlut_version; } served[SERVED]; /* game objects known to hold these texels */
    u32 serving;
    u64 content; /* a hash of the texels and palette converted, with gxr_object_ids */
    u32 params;
    u32 levels; /* GL has, which can be fewer than the key's */
    u32 used, bytes; /* the frame it was last asked for in, its size in GL */
    texture_holes holes[4];
    gl_texture texture;
} entry;

#define ENTRIES 4096 /* a power of two */
static entry *entries[ENTRIES];
static u32 entry_count, entry_bytes, frame;

typedef struct {
    u64 address;
    unsigned framebuffer;
    u32 params;
    gl_texture texture;
    unsigned rest; /* what the texture's memory holds around a copy smaller than it, its texels' hash and shape */
    u64 rest_content;
    u32 rest_shape;
} copy_entry;
static copy_entry copies[64];
static u32 copy_count;

static unsigned bound[8];
static gl_texture blank;

enum { SMALL = 512 };
static u64 content_of(const u8 *data, u32 size) {
    const u32 *p = (const u32 *)(const void *)data;
    u32 a = 0x9E3779B9u, b = size, i;
    for (i = 0; i < size / 4; i++) {
        a = (a ^ p[i]) * 0x9E3779B1u;
        a ^= a >> 15;
        b = (b + p[i]) * 0x85EBCA77u;
        b ^= b >> 13;
    }
    return (u64)a << 32 | b;
}

static u32 slot_of(const texture_key *key) {
    const u64 hash = (key->address ^ key->tlut_address * 31 ^ (u64)key->format << 40 ^ (u64)key->width << 20) * 0x9E3779B97F4A7C15u;
    return (u32)(hash >> 40) & (ENTRIES - 1);
}

/* A format's tile: width, height and bytes. */
static int tile_of(u32 format, u32 *w, u32 *h, u32 *bytes) {
    *bytes = 32;
    switch (format) {
    case TF_I4: case TF_C4: case TF_CMPR: *w = 8, *h = 8; return 1;
    case TF_I8: case TF_IA4: case TF_C8: *w = 8, *h = 4; return 1;
    case TF_IA8: case TF_RGB565: case TF_RGB5A3: case TF_C14X2: *w = 4, *h = 4; return 1;
    case TF_RGBA8: *w = 4, *h = 4, *bytes = 64; return 1;
    case TF_PC_R8: *w = 1, *h = 1, *bytes = 1; return 1;
    case TF_PC_RG8: *w = 1, *h = 1, *bytes = 2; return 1;
    case TF_PC_RGBA8: *w = 1, *h = 1, *bytes = 4; return 1;
    case TF_PC_BC1: *w = 4, *h = 4, *bytes = 8; return 1;
    default: return 0;
    }
}

static u32 level_bytes(u32 format, u32 width, u32 height) {
    u32 w, h, bytes;
    if (!tile_of(format, &w, &h, &bytes)) {
        return 0;
    }
    return ((width + w - 1) / w) * ((height + h - 1) / h) * bytes;
}

static u32 smaller(u32 size, u32 level) { return size >> level ? size >> level : 1; }

static void put(u8 *out, u32 r, u32 g, u32 b, u32 a) { out[0] = (u8)r, out[1] = (u8)g, out[2] = (u8)b, out[3] = (u8)a; }
static u32 five(u32 v) { return v << 3 | v >> 2; }
static u32 four(u32 v) { return v * 17; }

static void put565(u8 *out, u32 v) {
    const u32 g = v >> 5 & 63;
    put(out, five(v >> 11 & 31), g << 2 | g >> 4, five(v & 31), 255);
}
static void put5a3(u8 *out, u32 v) {
    if (v & 0x8000) {
        put(out, five(v >> 10 & 31), five(v >> 5 & 31), five(v & 31), 255);
    } else {
        const u32 a = v >> 12 & 7;
        put(out, four(v >> 8 & 15), four(v >> 4 & 15), four(v & 15), a << 5 | a << 2 | a >> 1);
    }
}

static void put_palette(u8 *out, const u8 *tlut, u32 format, u32 entries_, u32 index) {
    const u32 v = index < entries_ ? (u32)tlut[index * 2] << 8 | tlut[index * 2 + 1] : 0;
    if (format == 0) { /* alpha, then intensity */
        put(out, v & 255, v & 255, v & 255, v >> 8);
    } else if (format == 1) {
        put565(out, v);
    } else {
        put5a3(out, v);
    }
}

static void decode(u32 format, u32 width, u32 height, const u8 *in, const u8 *tlut, const gx_tlut *palette, u8 *out) {
    u32 tw = 1, th = 1, bytes = 0, tx, ty, x, y;
    tile_of(format, &tw, &th, &bytes);
    for (ty = 0; ty < height; ty += th) {
        for (tx = 0; tx < width; tx += tw, in += bytes) {
            for (y = 0; y < th && ty + y < height; y++) {
                for (x = 0; x < tw && tx + x < width; x++) {
                    u8 *p = out + ((ty + y) * width + tx + x) * 4;
                    const u32 i = y * tw + x;
                    const u32 nibble = (i & 1) ? in[i / 2] & 15u : in[i / 2] >> 4;
                    switch (format) {
                    case TF_I4: put(p, four(nibble), four(nibble), four(nibble), four(nibble)); break;
                    case TF_I8: put(p, in[i], in[i], in[i], in[i]); break;
                    case TF_IA4: put(p, four(in[i] & 15u), four(in[i] & 15u), four(in[i] & 15u), four(in[i] >> 4u)); break;
                    case TF_IA8: put(p, in[i * 2 + 1], in[i * 2 + 1], in[i * 2 + 1], in[i * 2]); break;
                    case TF_RGB565: put565(p, (u32)in[i * 2] << 8 | in[i * 2 + 1]); break;
                    case TF_RGB5A3: put5a3(p, (u32)in[i * 2] << 8 | in[i * 2 + 1]); break;
                    case TF_RGBA8: put(p, in[i * 2 + 1], in[32 + i * 2], in[33 + i * 2], in[i * 2]); break;
                    case TF_PC_R8: put(p, in[0], in[0], in[0], in[0]); break;
                    case TF_PC_RG8: put(p, in[0], in[0], in[0], in[1]); break;
                    case TF_PC_RGBA8: memcpy(p, in, 4); break;
                    case TF_C4: put_palette(p, tlut, palette->format, palette->entries, nibble); break;
                    case TF_C8: put_palette(p, tlut, palette->format, palette->entries, in[i]); break;
                    default:
                        put_palette(p, tlut, palette->format, palette->entries,
                                    ((u32)in[i * 2] << 8 | in[i * 2 + 1]) & 0x3FFF);
                        break;
                    }
                }
            }
        }
    }
}

/* CMPR is DXT1 in 8x8 tiles of four blocks, its colours big-endian and its texels from the
 * high bits down. */
static u32 cmpr_to_dxt1(u32 width, u32 height, const u8 *in, u8 *out, u8 *opaque) {
    const u32 bw = (width + 3) / 4, bh = (height + 3) / 4, tiles = (width + 7) / 8;
    u32 x, y, i;
    for (y = 0; y < bh; y++) {
        for (x = 0; x < bw; x++, out += 8) {
            const u8 *block = in + (y / 2 * tiles + x / 2) * 32 + ((y & 1) * 2 + (x & 1)) * 8;
            const int clear = (block[0] << 8 | block[1]) <= (block[2] << 8 | block[3]); /* its fourth colour is no colour */
            out[0] = block[1], out[1] = block[0], out[2] = block[3], out[3] = block[2];
            for (i = 4; i < 8; i++) {
                const u32 v = block[i];
                if (clear && (v & v >> 1 & 0x55) != 0) {
                    *opaque = 0;
                }
                out[i] = (u8)(v >> 6 | (v >> 2 & 12) | (v << 2 & 48) | v << 6);
            }
        }
    }
    return bw * bh * 8;
}

static void upload_levels(entry *e, const u8 *data, const u8 *tlut, const gx_tlut *palette) {
    static u8 *buffer;
    static size_t capacity;
    const texture_key *k = &e->key;
    u32 level, first = 0, last = k->levels;
#ifdef __vita__
    /* vitaGL lays out the smaller levels of sizes that aren't powers of two where the GPU doesn't
     * look for them. Only the port's own art has such sizes (the title logo, 2784 wide): send the
     * one level that fits the screen. */
    if (k->levels > 1 && ((k->width & (k->width - 1)) || (k->height & (k->height - 1)))) {
        while (first + 1 < k->levels && (smaller(k->width, first) > 960 || smaller(k->height, first) > 544)) {
            first++;
        }
        last = first + 1;
    }
    /* Nor does it store a compressed level with a side under 4 texels, though it tells the GPU of it: the GPU then read
     * whatever lay after the texture, and thin or far things took a flat colour from there. The 4-texel level serves. */
    while ((k->format == TF_CMPR || k->format == TF_PC_BC1) && last > first + 1 &&
           (k->width >> (last - 1) < 4 || k->height >> (last - 1) < 4)) {
        last--;
    }
#endif
    e->levels = last - first;
    e->texture.opaque = k->format != TF_PC_BC1; /* not looked into */
    if ((size_t)k->width * k->height * 4 > capacity) {
        capacity = (size_t)k->width * k->height * 4;
        buffer = realloc(buffer, capacity);
    }
    if (e->texture.name == 0) {
        glGenTextures(1, &e->texture.name);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, e->texture.name);
    bound[0] = e->texture.name;
    for (level = 0; level < first; level++) {
        data += level_bytes(k->format, smaller(k->width, level), smaller(k->height, level));
    }
    for (level = 0; level < e->levels; level++) {
        const u32 w = smaller(k->width, first + level), h = smaller(k->height, first + level);
        if (k->format == TF_CMPR) {
            const u32 size = cmpr_to_dxt1(w, h, data, buffer, &e->texture.opaque);
            glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)level, GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, (GLsizei)w, (GLsizei)h, 0,
                                   (GLsizei)size, buffer);
            gxr_counts.decoded_bytes += size;
        } else if (k->format == TF_PC_BC1) {
            glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)level, GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, (GLsizei)w, (GLsizei)h, 0,
                                   (GLsizei)level_bytes(k->format, w, h), data);
        } else {
            u32 texel;
            decode(k->format, w, h, data, tlut, palette, buffer);
            for (texel = 0; texel < w * h && e->texture.opaque; texel++) {
                e->texture.opaque = buffer[texel * 4 + 3] == 255;
            }
            glTexImage2D(GL_TEXTURE_2D, (GLint)level, GL_RGBA, (GLsizei)w, (GLsizei)h, 0, GL_RGBA, GL_UNSIGNED_BYTE, buffer);
            gxr_counts.decoded_bytes += w * h * 4;
        }
        data += level_bytes(k->format, w, h);
#ifdef __vita__
        /* vitaGL has the GPU copy each level in the background, and moves the texture's memory
         * to add the next one: wait, or the copy lands in memory it has freed. */
        sceGxmTransferFinish();
        if (k->format != TF_CMPR && k->format != TF_PC_BC1 && e->levels > 1) {
            glGenerateMipmap(GL_TEXTURE_2D); /* its upload of a smaller level races with its own copy */
            sceGxmTransferFinish();
            break;
        }
#endif
    }
#ifdef GL_TEXTURE_MAX_LEVEL /* not in ES 2.0 */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)e->levels - 1);
#endif
    gxr_counts.decoded++;
}

static void forget_holes(entry *e) {
    int i;
    for (i = 0; i < 4; i++) {
        free((void *)(uintptr_t)e->holes[i].sum);
    }
    memset(e->holes, 0, sizeof(e->holes));
}

/* A texel of a DXT1 block as the game has it (cmpr_to_dxt1), in 8 bits a channel. */
static u32 cmpr_texel(const u8 *data, u32 tiles, u32 x, u32 y, u32 channel) {
    const u8 *block = data + (y / 8 * tiles + x / 8) * 32 + ((y >> 2 & 1) * 2 + (x >> 2 & 1)) * 8;
    const u32 c0 = (u32)block[0] << 8 | block[1], c1 = (u32)block[2] << 8 | block[3], at = block[4 + (y & 3)] >> (6 - (x & 3) * 2) & 3;
    u8 a[4], b[4];
    put565(a, c0), put565(b, c1);
    if (channel == 3) {
        return at == 3 && c0 <= c1 ? 0 : 255;
    }
    return at == 0 ? a[channel] : at == 1 ? b[channel] : c0 > c1 ? (at == 2 ? 2u * a[channel] + b[channel] : a[channel] + 2u * b[channel]) / 3
         : at == 2 ? ((u32)a[channel] + b[channel]) / 2 : 0;
}

const texture_holes *texture_channel(const gl_texture *texture, u32 channel) {
    entry *e;
    texture_holes *h;
    u32 version, x, y;
    const u8 *data;
    u32 *sum;
    if (texture == NULL || texture->is_copy || texture == &blank) {
        return NULL;
    }
    e = (entry *)(void *)((u8 *)(uintptr_t)texture - offsetof(entry, texture));
    h = &e->holes[channel];
    if (h->sum != NULL) {
        return h;
    }
    if (h->width != 0) {
        return NULL; /* asked before */
    }
    h->width = e->key.width;
    h->height = e->key.height;
    if (e->key.format != TF_CMPR || e->key.levels != 1 || h->width > 256 || h->height > 256 ||
        level_bytes(TF_CMPR, h->width, h->height) <= SMALL ||
        (data = gxr_memory(e->key.address, level_bytes(TF_CMPR, h->width, h->height), &version)) == NULL ||
        (sum = calloc((h->width + 1) * (h->height + 1), sizeof(*sum))) == NULL) {
        return NULL;
    }
    for (y = 0; y < h->height; y++) {
        const u32 *above = sum + y * (h->width + 1);
        u32 *row = sum + (y + 1) * (h->width + 1), so_far = 0;
        for (x = 0; x < h->width; x++) {
            so_far += cmpr_texel(data, (h->width + 7) / 8, x, y, channel) < 250; /* six bits a channel at most: 62 of 63 is 251 */
            row[x + 1] = above[x + 1] + so_far;
        }
    }
    h->sum = sum;
    return h;
}

static void upload(entry *e, const u8 *data, const u8 *tlut, const gx_tlut *palette) {
    const u32 before = gxr_counts.decoded_bytes;
    entry_bytes -= e->bytes;
    forget_holes(e);
    upload_levels(e, data, tlut, palette);
    e->bytes = gxr_counts.decoded_bytes - before;
    entry_bytes += e->bytes;
}

static u32 mode_register(u32 map, u32 which) { return gx.bp[(map < 4 ? 0x80 : 0xA0 - 4) + which * 4 + map]; }

/* What texture_get last answered for a set of registers: most batches change the texture, to one of a
 * place's few dozen. Only while the entries stand (texture_epoch), and only with the game's object ids, by
 * which the same object holds the same texels. */
u32 texture_epoch = 1;
typedef struct {
    u64 address;
    u32 id, tlut_id, epoch, shape, levels;
    entry *found;
} memo;
static memo memos[256];

static const gl_texture *texture_find(u32 map);
const gl_texture *texture_get(u32 map) {
    const gx_texture *t = &gx.textures[map];
    const int palette = t->format >= TF_C4 && t->format <= TF_C14X2;
    const u32 tlut_id = palette ? gx.tluts[t->tlut < 20 ? t->tlut : 0].id : 0, shape = t->format << 24 | t->width << 12 | t->height;
    const u32 levels = t->mips ? BITS(mode_register(map, 1), 8, 8) / 16 + 1 : 1;
    memo *m = &memos[(t->id * 0x9E3779B1u ^ (u32)t->address * 0x85EBCA6Bu) >> 24];
    const gl_texture *found;
    if (gxr_object_ids && m->epoch == texture_epoch && m->address == t->address && m->id == t->id && m->tlut_id == tlut_id &&
        m->shape == shape && m->levels == levels) {
        m->found->used = frame;
        return &m->found->texture;
    }
    found = texture_find(map);
    if (gxr_object_ids && t->address != 0 && found != &blank && !found->is_copy) {
        entry *e = (entry *)(void *)((u8 *)(uintptr_t)found - offsetof(entry, texture));
        if (e->key.address == t->address) { /* not one known by its bytes, which the game writes anew */
            *m = (memo){t->address, t->id, tlut_id, texture_epoch, shape, levels, e};
        }
    }
    return found;
}

static const gl_texture *texture_find(u32 map) {
    const gx_texture *t = &gx.textures[map];
    const gx_tlut *palette = NULL;
    texture_key key;
    const u8 *data, *tlut = NULL;
    u32 version = 0, tlut_version = 0, size = 0, level, slot, i, w, h, bytes;
    entry *e;
    if (blank.name == 0) {
        static const u8 white[4] = {255, 255, 255, 255};
        glGenTextures(1, &blank.name);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, blank.name);
        bound[0] = blank.name;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        blank.width = blank.height = 1;
        blank.opaque = 1;
    }
    if (t->address == 0) {
        return &blank;
    }
    for (i = 0; i < copy_count; i++) {
        if (copies[i].address == t->address) {
            return &copies[i].texture;
        }
    }
    memset(&key, 0, sizeof(key));
    key.address = t->address;
    key.width = t->width;
    key.height = t->height;
    key.format = t->format;
    key.levels = t->mips ? BITS(mode_register(map, 1), 8, 8) / 16 + 1 : 1;
    if (!tile_of(t->format, &w, &h, &bytes)) {
        gx_unsupported("texture format", t->format);
        return &blank;
    }
    if (t->format >= TF_C4 && t->format <= TF_C14X2) {
        palette = &gx.tluts[t->tlut < 20 ? t->tlut : 0];
        key.tlut_address = palette->address;
        key.tlut_format = palette->format;
        key.tlut_entries = palette->entries;
        tlut = gxr_memory(palette->address, palette->entries * 2, &tlut_version);
        if (tlut == NULL) {
            gx_unsupported("a palette the recording lacks", t->tlut);
            return &blank;
        }
    }
    for (level = 0; level < key.levels; level++) {
        size += level_bytes(t->format, smaller(t->width, level), smaller(t->height, level));
    }
    data = gxr_memory(t->address, size, &version);
    if (data == NULL) {
        gx_unsupported("a texture the recording lacks", size);
        return &blank;
    }
    if (gxr_object_ids) {
        version = t->id;
        tlut_version = palette != NULL ? palette->id : 0;
        if (size <= SMALL && ((uintptr_t)data & 3) == 0) {
            /* Text: the game writes each letter's texture anew every frame, at another address.
             * Such a texture is known by its bytes. */
            key.address = content_of(data, size);
            version = 0;
        }
    }
    slot = slot_of(&key);
    while ((e = entries[slot]) != NULL && memcmp(&e->key, &key, sizeof(key)) != 0) {
        slot = (slot + 1) & (ENTRIES - 1);
    }
    if (e == NULL) {
        if (++entry_count == ENTRIES) {
            fprintf(stderr, "gxr: more than %d textures\n", ENTRIES - 1);
            abort();
        }
        e = entries[slot] = calloc(1, sizeof(entry));
        e->key = key;
        e->params = ~0u;
        e->texture.width = key.width;
        e->texture.height = key.height;
    } else if (e->version == version && e->tlut_version == tlut_version) {
        e->used = frame;
        return &e->texture;
    } else if (gxr_object_ids) {
        /* Another of the game's objects for the same memory: those in use at one time hold the
         * same texels, so an entry knows the last few it served. */
        for (i = 0; i < SERVED; i++) {
            if (e->served[i].version == version && e->served[i].tlut_version == tlut_version) {
                e->used = frame;
                return &e->texture;
            }
        }
    }
    if (gxr_object_ids) {
        const u64 content = content_of(data, size) ^ (palette != NULL ? content_of(tlut, palette->entries * 2) * 3 : 0);
        const int same = e->texture.name != 0 && e->content == content;
        e->content = content;
        if (same) {
            e->served[e->serving++ % SERVED] = (struct served){version, tlut_version};
            e->used = frame;
            return &e->texture;
        }
        for (i = 0; i < SERVED; i++) {
            e->served[i] = (struct served){version, tlut_version};
        }
    }
    draw_flush(); /* the batch held may use the old texels */
    texture_epoch++; /* an object known to hold the old ones no longer does */
    e->version = version;
    e->tlut_version = tlut_version;
    e->used = frame;
    if (gxr_clock != NULL) {
        const u64 start = gxr_clock();
        upload(e, data, tlut, palette);
        if (frame % 100 == 0) {
            fprintf(stderr, "  loaded: %ux%u format %u, %u levels, %u bytes from %08x, object %u.%u, palette %u: %u us\n", (unsigned)key.width,
                    (unsigned)key.height, (unsigned)key.format, (unsigned)key.levels, (unsigned)size, (unsigned)t->address,
                    (unsigned)(version >> 16), (unsigned)(version & 0xFFFF), (unsigned)tlut_version, (unsigned)(gxr_clock() - start));
        }
        return &e->texture;
    }
    upload(e, data, tlut, palette);
    return &e->texture;
}

u32 texture_mode(u32 map) { return mode_register(map, 0) & 0xFF; }

/* Binds texture to unit with the sampler settings mode. */
void texture_bind(u32 unit, const gl_texture *texture, u32 mode) {
    static const GLint wraps[4] = {GL_CLAMP_TO_EDGE, GL_REPEAT, GL_MIRRORED_REPEAT, GL_REPEAT};
    /* as aurora reads the register's eight settings */
    static const GLint minify[8] = {GL_NEAREST, GL_NEAREST_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_NEAREST, GL_NEAREST,
                                    GL_LINEAR, GL_NEAREST_MIPMAP_LINEAR, GL_LINEAR_MIPMAP_LINEAR, GL_NEAREST};
    const int is_blank = texture == &blank;
    u32 *params;
    u32 levels = 1, wanted;
    if (bound[unit] != texture->name) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, texture->name);
        bound[unit] = texture->name;
        gxr_counts.textures++;
    }
    if (is_blank) {
        return;
    }
    if (texture->is_copy) {
        params = &((copy_entry *)(void *)((u8 *)(uintptr_t)texture - offsetof(copy_entry, texture)))->params;
    } else {
        entry *e = (entry *)(void *)((u8 *)(uintptr_t)texture - offsetof(entry, texture));
        params = &e->params;
        levels = e->levels;
    }
    wanted = mode | (levels > 1) << 8;
    if (*params != wanted) {
        GLint min = minify[mode >> 5 & 7];
        if (levels == 1) {
            min = min == GL_LINEAR || min == GL_LINEAR_MIPMAP_NEAREST || min == GL_LINEAR_MIPMAP_LINEAR ? GL_LINEAR : GL_NEAREST;
        }
        glActiveTexture(GL_TEXTURE0 + unit);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wraps[mode & 3]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wraps[mode >> 2 & 3]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (mode & 16) ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
        *params = wanted;
    }
}

/* env GXR_LIST=N: what each batch of frame N samples. */
int texture_listing(void) {
    static int wanted = -1;
    if (wanted < 0) {
        wanted = getenv("GXR_LIST") != NULL ? atoi(getenv("GXR_LIST")) : 0;
    }
    return wanted != 0 && (int)frame == wanted;
}
void texture_list(const gl_texture *texture, u32 mode) {
    if (texture->is_copy || texture == &blank) {
        fprintf(stderr, " [copy %ux%u]", texture->width, texture->height);
    } else {
        const entry *e = (const entry *)(const void *)((const u8 *)(uintptr_t)texture - offsetof(entry, texture));
        fprintf(stderr, " [%08x %ux%u format %u levels %u mode %02x]", (unsigned)e->key.address, (unsigned)e->key.width, (unsigned)e->key.height,
                (unsigned)e->key.format, (unsigned)e->levels, (unsigned)mode);
    }
}

void texture_forget_bindings(void) { memset(bound, 0, sizeof(bound)); }

/* The texture a frame-buffer copy to address fills, with its frame buffer bound. */
gl_texture *texture_copy_target(u64 address, u32 width, u32 height) {
    copy_entry *c = NULL;
    u32 i;
    for (i = 0; i < copy_count; i++) {
        if (copies[i].address == address) {
            c = &copies[i];
        }
    }
    for (i = 0; c == NULL && i < copy_count; i++) {
        if (copies[i].address == ~(u64)0) {
            c = &copies[i];
            c->address = address;
        }
    }
    if (c == NULL) {
        if (copy_count == sizeof(copies) / sizeof(copies[0])) {
            gx_unsupported("more than 64 frame-buffer copies", 0);
            c = &copies[0];
        } else {
            c = &copies[copy_count++];
        }
        c->address = address;
    }
    texture_epoch++;
    if (c->texture.name == 0) {
        glGenTextures(1, &c->texture.name);
        glGenFramebuffers(1, &c->framebuffer);
        c->texture.is_copy = 1;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, c->framebuffer);
    if (c->texture.width != width || c->texture.height != height) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, c->texture.name);
        bound[0] = c->texture.name;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)width, (GLsizei)height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, c->texture.name, 0);
        c->texture.width = width;
        c->texture.height = height;
        c->params = ~0u;
    }
    return &c->texture;
}

/* A texture of what the memory of the last copy's texture holds, for a copy that does not fill it, or 0. */
unsigned texture_copy_rest(u64 address, u32 format, u32 width, u32 height) {
    const u32 size = level_bytes(format, width, height), shape = format << 24 | width << 12 | height;
    u32 version, i;
    const u8 *data;
    u64 content = 0;
    copy_entry *c = NULL;
    u8 *texels;
    for (i = 0; i < copy_count; i++) {
        if (copies[i].address == address) {
            c = &copies[i];
        }
    }
    if (c == NULL || size == 0 || format > TF_RGBA8 || (data = gxr_memory(address, size, &version)) == NULL) {
        return 0;
    }
    for (i = 0; i < size; i += 64) { /* a word in sixteen: some effects copy the screen every frame */
        content = (content ^ *(const u32 *)(const void *)(data + i)) * 0x9E3779B97F4A7C15u;
        content ^= content >> 29;
    }
    if (c->rest != 0 && c->rest_content == content && c->rest_shape == shape) {
        return c->rest;
    }
    if ((texels = malloc((size_t)width * height * 4)) == NULL) {
        return 0;
    }
    decode(format, width, height, data, NULL, NULL, texels);
    if (c->rest == 0) {
        glGenTextures(1, &c->rest);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, c->rest);
    bound[0] = c->rest;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)width, (GLsizei)height, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
#ifdef __vita__
    sceGxmTransferFinish();
#endif
    free(texels);
    c->rest_content = content;
    c->rest_shape = shape;
    return c->rest;
}

void gxr_trim(void) {
    enum { KEEP_FRAMES = 60, MANY = ENTRIES / 2, LARGE = 40 * 1024 * 1024 };
    static entry *kept[ENTRIES];
    u32 i, count = 0;
    frame++;
    if ((entry_count < MANY && entry_bytes < LARGE) || frame % KEEP_FRAMES != 0) {
        return;
    }
    for (i = 0; i < ENTRIES; i++) {
        entry *e = entries[i];
        entries[i] = NULL;
        if (e != NULL && frame - e->used > KEEP_FRAMES) {
            glDeleteTextures(1, &e->texture.name);
            entry_bytes -= e->bytes;
            forget_holes(e);
            free(e);
        } else if (e != NULL) {
            kept[count++] = e;
        }
    }
    for (i = 0; i < count; i++) {
        u32 slot = slot_of(&kept[i]->key);
        while (entries[slot] != NULL) {
            slot = (slot + 1) & (ENTRIES - 1);
        }
        entries[slot] = kept[i];
    }
    entry_count = count;
    texture_epoch++;
    texture_forget_bindings();
    gx_dirty |= D_TEXTURE | D_KEY;
}

/* The game has used a copy's memory for something else. */
void texture_drop_copy(u64 address) {
    u32 i;
    for (i = 0; i < copy_count; i++) {
        if (copies[i].address == address) {
            draw_flush();
            copies[i].address = ~(u64)0; /* its frame buffer serves a later copy */
            gx_dirty |= D_TEXTURE;
            texture_epoch++;
        }
    }
}

/* Drops every texture and copy: the addresses of another recording mean other things. */
void gxr_forget(void) {
    u32 i;
    for (i = 0; i < ENTRIES; i++) {
        if (entries[i] != NULL) {
            glDeleteTextures(1, &entries[i]->texture.name);
            free(entries[i]);
            entries[i] = NULL;
        }
    }
    for (i = 0; i < copy_count; i++) {
        glDeleteFramebuffers(1, &copies[i].framebuffer);
        glDeleteTextures(1, &copies[i].texture.name);
        if (copies[i].rest != 0) {
            glDeleteTextures(1, &copies[i].rest);
        }
    }
    memset(copies, 0, sizeof(copies));
    entry_count = copy_count = entry_bytes = 0;
    texture_epoch++;
    texture_forget_bindings();
    draw_forget();
}
