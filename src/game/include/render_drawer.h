/*
 * A chunk model drawer's own record (engine/render: chunk_cpu.c, chunk_gpu.c): the
 * drawer's one simple light (a direction, a colour, an intensity and an ambient
 * level, which the hardware drawers load into two hardware lights) and what its
 * vertex pass last ran over. There are four, simple_light1_drawer, simple_light2_drawer,
 * bank1_drawer and bank2_drawer. Host layout: the two pointers are host pointers.
 */

#ifndef SKIES_RENDER_DRAWER_H
#define SKIES_RENDER_DRAWER_H

typedef struct DrawerState {
    float direction[3];
    float negative_gain;    /* minus the light's intensity */
    float ambient_gain;
    float unknown14;
    float red, green, blue; /* the light's colour */
    float unknown24;
    unsigned int count;     /* the vertex pass: vertices in the last chunk */
    const float *source;
    float *destination;
} DrawerState;

_Static_assert(__builtin_offsetof(DrawerState, count) == 0x28, "the vertex pass's words follow the light's 0x28 bytes");

#endif
