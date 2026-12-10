/*
 * The textured effect quad effect_quad_init initialises and effect_quad_draw draws (0x88 retail
 * bytes), at its host layout. It is a host record: the texture list (+0x00) goes to
 * render_texture_select_list as a host pointer, and the vertex, colour and coordinate pointers
 * (retail +0x54, +0x58, +0x5C) point at the quad's own inline arrays. The host layout
 * is the one effect_quad_draw's view declares and surface_trail_spawner_task and footprint_quad_task build on:
 * the 8-byte texture pointer puts the inline arrays at host +0x08 and the 8-byte
 * array pointers at host +0x58, +0x60 and +0x68, so the count, translation, rotation
 * words and scale sit 0x10 bytes later than retail (host +0x70 .. +0x98).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Plain C types only.
 */

#ifndef SKIES_OVERRIDE_EFFECT_QUAD_H
#define SKIES_OVERRIDE_EFFECT_QUAD_H

typedef struct EffectQuadVec {
    float x;
    float y;
    float z;
} EffectQuadVec;

typedef struct EffectQuadTexCoord {
    unsigned short s;
    unsigned short t;
} EffectQuadTexCoord;

typedef struct EffectQuad {
    void *texture_00;               /* texture list, a host pointer (render_texture_select_list) */
    EffectQuadVec positions_04[4];
    unsigned int colors_34[4];
    EffectQuadTexCoord coords_44[4];
    EffectQuadVec *positions_54;
    unsigned int *colors_58;
    EffectQuadTexCoord *coords_5C;
    int count_60;
    EffectQuadVec translate_64;
    unsigned int rotation_70;
    unsigned int rotation_74;
    unsigned int rotation_78;
    EffectQuadVec scale_7C;
} EffectQuad;

_Static_assert(__builtin_offsetof(EffectQuad, positions_04) == 0x08, "inline vertices at host +0x08");
_Static_assert(__builtin_offsetof(EffectQuad, positions_54) == 0x58, "effect_quad_draw's positions_54 at host +0x58");
_Static_assert(__builtin_offsetof(EffectQuad, colors_58) == 0x60, "effect_quad_draw's colors_58 at host +0x60");
_Static_assert(__builtin_offsetof(EffectQuad, coords_5C) == 0x68, "effect_quad_draw's coords_5C at host +0x68");
_Static_assert(__builtin_offsetof(EffectQuad, count_60) == 0x70, "effect_quad_draw's count_60 at host +0x70");
_Static_assert(__builtin_offsetof(EffectQuad, translate_64) == 0x74, "effect_quad_draw's translate_x_64 at host +0x74");
_Static_assert(__builtin_offsetof(EffectQuad, rotation_70) == 0x80, "effect_quad_draw's value_70 at host +0x80");
_Static_assert(__builtin_offsetof(EffectQuad, scale_7C) == 0x8C, "effect_quad_draw's scale_x_7C at host +0x8C");
_Static_assert(sizeof(EffectQuad) == 0x98, "the host quad is 0x98 bytes (retail 0x88)");

#endif
