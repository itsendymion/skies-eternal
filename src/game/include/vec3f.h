/*
 * Three floats, x y z: the vector type the decomp's units each declared for themselves
 * (decision 0035: one shared type per record).
 */

#ifndef SKIES_VEC3F_H
#define SKIES_VEC3F_H

typedef struct Vec3f {
    float x;
    float y;
    float z;
} Vec3f;

#endif
