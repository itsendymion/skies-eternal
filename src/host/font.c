/*
 * The console's ROM font (plan section 3, "The console font is not on the disc").
 *
 * Boot loads the IPL ROM font with OSLoadFont (text_setup_console_font), and the glyph drawer
 * text_draw_queued_character renders characters with OSGetFontTexel until the game's own font
 * (FontData.US) is loaded. The ROM is not on the disc, so the player may supply the
 * Western font region as Dolphin dumps it (font_western.bin: the Yay0-compressed
 * font the SDK reads from ROM offset 0x1FCF00). It is decoded once at startup into
 * host memory. A player who has none gets Dolphin's free stand-in, built into the
 * port (assets/font: Droid Sans in the IPL font's layout, Apache License 2.0).
 *
 * This SDK keeps the decoded sheets at two bits per pixel (the game allocates
 * 0x10120 bytes for the ANSI font) and expands each glyph to I4 when it renders it.
 * The game never reads the font data itself, and frees its buffer once FontData.US
 * is loaded, so OSLoadFont leaves that buffer alone and the glyphs come from the
 * host copy.
 *
 * Decode follows the decomp's fn_80234CE4 and GetFontCode its fn_80234B48 (ANSI
 * half). OSLoadFont and OSGetFontTexel are assembly in the decomp; they follow the
 * SDK's OSFont.c, with the destination layout ScreenReport (fn_80233F6C, from
 * OSFatal.c) reads: I4 8x8 tiles, `stride` units of 4 pixels per row of tiles.
 */

#include "platform.h"

#include <dolphin/types.h>

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

#include <stdlib.h>
#include <string.h>

#define MODULE "skies::font"
#define ENCODE_ANSI 0

/* OSFontHeader, read from the decoded font's big-endian header. */
typedef struct FontHeader {
    u16 font_type;
    u16 first_char;
    u16 last_char;
    u16 inval_char;
    u16 ascent;
    u16 descent;
    u16 width;
    u16 leading;
    u16 cell_width;
    u16 cell_height;
    u32 sheet_size;
    u16 sheet_format;
    u16 sheet_column;
    u16 sheet_row;
    u16 sheet_width;
    u16 sheet_height;
    u16 width_table;
    u32 sheet_image;
    u32 sheet_full_size;
    u8 color[4];
} FontHeader;

#define HEADER_SIZE 0x30

static u8 *font;
static u32 font_size;
static FontHeader header;

static u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Yay0, as fn_80234CE4 expands it, with bounds on both sides. */
static u8 *decode(const u8 *source, size_t source_size, u32 *out_size) {
    u32 size, link_offset, literal_offset, code_offset = 16, bits = 0, code = 0, out = 0;
    u8 *destination;

    if (source_size < 16 || memcmp(source, "Yay0", 4) != 0) {
        return NULL;
    }
    size = be32(source + 4);
    link_offset = be32(source + 8);
    literal_offset = be32(source + 12);
    if (size == 0 || size > 0x200000 || link_offset > source_size || literal_offset > source_size) {
        return NULL;
    }
    destination = malloc(size);
    if (destination == NULL) {
        return NULL;
    }
    while (out < size) {
        if (bits == 0) {
            if (code_offset + 4 > source_size) {
                goto corrupt;
            }
            code = be32(source + code_offset);
            code_offset += 4;
            bits = 32;
        }
        if (code & 0x80000000u) {
            if (literal_offset >= source_size) {
                goto corrupt;
            }
            destination[out++] = source[literal_offset++];
        } else {
            u32 link, back, count;
            if (link_offset + 2 > source_size) {
                goto corrupt;
            }
            link = be16(source + link_offset);
            link_offset += 2;
            back = link & 0x0FFF;
            count = link >> 12;
            if (count == 0) {
                if (literal_offset >= source_size) {
                    goto corrupt;
                }
                count = source[literal_offset++] + 0x12u;
            } else {
                count += 2;
            }
            if (back + 1 > out) {
                goto corrupt;
            }
            for (; count > 0 && out < size; --count, ++out) {
                destination[out] = destination[out - back - 1];
            }
        }
        code <<= 1;
        bits--;
    }
    *out_size = size;
    return destination;

corrupt:
    free(destination);
    return NULL;
}

