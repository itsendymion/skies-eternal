/* The GX calls whose adapters live with a look runtime.py leaves out (cel_shade.cpp, god_rays.cpp,
 * real_clouds.cpp, gx_copy.cpp): each as that source has it when the look is off. */
#include <dolphin/gx.h>

void skies_gx_end(void); /* src/sdk/gx_draw.c */
const void *skies_widescreen_projection(const void *mtx, int type);

void fn_8024E938(int left, int top, int width, int height) {
    skies_gx_end();
    GXSetTexCopySrc((u16)left, (u16)top, (u16)width, (u16)height);
}
void fn_8024EA04(int width, int height, GXTexFmt format, int mipmap) {
    skies_gx_end();
    GXSetTexCopyDst((u16)width, (u16)height, format, (GXBool)mipmap);
}
void fn_8024EEE8(GXColor colour, u32 depth) {
    skies_gx_end();
    GXSetCopyClear(colour, depth);
}
void fn_8024F194(void *dest, int clear) {
    skies_gx_end();
    GXCopyDisp(dest, (GXBool)clear);
}
int vita_light_held(const GXLightObj *light, u32 id); /* gx_texture_vita.cpp */
void fn_8024F838(GXLightObj *light, GXLightID id) {
    skies_gx_end();
    if (!vita_light_held(light, id)) {
        GXLoadLightObjImm(light, id);
    }
}
void fn_802517A8(GXFogType type, f32 start, f32 end, f32 near, f32 far, GXColor colour) {
    skies_gx_end();
    GXSetFog(type, start, end, near, far, colour);
}
void fn_80251B04(int compare, GXCompare func, int update) {
    skies_gx_end();
    GXSetZMode((GXBool)compare, func, (GXBool)update);
}
void vita_projection_set(void);
void fn_80251F8C(const void *mtx, GXProjectionType type) {
    skies_gx_end();
    GXSetProjection(skies_widescreen_projection(mtx, type), type);
    vita_projection_set(); /* for vita_strips_off_screen (gx_texture_vita.cpp) */
}
void fn_8025228C(f32 left, f32 top, f32 width, f32 height, f32 near, f32 far, u32 field) {
    skies_gx_end();
    GXSetViewportJitter(left, top, width, height, near, far, field);
}
void fn_80252390(f32 left, f32 top, f32 width, f32 height, f32 near, f32 far) {
    skies_gx_end();
    GXSetViewport(left, top, width, height, near, far);
}
