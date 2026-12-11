/*
 * SceneLights: the record at scene_lights.
 * The scene's twelve light records (scene_light.c)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto scene_lights itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SCENE_LIGHTS_H
#define SKIES_SCENE_LIGHTS_H

typedef struct SceneLights {
    unsigned char pad_00[0x54];
    int enable;
    unsigned char pad_58[0x14];
    float scale;
    float scale_70;
    float scale_74;
    unsigned char pad_78[0x8];
    unsigned char view[64];
} SceneLights;

_Static_assert(__builtin_offsetof(SceneLights, enable) == 0x54, "scene_lights +0x54");
_Static_assert(__builtin_offsetof(SceneLights, scale) == 0x6C, "scene_lights +0x6C");
_Static_assert(__builtin_offsetof(SceneLights, scale_70) == 0x70, "scene_lights +0x70");
_Static_assert(__builtin_offsetof(SceneLights, scale_74) == 0x74, "scene_lights +0x74");
_Static_assert(__builtin_offsetof(SceneLights, view) == 0x80, "scene_lights +0x80");

#endif
