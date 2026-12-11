/*
 * SceneDiffuseOffset: the record at scene_diffuse_offset.
 * The scene's diffuse offset, which material_apply_material_chunk adds to a material's colour
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto scene_diffuse_offset itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SCENE_DIFFUSE_OFFSET_H
#define SKIES_SCENE_DIFFUSE_OFFSET_H

typedef struct SceneDiffuseOffset {
    float x_00;
    float y_04;
    float z_08;
    float w_0C;
} SceneDiffuseOffset;

_Static_assert(__builtin_offsetof(SceneDiffuseOffset, x_00) == 0x0, "scene_diffuse_offset +0x0");
_Static_assert(__builtin_offsetof(SceneDiffuseOffset, y_04) == 0x4, "scene_diffuse_offset +0x4");
_Static_assert(__builtin_offsetof(SceneDiffuseOffset, z_08) == 0x8, "scene_diffuse_offset +0x8");
_Static_assert(__builtin_offsetof(SceneDiffuseOffset, w_0C) == 0xC, "scene_diffuse_offset +0xC");

#endif
