/*
 * Headers for the generated SDK bridge (bridge_generated.c) and its hand-written
 * adapters. The bridge is host code: it sees aurora's SDK and the host C library,
 * never the decomp's headers or the game prelude.
 */

#ifndef SKIES_BRIDGE_H
#define SKIES_BRIDGE_H

#include <dolphin/dolphin.h>

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Primitive buffering (gx_draw.c). Bridge code that ends a primitive or changes the
 * vertex layout goes through these, so the bridge sees each primitive's indices
 * before it sets the arrays they reach; the macros route the generated wrappers'
 * calls there.
 */
void skies_gx_end(void);
void skies_gx_set_vtx_desc(GXAttr attr, GXAttrType type);
void skies_gx_clear_vtx_desc(void);
void skies_gx_set_vtx_attr_fmt(GXVtxFmt format, GXAttr attr, GXCompCnt count, GXCompType type, u8 frac);
/* An indexed array; `bound` is how far its memory reaches. */
void skies_gx_array(GXAttr attr, const void *base, u32 bound, u8 stride, bool little_endian);
/* The texture object last loaded into a texture map (gx_objects.c), or NULL. */
const GXTexObj *skies_gx_texture(GXTexMapID id);

#if defined(__vita__) /* some 20,000 calls a frame, nearly all with none open */
extern int skies_primitive_open;
#define GXEnd() (__builtin_expect(skies_primitive_open, 0) ? skies_gx_end() : (void)0)
#else
#define GXEnd skies_gx_end
#endif
#define GXSetVtxDesc skies_gx_set_vtx_desc
#define GXClearVtxDesc skies_gx_clear_vtx_desc
#define GXSetVtxAttrFmt skies_gx_set_vtx_attr_fmt

#endif
