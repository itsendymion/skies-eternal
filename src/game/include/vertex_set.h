/*
 * A model's vertex set (vertex_set_build): the copy of a Ninja object tree's vertex
 * positions that the wave effect (vertex_set_advance_wave, vertex_set_move_along_waves) and the projection effect
 * (vertex_set_run_projection, vertex_set_run_second_projection) work on, built for an actor by effect_cmd_vertex_projection, effect_cmd_vertex_second_projection
 * and light_effect_record_create and kept at actor +0x25C.
 *
 * It is one heap block in retail layout, which the units build and index by retail
 * offsets: a 0x50-byte header, then one 0xC-byte record per vertex list of the tree,
 * then one 0x1C-byte entry per vertex. Its two address slots and the records' hold
 * guest addresses (guest.h): the header's tree at +0x48 and records at +0x4C, each
 * record's first vertex chunk (in the model file) and its first entry (in this block).
 *
 * The tree is a relocated model file's (model_data.h): 0x34-byte Ninja objects with
 * their model, child and sibling at +0x04, +0x2C and +0x30, and each model's vertex
 * list at +0x00, all guest addresses. A vertex list is in host order as 32-bit words,
 * so a chunk header's fields come from its words: the size in words from the first
 * word's high half, the type from its low byte, the vertex count from the second
 * word's high half, where retail reads big-endian halfwords.
 *
 * Only plain C types here: overrides include it with their own typedefs.
 */

#ifndef SKIES_OVERRIDE_VERTEX_SET_H
#define SKIES_OVERRIDE_VERTEX_SET_H

#include "guest.h"

typedef struct VertexSetRecord {
    GuestPtr chunk_00;   /* the vertex list's first chunk with vertices (ninja_find_first_vertex_chunk) */
    GuestPtr entries_04; /* its first 0x1C-byte entry in the set */
    int count_08;        /* vertices the projection reached this frame (vertex_set_projection_walk) */
} VertexSetRecord;

_Static_assert(sizeof(VertexSetRecord) == 0xC, "a vertex set record is 0xC bytes");

typedef struct VertexSetNode {
    unsigned int flags_00;
    GuestPtr model_04;
    float translation_08[3];
    int rotation_14[3];
    float scale_20[3];
    GuestPtr child_2C;
    GuestPtr sibling_30;
} VertexSetNode;

_Static_assert(sizeof(VertexSetNode) == 0x34, "a Ninja object is 0x34 bytes");

#define VERTEX_SET_HEADER 0x50
#define VERTEX_SET_ENTRY 0x1C

/* The node's model's vertex list, or 0 for none. */
static inline void *vertex_set_list(const VertexSetNode *node)
{
    return HOST(*(const GuestPtr *)HOST(node->model_04));
}

static inline unsigned int vertex_chunk_size(const void *chunk)
{
    return *(const unsigned int *)chunk >> 16;
}

static inline unsigned int vertex_chunk_type(const void *chunk)
{
    return *(const unsigned int *)chunk & 0xFF;
}

/* The vertex count, in the word after the header. */
static inline unsigned int vertex_chunk_count(const void *chunk)
{
    return ((const unsigned int *)chunk)[1] >> 16;
}

#endif