static int read_header(const u8 *data, u32 size, FontHeader *h) {
    if (size < HEADER_SIZE) {
        return 0;
    }
    h->font_type = be16(data + 0x00);
    h->first_char = be16(data + 0x02);
    h->last_char = be16(data + 0x04);
    h->inval_char = be16(data + 0x06);
    h->ascent = be16(data + 0x08);
    h->descent = be16(data + 0x0A);
    h->width = be16(data + 0x0C);
    h->leading = be16(data + 0x0E);
    h->cell_width = be16(data + 0x10);
    h->cell_height = be16(data + 0x12);
    h->sheet_size = be32(data + 0x14);
    h->sheet_format = be16(data + 0x18);
    h->sheet_column = be16(data + 0x1A);
    h->sheet_row = be16(data + 0x1C);
    h->sheet_width = be16(data + 0x1E);
    h->sheet_height = be16(data + 0x20);
    h->width_table = be16(data + 0x22);
    h->sheet_image = be32(data + 0x24);
    h->sheet_full_size = be32(data + 0x28);
    memcpy(h->color, data + 0x2C, 4);

    /* What OSGetFontTexel relies on: whole tiles, glyphs inside their sheet, and the
     * width table and every 2-bit sheet inside the data. */
    if (h->cell_width == 0 || h->cell_height == 0 || h->sheet_column == 0 || h->sheet_row == 0 ||
        h->sheet_width % 8 != 0 || h->sheet_height % 8 != 0 ||
        (u32)h->sheet_column * h->cell_width > h->sheet_width || (u32)h->sheet_row * h->cell_height > h->sheet_height) {
        return 0;
    }
    if (h->width_table + 0x100u > size || h->sheet_image >= size) {
        return 0;
    }
    return 1;
}

/* GetFontCode, ANSI half (fn_80234B48). */
static u32 font_code(u16 code) { return code > 0x20 && code <= 0xFF ? code - 0x20u : 0; }

/* The glyph count the decoded data has room for. */
static u32 capacity(const FontHeader *h, u32 size) {
    u32 sheet_bytes = (u32)h->sheet_width * h->sheet_height / 4;
    u32 sheets = (size - h->sheet_image) / sheet_bytes;
    return sheets * h->sheet_column * h->sheet_row;
}

static u32 glyph_capacity(void) { return capacity(&header, font_size); }

/* Decodes and checks a font file's bytes; on success the decoded font is stored in
 * *out_font, its size in *out_size and its header in *out_header. `name` is for the log. */
static int decode_font(const void *file, size_t size, const char *name, u8 **out_font, u32 *out_size,
                       FontHeader *out_header) {
    u8 *decoded;
    u32 decoded_size = 0;
    FontHeader h = {0};

    decoded = decode(file, size, &decoded_size);
    if (decoded == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s is not a Yay0-compressed IPL font", name);
        return 0;
    }
    if (!read_header(decoded, decoded_size, &h) || capacity(&h, decoded_size) <= font_code(0xFF)) {
        skies_log(SKIES_LOG_ERROR, MODULE,
                  "%s does not decode to a font the port can read (%u bytes; cells %ux%u, sheets %ux%u with "
                  "%ux%u cells, image at 0x%X, widths at 0x%X)",
                  name, decoded_size, h.cell_width, h.cell_height, h.sheet_width, h.sheet_height, h.sheet_column,
                  h.sheet_row, h.sheet_image, h.width_table);
        free(decoded);
        return 0;
    }
    *out_font = decoded;
    *out_size = decoded_size;
    *out_header = h;
    return 1;
}

static int load_bytes(const void *file, size_t size, const char *name) {
    u8 *decoded = NULL;
    u32 decoded_size = 0;
    FontHeader h = {0};

    if (!decode_font(file, size, name, &decoded, &decoded_size, &h)) {
        return 0;
    }
    free(font);
    font = decoded;
    font_size = decoded_size;
    header = h;
    skies_log(SKIES_LOG_INFO, MODULE, "loaded %s: %u bytes, %ux%u cells, %u glyphs", name, decoded_size,
              h.cell_width, h.cell_height, glyph_capacity());
    return 1;
}

