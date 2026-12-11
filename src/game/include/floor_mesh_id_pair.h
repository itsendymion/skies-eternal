/*
 * FloorMeshIdPair: the record at floor_mesh_id_pair.
 * The ids of the two collision meshes the ground and sky surfaces are probed in (word 0 even, word 1 the next id in the runs); +8 the ship's sight index, -1
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto floor_mesh_id_pair itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FLOOR_MESH_ID_PAIR_H
#define SKIES_FLOOR_MESH_ID_PAIR_H

typedef struct FloorMeshIdPair {
    unsigned char pad_00[0x8];
    unsigned int resource_id;
} FloorMeshIdPair;

_Static_assert(__builtin_offsetof(FloorMeshIdPair, resource_id) == 0x8, "floor_mesh_id_pair +0x8");

#endif
