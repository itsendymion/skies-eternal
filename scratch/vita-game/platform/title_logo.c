/* The Eternal title logo (src/features/logo/title_logo.cpp). The Vita has no PNG reader in the build, and draws the
 * logo 521 pixels wide, so runtime.py stores its art decoded and at that size. */
#include <dolphin/gx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const unsigned char vita_title_logo[];
extern const unsigned short vita_title_logo_size[2];

void skies_gx_textures_unknown(void); /* src/sdk/gx_objects.c */

static int enabled = 1;
static unsigned char *volatile early; /* the opening movie's pictures, once they are read (vita_read_intro) */
static float scale = 0.75f; /* kDefaultScale there */

void skies_title_logo_legacy(void) { enabled = 0; }
int skies_title_logo_enabled(void) { return enabled; }
int skies_title_logo_ready(void) { return enabled; }
float skies_title_logo_scale(void) { return scale; }
float skies_title_logo_shift(void) { return 0.5f - 1444.0f / 2784.0f; } /* kEternalCentreU there */

int skies_title_logo_set_scale(const char *text) {
    const float value = strtof(text, NULL);
    if (!(value >= 0.25f && value <= 1.5f)) {
        return 0;
    }
    scale = value;
    return 1;
}

void skies_title_logo_bind(void) {
    static GXTexObj texture;
    if (early != NULL) { /* the opening movie is over */
        free(early);
        early = NULL;
    }
    GXInitTexObj(&texture, (void *)vita_title_logo, vita_title_logo_size[0], vita_title_logo_size[1], GX_TF_RGBA8_PC, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texture, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texture, GX_TEXMAP0);
    skies_gx_textures_unknown(); /* the atlas is no longer in map 0, so the next sprite loads it again */
}

/* The opening movie's logo (src/features/logo/intro_logo.cpp) asks for its PNGs: here each is "ART" and its number in
 * app0:intro.bin, which runtime.py fills with the pictures decoded and at the size the Vita shows. The movie asks in the
 * frame its first letter flies in, and the card would stop it there for most of a second, so a thread reads the file as
 * the game starts. Its bytes are kept until the title screen. Without the file (a program sent on its own) the movie
 * keeps the game's logo. No other PNG can be read. */
int vita_read_intro(unsigned size, void *arguments) {
    FILE *f;
    long length;
    unsigned char *bytes;
    (void)size, (void)arguments;
    if ((f = fopen("app0:intro.bin", "rb")) != NULL) {
        if (fseek(f, 0, SEEK_END) == 0 && (length = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0 && (bytes = malloc((size_t)length)) != NULL) {
            if (fread(bytes, 1, (size_t)length, f) == (size_t)length) {
                __sync_synchronize();
                early = bytes;
            } else {
                free(bytes);
            }
        }
        fclose(f);
    }
    return 0;
}

unsigned char *skies_png_rgba(const unsigned char *png, unsigned long size, unsigned *width, unsigned *height) {
    unsigned head[3];
    unsigned char *pixels = NULL, *const all = early;
    size_t bytes;
    FILE *f;
    if (size != 4 || memcmp(png, "ART", 3) != 0) {
        return NULL;
    }
    if (all != NULL) {
        memcpy(head, all + 8 + 12 * (png[3] - '0'), sizeof(head));
        bytes = (size_t)head[0] * head[1] * 4;
        if ((pixels = malloc(bytes)) != NULL) {
            memcpy(pixels, all + head[2], bytes);
        }
    } else {
        if ((f = fopen("app0:intro.bin", "rb")) == NULL) {
            return NULL;
        }
        if (fseek(f, 8 + 12 * (png[3] - '0'), SEEK_SET) == 0 && fread(head, 4, 3, f) == 3 && fseek(f, (long)head[2], SEEK_SET) == 0 &&
            (pixels = malloc(bytes = (size_t)head[0] * head[1] * 4)) != NULL && fread(pixels, 1, bytes, f) != bytes) {
            free(pixels);
            pixels = NULL;
        }
        fclose(f);
    }
    if (pixels != NULL) {
        *width = head[0], *height = head[1];
    }
    return pixels;
}

/* No smaller levels: the pictures are already the size the screen shows. */
unsigned char *skies_rgba_texture(void *object, unsigned char *pixels, unsigned width, unsigned height) {
    GXInitTexObj(object, pixels, (u16)width, (u16)height, GX_TF_RGBA8_PC, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(object, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return pixels;
}