int skies_font_load(const char *path) {
    size_t size = 0;
    void *file = SDL_LoadFile(path, &size);
    int loaded;

    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "could not read %s: %s", path, SDL_GetError());
        return 0;
    }
    loaded = load_bytes(file, size, path);
    SDL_free(file);
    return loaded;
}

/* Dolphin's free font_western.bin (assets/font), compiled in by cmake/EmbedFile.cmake. */
extern const unsigned char skies_free_font_bin[];
extern const unsigned long skies_free_font_bin_size;

int skies_font_load_builtin(void) {
    return load_bytes(skies_free_font_bin, skies_free_font_bin_size, "the built-in font (Droid Sans, from Dolphin)");
}

int skies_font_check(const char *path) {
    size_t size = 0;
    void *file = SDL_LoadFile(path, &size);
    u8 *decoded = NULL;
    u32 decoded_size = 0;
    FontHeader h = {0};
    int good;

    if (file == NULL) {
        return 0;
    }
    good = decode_font(file, size, path, &decoded, &decoded_size, &h);
    SDL_free(file);
    free(decoded);
    return good;
}

/* OSGetFontEncode: the USA console's encoding. */
u16 fn_80234E58(void) { return ENCODE_ANSI; }

/* OSLoadFont. The font was decoded at startup (skies_font_load). */
u32 fn_80234F3C(void *font_data, void *tmp) {
    (void)font_data;
    (void)tmp;
    if (font == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "OSLoadFont: no font was loaded at startup");
        skies_exit(1);
    }
    return font_size;
}

/* The 2-bit pixel (x, y) of a sheet whose I4 form would be tiled 8x8: each byte of
 * the 2-bit sheet expands to two I4 bytes, high bits first (the SDK's
 * ExpandFontSheet), so I4 byte b lives in byte b / 2. */
static u32 sheet_pixel(const u8 *sheet, u32 x, u32 y) {
    u32 i4 = ((y / 8) * (header.sheet_width / 8u) + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2;
    u32 shift = 6 - 2 * ((i4 & 1) * 2 + (x & 1));
    return (sheet[i4 / 2] >> shift) & 3;
}

/* OSGetFontTexel: renders the next character of `string` into the I4 `image` at
 * pixel column `pos`, `stride` 4-pixel units wide, and returns the rest of the
 * string. */
const char *fn_80235270(const char *string, void *image, s32 pos, s32 stride, s32 *width) {
    u8 *dst = image;
    u32 code, glyph, per_sheet, sheet_bytes, column, row, x, y;
    const u8 *sheet;

    code = (u8)*string;
    if (code == 0 || font == NULL) {
        return string;
    }
    string++;
    glyph = font_code((u16)code); /* below glyph_capacity(), checked at load */

    per_sheet = (u32)header.sheet_column * header.sheet_row;
    sheet_bytes = (u32)header.sheet_width * header.sheet_height / 4;
    sheet = font + header.sheet_image + (glyph / per_sheet) * sheet_bytes;
    column = (glyph % per_sheet) % header.sheet_column * header.cell_width;
    row = (glyph % per_sheet) / header.sheet_column * header.cell_height;

    for (y = 0; y < header.cell_height; ++y) {
        for (x = 0; x < header.cell_width; ++x) {
            u32 value = header.color[sheet_pixel(sheet, column + x, row + y)];
            u32 px = (u32)pos + x;
            u8 *out = dst + (y / 8) * (u32)stride * 16 + (px / 8) * 32 + (y % 8) * 4 + (px % 8) / 2;
            if (px & 1) {
                *out = (u8)((*out & 0xF0) | (value & 0x0F));
            } else {
                *out = (u8)((*out & 0x0F) | (value & 0xF0));
            }
        }
    }
    if (width != NULL) {
        *width = font[header.width_table + glyph];
    }
    return string;
}
