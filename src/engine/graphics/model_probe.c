/*
 * model_probe: questions asked of a model file's node tree and ground grid.
 *
 * The model file keeps its retail layout (model_load_relocate_mld, model_data.h), so a node's
 * mesh, child and sibling and a grid's tables are guest addresses read with HOST()
 * (decision 0008; porting rules, "ABI and data assumptions to preserve now").
 *
 * 0x801D24D0, 0x801D25DC: a node tree's matrices, stored in its meshes and used to
 *   map a point.
 * 0x801D289C to 0x801D29CC, 0x801D48BC: is a point inside a triangle, seen along
 *   one axis.
 * 0x801D2A64 to 0x801D3360: a segment or a point against the collision triangles of
 *   a node tree.
 * 0x801D3574 to 0x801D3BC8: the ground triangle under a point, from the grid.
 * 0x801D3E58 to 0x801D44B0: where a move from one point to another crosses a
 *   triangle's edges, and that edge (the field's wall slide, collision_push_scan_core).
 *
 * The node, mesh and hit records still have one copy for each family of functions
 * where those name the fields differently.
 */

#include "guest.h"
#include "vec3f.h"

typedef signed short s16;

typedef signed int s32;
typedef float f32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef f32 Matrix4x4[4][4];

typedef struct MatrixNode {
    GuestPtr value_00;
    s16 field_04;
    s16 selector_06;
    Vec3f position_08;
    s32 rotation_14[3];
    Vec3f scale_20;
    GuestPtr child_2C;
    GuestPtr next_30;
} MatrixNode;

typedef struct Plane {
    Vec3f point;
    Vec3f normal;
} Plane;

typedef struct MeshIndex {
    u16 vertex;
    s16 flags;
} MeshIndex;

typedef struct MeshNode {
    Vec3f centre_00;
    f32 radius2_0C;
    GuestPtr vertices_10;
    s32 strips_14;
    char pad_18[0x40];
    u16 strip_58[1];
} MeshNode;

typedef struct SceneNode {
    GuestPtr mesh_00;
    u16 pad_04;
    s16 id_06;
    Vec3f translation_08;
    Vec3f rotation_14;
    Vec3f scale_20;
    GuestPtr child_2C;
    GuestPtr next_30;
} SceneNode;

typedef struct HitRecord {
    Vec3f v0_00;
    Vec3f v1_0C;
    Vec3f v2_18;
    u16 flags_24;
    char pad_26[0xC];
    u16 id_32;
} HitRecord;

typedef struct PointXZ {
    f32 x;
    f32 y;
} PointXZ;

typedef struct StripCorner {
    u16 index;
    s16 flag;
} StripCorner;

typedef struct CollisionMesh {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    f32 radius_0C;
    GuestPtr vertices_10;
    s32 strip_count_14;
    u8 pad_18[0x40];
    u16 strips_58[1];
} CollisionMesh;

typedef struct TriangleHit {
    Vec3f first_00;
    Vec3f second_0C;
    Vec3f third_18;
    u16 flag_24;
    u8 pad_26[0xC];
    s16 selector_32;
} TriangleHit;

typedef struct CollisionNode {
    GuestPtr mesh_00;
    s16 field_04;
    s16 selector_06;
    Vec3f position_08;
    s32 rotation_14[3];
    Vec3f scale_20;
    GuestPtr child_2C;
    GuestPtr next_30;
} CollisionNode;

typedef struct GridCorner {
    u16 vertex_00;
    s16 flags_02;
} GridCorner;

typedef struct GridMesh {
    Vec3f origin_00;
    GuestPtr vertices_0C;
    GuestPtr corners_10;
    u8 pad_14[4];
} GridMesh;

typedef struct GridReference {
    s16 mesh_00;
    s16 corner_02;
} GridReference;

typedef struct GridCell {
    s32 count_00;
    GuestPtr refs_04;
} GridCell;

typedef struct GroundGrid {
    GuestPtr meshes_00;
    GuestPtr cells_04;
    f32 origin_x_08;
    f32 origin_z_0C;
    s16 columns_10;
    s16 rows_12;
    s16 cell_width_14;
    s16 cell_depth_16;
} GroundGrid;

typedef struct GroundHit {
    Vec3f corners_00[3];
    u16 flags_24;
} GroundHit;

typedef struct GridFace {
    u16 vertex_00;
    u8 pad_02[2];
    u16 vertex_04;
    u8 pad_06[2];
    u16 vertex_08;
    s16 flags_0A;
} GridFace;

typedef struct GridFaceMesh {
    Vec3f origin_00;
    GuestPtr vertices_0C;
    GuestPtr faces_10;
    u8 pad_14[4];
} GridFaceMesh;

typedef struct GridFaceReference {
    s16 mesh_00;
    s16 face_02;
} GridFaceReference;

typedef struct Segment {
    Vec3f start;
    Vec3f end;
} Segment;

typedef struct Line { Vec3f start, delta; } Line;

_Static_assert(sizeof(MatrixNode) == 0x34, "nodes keep their retail 0x34 bytes");
_Static_assert(__builtin_offsetof(MeshNode, strip_58) == 0x58, "meshes keep their retail layout");
_Static_assert(sizeof(SceneNode) == 0x34, "nodes keep their retail 0x34 bytes");
_Static_assert(__builtin_offsetof(CollisionMesh, strips_58) == 0x58, "meshes keep their retail layout");
_Static_assert(sizeof(CollisionNode) == 0x34, "nodes keep their retail 0x34 bytes");
_Static_assert(sizeof(GridMesh) == 0x18, "grid meshes keep their retail 0x18 bytes");
_Static_assert(sizeof(GridCell) == 0x8, "grid cells keep their retail 8 bytes");
_Static_assert(sizeof(GroundGrid) == 0x18, "the grid header keeps its retail layout");
_Static_assert(sizeof(GridFaceMesh) == 0x18, "grid meshes keep their retail 0x18 bytes");

extern const f32 lbl_8034BDB0;

extern double __fabs(double value);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 geometry_closest_points_of_lines(Line *line, Line *edge, Vec3f *point, Vec3f *unused);
extern f32 geometry_parallel_planes_distance(const Plane *first, const Plane *second, Vec3f *out);
extern void geometry_three_point_normal(const Vec3f *a, const Vec3f *b, const Vec3f *c, Vec3f *normal);
extern void render_matrix_transform_point(void *matrix, const Vec3f *source, Vec3f *destination);
extern void render_matrix_transform_direction(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_copy_current_out(Matrix4x4 matrix);
extern f32 vector_dot_product(const Vec3f *first, const Vec3f *second);
extern s32 render_matrix_invert(void *matrix);
extern s32 render_matrix_push_copy(void *source);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_set_identity(void *matrix);
extern s32 render_matrix_pop(void);
extern s32 render_matrix_push(void);
extern void render_matrix_current_rotate_euler(s32 *rotation, s32 repeat_z);
extern void render_matrix_current_scale(Vec3f *scale);
extern void render_matrix_current_translate(Vec3f *position);

s32 model_probe_map_point(Vec3f *output, Vec3f *input, MatrixNode *node, s16 *selector);
void model_probe_store_matrices(MatrixNode *node);
s32 triangle_contains_point_along_x(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c);
s32 triangle_contains_point_along_z(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c);
s32 triangle_contains_point_from_above(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c);
s32 model_probe_segment(Vec3f *point_out, const Vec3f *segment, SceneNode *node, HitRecord *hit_out);
s32 model_probe_triangle_at_or_below(Vec3f *input, CollisionNode *node, TriangleHit *hit);
s32 model_probe_triangle_under(Vec3f *input, CollisionNode *node, TriangleHit *hit);
s32 ground_grid_nearest_triangle(Vec3f *position, GroundGrid *grid, GroundHit *hit);
s32 ground_grid_triangle_at_or_below(Vec3f *position, GroundGrid *grid, GroundHit *hit);
s32 ground_grid_triangle_under(Vec3f *position, GroundGrid *grid, GroundHit *hit);
void triangle_edge_segment( Segment* segment, s32 index, Vec3f* points);
s32 triangle_move_crossing_with_slide(Vec3f *result, Vec3f *start, Vec3f *end, Vec3f points[3]);
int triangle_move_crossed_edge(Vec3f *result, Vec3f *start, Vec3f *end, Vec3f points[3]);
s32 triangle_contains_xz(PointXZ *query, Vec3f *a, Vec3f *b, Vec3f *c);

/* --- 0x801D24D0: map a point through a node tree's matrix for a selector --- */

/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld,
 * model_data.h): a node's mesh, child and sibling are guest addresses
 * (model_file_relocate_block_tree), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Applies the node's transform; when the node's selector is the caller's
 * (selector[25]) and it has a mesh, loads the mesh's stored matrix (+0x18,
 * render_matrix_push_copy), maps the input through the current matrix and back out through the
 * stack into `output`. Recurses into the child, then, after restoring the matrix,
 * the sibling, until found.
 */

s32 model_probe_map_point(Vec3f *output, Vec3f *input,
                MatrixNode *node, s16 *selector) {
    Vec3f transformed;
    s32 found;

    found = 0;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&node->position_08);
    render_matrix_current_rotate_euler(node->rotation_14, 0);
    render_matrix_current_scale(&node->scale_20);

    if (selector[25] == node->selector_06) {
        if (node->value_00 != 0) {
            render_matrix_push_copy((char *)HOST(node->value_00) + 0x18);
            render_matrix_invert(0);
            render_matrix_transform_point(0, input, &transformed);
            render_matrix_pop();
            render_matrix_transform_point(0, &transformed, output);
            found = 1;
        }
    }

    if (found == 0 && node->child_2C != 0) {
        found = model_probe_map_point(output, input, (MatrixNode *)HOST(node->child_2C), selector);
    }

    render_matrix_pop();

    if (found == 0 && node->next_30 != 0) {
        found = model_probe_map_point(output, input, (MatrixNode *)HOST(node->next_30), selector);
    }

    return found;
}

/* --- 0x801D25DC: store a node tree's matrices in its meshes --- */

/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld, model_data.h): a
 * node's mesh, child and sibling are guest addresses (model_file_relocate_block_tree), read with
 * HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Applies the node's transform and stores the current matrix in its mesh at +0x18
 * (render_matrix_copy_current_out), then recurses into the child and, after restoring the matrix, the
 * sibling.
 */

void model_probe_store_matrices(MatrixNode *node) {
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&node->position_08);
    render_matrix_current_rotate_euler(node->rotation_14, 0);
    render_matrix_current_scale(&node->scale_20);

    if (node->value_00 != 0) {
        render_matrix_copy_current_out((void *)((char *)HOST(node->value_00) + 0x18));
    }

    if (node->child_2C != 0) {
        model_probe_store_matrices((MatrixNode *)HOST(node->child_2C));
    }

    render_matrix_pop();

    if (node->next_30 != 0) {
        model_probe_store_matrices((MatrixNode *)HOST(node->next_30));
    }
}

/* --- 0x801D289C: is the point inside the triangle, seen along X --- */

/* GC/1.3 default flags plus `-opt nopropagation`. */

/* Shared -0.001f area tolerance (.sdata2). */

/*
 * Oriented YZ point-in-triangle test. The vertices are translated by the
 * query point; the triangle is rejected when the signed area of an edge
 * (a,b), (b,c) or (c,a) falls below the negative tolerance. Each edge
 * u->v forms `uv = u.y * v.z` and `vu = v.y * u.z` and tests `vu - uv`.
 */
s32 triangle_contains_point_along_x(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c)
{
    f32 by;
    f32 bz;
    f32 ay;
    f32 az;
    f32 qy;
    f32 qz;
    f32 cy;
    f32 cz;
    f32 ab;
    f32 ba;
    f32 bc;
    f32 cb;
    f32 ca;
    f32 ac;

    qy = query->y;
    ay = a->y - qy;
    by = b->y - qy;
    qz = query->z;
    bz = b->z - qz;
    az = a->z - qz;
    ab = ay * bz;
    ba = by * az;
    if (lbl_8034BDB0 > ba - ab) {
        return 0;
    }

    cy = c->y - qy;
    cz = c->z - qz;
    bc = by * cz;
    cb = cy * bz;
    if (lbl_8034BDB0 > cb - bc) {
        return 0;
    }

    ca = cy * az;
    ac = ay * cz;
    return !(lbl_8034BDB0 > ac - ca);
}

/* --- 0x801D2934: is the point inside the triangle, seen along Z --- */

/* GC/1.3 default flags plus `-opt nopropagation`. */

/* Shared -0.001f area tolerance (.sdata2). */

/*
 * Oriented XY point-in-triangle test. The vertices are translated by the
 * query point; the triangle is rejected when the signed area of an edge
 * (a,b), (b,c) or (c,a) falls below the negative tolerance. Each edge
 * u->v forms `uv = u.x * v.y` and `vu = v.x * u.y` and tests `vu - uv`.
 */
s32 triangle_contains_point_along_z(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c)
{
    f32 bx;
    f32 by;
    f32 ax;
    f32 ay;
    f32 qx;
    f32 qy;
    f32 cx;
    f32 cy;
    f32 ab;
    f32 ba;
    f32 bc;
    f32 cb;
    f32 ca;
    f32 ac;

    qx = query->x;
    ax = a->x - qx;
    bx = b->x - qx;
    qy = query->y;
    by = b->y - qy;
    ay = a->y - qy;
    ab = ax * by;
    ba = bx * ay;
    if (lbl_8034BDB0 > ba - ab) {
        return 0;
    }

    cx = c->x - qx;
    cy = c->y - qy;
    bc = bx * cy;
    cb = cx * by;
    if (lbl_8034BDB0 > cb - bc) {
        return 0;
    }

    ca = cx * ay;
    ac = ax * cy;
    return !(lbl_8034BDB0 > ac - ca);
}

/* --- 0x801D29CC: is the point inside the triangle, seen from above --- */

/* GC/1.3 default flags plus `-opt nopropagation`. */

/* Shared -0.001f area tolerance (.sdata2). */

/*
 * Oriented XZ point-in-triangle test. The vertices are translated by the
 * query point; the triangle is rejected when the signed area of an edge
 * (a,b), (b,c) or (c,a) falls below the negative tolerance. Each edge
 * u->v forms `uv = u.x * v.z` and `vu = v.x * u.z` and tests `vu - uv`.
 */
s32 triangle_contains_point_from_above(const Vec3f *query, const Vec3f *a, const Vec3f *b, const Vec3f *c)
{
    f32 bx;
    f32 bz;
    f32 ax;
    f32 az;
    f32 qx;
    f32 qz;
    f32 cx;
    f32 cz;
    f32 ab;
    f32 ba;
    f32 bc;
    f32 cb;
    f32 ca;
    f32 ac;

    qx = query->x;
    ax = a->x - qx;
    bx = b->x - qx;
    qz = query->z;
    bz = b->z - qz;
    az = a->z - qz;
    ab = ax * bz;
    ba = bx * az;
    if (lbl_8034BDB0 > ba - ab) {
        return 0;
    }

    cx = c->x - qx;
    cz = c->z - qz;
    bc = bx * cz;
    cb = cx * bz;
    if (lbl_8034BDB0 > cb - bc) {
        return 0;
    }

    ca = cx * az;
    ac = ax * cz;
    return !(lbl_8034BDB0 > ac - ca);
}

/* --- 0x801D2A64: probe a segment against a node tree --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld, model_data.h): a node's
 * mesh, child and sibling and a mesh's vertices are guest addresses (model_file_relocate_block_tree),
 * read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Applies the node's transform; when its mesh has strips and the segment comes
 * within the mesh's bounding sphere, tests each strip triangle facing against the
 * segment: the crossing point of the segment's line and the triangle's plane must
 * lie within the segment's box and inside the triangle (triangle_contains_point_along_x, triangle_contains_point_along_z or
 * triangle_contains_point_from_above by the dominant normal axis). A hit stores the corners, selector and
 * flags and the point in world space. Recurses into the child, then, after
 * restoring the matrix, the sibling, until a hit.
 */

s32 model_probe_segment(Vec3f *point_out, const Vec3f *segment, SceneNode *node,
                HitRecord *hit_out) {
    Plane seg;
    Plane tri;
    Vec3f start;
    Vec3f point;
    s32 count;
    const MeshIndex *entry;
    f32 *verts;
    const Vec3f *a;
    const Vec3f *b;
    const Vec3f *c;
    MeshNode *mesh;
    s32 strips;
    s32 inside;
    s32 hit;
    s32 crossed;
    s32 ia;
    s32 ib;
    s32 ic;
    s32 flag;
    f32 lo_x, lo_y, lo_z, hi_x, hi_y, hi_z;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 start_y;
    f32 start_z;
    f32 ax, ay, az;
    f32 scale;

    hit = 0;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&node->translation_08);
    render_matrix_current_rotate_euler(&node->rotation_14, 0);
    render_matrix_current_scale(&node->scale_20);

    mesh = (MeshNode *)HOST(node->mesh_00);
    if (mesh != 0) {
        if ((strips = mesh->strips_14) > 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_invert(0);
            render_matrix_transform_point(0, segment, &start);
            render_matrix_transform_point(0, segment + 1, &seg.point);
            render_matrix_pop();

            inside = 0;
            seg.normal.x = seg.point.x - start.x;
            seg.normal.y = seg.point.y - (start_y = start.y);
            seg.normal.z = seg.point.z - (start_z = start.z);

            nx = mesh->centre_00.x - start.x;
            ny = mesh->centre_00.y - start_y;
            nz = mesh->centre_00.z - start_z;
            if (mesh->radius2_0C >= nz * nz + (nx * nx + ny * ny)) {
                inside = 1;
            } else {
                point.x = mesh->centre_00.x - seg.point.x;
                point.y = mesh->centre_00.y - seg.point.y;
                point.z = mesh->centre_00.z - seg.point.z;
                if (mesh->radius2_0C >= point.z * point.z + (point.x * point.x + point.y * point.y)) {
                    inside = 1;
                } else {
                    scale = nz * seg.normal.z + (nx * seg.normal.x + ny * seg.normal.y);
                    scale /= seg.normal.z * seg.normal.z + (seg.normal.x * seg.normal.x + seg.normal.y * seg.normal.y);
                    nx = seg.normal.x * scale + start.x;
                    ny = seg.normal.y * scale + start_y;
                    nz = seg.normal.z * scale + start_z;
                }
            }

            if (start.x > seg.point.x) {
                lo_x = seg.point.x;
                hi_x = start.x;
            } else {
                lo_x = start.x;
                hi_x = seg.point.x;
            }
            if (start_y > seg.point.y) {
                lo_y = seg.point.y;
                hi_y = start_y;
            } else {
                lo_y = start_y;
                hi_y = seg.point.y;
            }
            if (start_z > seg.point.z) {
                lo_z = seg.point.z;
                hi_z = start_z;
            } else {
                lo_z = start_z;
                hi_z = seg.point.z;
            }

            if (!inside && lo_x <= nx && nx <= hi_x &&
                lo_y <= ny && ny <= hi_y && lo_z <= nz &&
                nz <= hi_z) {
                point.x = mesh->centre_00.x - nx;
                point.y = mesh->centre_00.y - ny;
                point.z = mesh->centre_00.z - nz;
                if (mesh->radius2_0C >=
                    point.z * point.z + (point.x * point.x + point.y * point.y)) {
                    inside = 1;
                }
            }

            if (inside) {
                verts = (f32 *)HOST(mesh->vertices_10);
                entry = (const MeshIndex *)mesh->strip_58;
                do {
                    count = (s32)entry->vertex - 2;
                    entry++;
                    do {
                        ia = entry[0].vertex;
                        ib = entry[1].vertex;
                        ic = entry[2].vertex;
                        flag = entry[2].flags;
                        b = (const Vec3f *)(verts + ib);
                        if (flag < 0) {
                            a = (const Vec3f *)(verts + ic);
                            c = (const Vec3f *)(verts + ia);
                        } else {
                            a = (const Vec3f *)(verts + ia);
                            c = (const Vec3f *)(verts + ic);
                        }
                        tri.point.x = a->x;
                        tri.point.y = a->y;
                        tri.point.z = a->z;
                        geometry_three_point_normal(a, b, c, &tri.normal);
                        if (0.0f > vector_dot_product(&seg.normal, &tri.normal)) {
                            if (0.0f != seg.normal.z * tri.normal.z + (seg.normal.x * tri.normal.x + seg.normal.y * tri.normal.y)) {
                                geometry_parallel_planes_distance(&seg, &tri, &point);
                                crossed = 1;
                            } else {
                                crossed = 0;
                            }
                            if (crossed) {
                                if (lo_x <= point.x && point.x <= hi_x &&
                                    lo_y <= point.y && point.y <= hi_y &&
                                    lo_z <= point.z && point.z <= hi_z) {
                                    ax = 0.0f > tri.normal.x ? -tri.normal.x : tri.normal.x;
                                    ay = 0.0f > tri.normal.y ? -tri.normal.y : tri.normal.y;
                                    az = 0.0f > tri.normal.z ? -tri.normal.z : tri.normal.z;
                                    if (ay >= ax && ay >= az) {
                                        if (0.0f < tri.normal.y) {
                                            hit = triangle_contains_point_from_above(&point, a, b, c);
                                        } else {
                                            hit = triangle_contains_point_from_above(&point, c, b, a);
                                        }
                                    } else if (ax >= ay && ax >= az) {
                                        if (0.0f < tri.normal.x) {
                                            hit = triangle_contains_point_along_x(&point, c, b, a);
                                        } else {
                                            hit = triangle_contains_point_along_x(&point, a, b, c);
                                        }
                                    } else if (0.0f < tri.normal.z) {
                                        hit = triangle_contains_point_along_z(&point, c, b, a);
                                    } else {
                                        hit = triangle_contains_point_along_z(&point, a, b, c);
                                    }
                                    if (hit != 0) {
                                        if (hit_out != 0) {
                                            render_matrix_transform_point(0, a, &hit_out->v0_00);
                                            render_matrix_transform_point(0, b, &hit_out->v1_0C);
                                            render_matrix_transform_point(0, c, &hit_out->v2_18);
                                            hit_out->id_32 = node->id_06;
                                            hit_out->flags_24 =
                                                entry[2].flags & 0x7FFF;
                                        }
                                        if (point_out != 0) {
                                            render_matrix_transform_point(0, &point, point_out);
                                        }
                                        break;
                                    }
                                }
                            }
                        }
                        entry++;
                    } while (--count > 0);
                    entry += 2;
                } while (--strips > 0 && hit == 0);
            }
        }
    }

    if (node->child_2C != 0 && hit == 0) {
        hit = model_probe_segment(point_out, segment, (SceneNode *)HOST(node->child_2C), hit_out);
    }
    render_matrix_pop();
    if (node->next_30 != 0 && hit == 0) {
        hit = model_probe_segment(point_out, segment, (SceneNode *)HOST(node->next_30), hit_out);
    }
    return hit;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D30DC: find the collision triangle at or below a point in a node tree --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld,
 * model_data.h): a node's mesh, child and sibling and a mesh's vertices are guest
 * addresses (model_file_relocate_block_tree), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * As model_probe_triangle_under, but a triangle only counts when the point is not below its plane
 * by more than lbl_8034BDB8 (geometry_three_point_normal gives the normal); the search stops at the
 * first such triangle.
 */

s32 model_probe_triangle_at_or_below(Vec3f *input, CollisionNode *node, TriangleHit *hit)
{
    Vec3f transformed;
    Vec3f normal;
    PointXZ point;
    CollisionMesh *mesh;
    s32 strips;
    s32 triangles;
    u16 *p;
    Vec3f *first;
    Vec3f *second;
    Vec3f *third;
    f32 *vertices;
    s32 found;
    s32 a;
    s32 b;
    s32 c;
    s32 flag;

    found = 0;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&node->position_08);
    render_matrix_current_rotate_euler(node->rotation_14, 0);
    render_matrix_current_scale(&node->scale_20);

    mesh = (CollisionMesh *)HOST(node->mesh_00);
    if (mesh != 0) {
        if ((strips = mesh->strip_count_14) > 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_invert(0);
            render_matrix_transform_point(0, input, &transformed);
            render_matrix_pop();
            point.x = transformed.x - mesh->x_00;
            point.y = transformed.z - mesh->z_08;
            if (mesh->radius_0C >= point.x * point.x + point.y * point.y) {
                point.x = transformed.x;
                point.y = transformed.z;
                p = mesh->strips_58;
                vertices = (f32 *)HOST(mesh->vertices_10);
                do {
                    triangles = p[0] - 2;
                    p += 2;
                    do {
                        a = p[0];
                        b = p[2];
                        c = p[4];
                        flag = *(s16 *)(p + 5);
                        second = (Vec3f *)&vertices[b];
                        if (flag < 0) {
                            first = (Vec3f *)&vertices[c];
                            third = (Vec3f *)&vertices[a];
                        } else {
                            first = (Vec3f *)&vertices[a];
                            third = (Vec3f *)&vertices[c];
                        }
                        found = triangle_contains_xz(&point, first, second, third);
                        if (found != 0) {
                            geometry_three_point_normal(first, second, third, &normal);
                            if (-0.0001f > normal.x * (point.x - first->x) + normal.y * (transformed.y - first->y) + normal.z * (point.y - first->z)) {
                                found = 0;
                            } else {
                                break;
                            }
                        }
                        p += 2;
                    } while (--triangles > 0 && found == 0);
                    if (found != 0) {
                        if (hit != 0) {
                            render_matrix_transform_point(0, first, &hit->first_00);
                            render_matrix_transform_point(0, second, &hit->second_0C);
                            render_matrix_transform_point(0, third, &hit->third_18);
                            hit->selector_32 = node->selector_06;
                            hit->flag_24 = *(s16 *)(p + 5) & 0x7FFF;
                        }
                        break;
                    }
                    p += 4;
                } while (--strips > 0 && found == 0);
            }
        }
    }

    if (node->child_2C != 0 && found == 0) {
        found = model_probe_triangle_at_or_below(input, (CollisionNode *)HOST(node->child_2C), hit);
    }
    render_matrix_pop();
    if (node->next_30 != 0 && found == 0) {
        found = model_probe_triangle_at_or_below(input, (CollisionNode *)HOST(node->next_30), hit);
    }
    return found;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D3360: find the collision triangle under a point in a node tree --- */

/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld,
 * model_data.h): a node's mesh, child and sibling and a mesh's vertices are guest
 * addresses (model_file_relocate_block_tree), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Applies the node's transform; when its mesh has strips and the transformed point
 * lies within the mesh's radius in XZ, finds the first strip triangle containing
 * the point in XZ (triangle_contains_xz) and, with a hit record, stores the triangle's
 * corners in world space, the node's selector and the corner flags. Recurses into
 * the child, then, after restoring the matrix, the sibling, until a hit. Returns
 * whether one hit.
 */

s32 model_probe_triangle_under(Vec3f *input, CollisionNode *node, TriangleHit *hit)
{
    Vec3f transformed;
    PointXZ point;
    s32 strips;
    u16 *p;
    CollisionMesh *mesh;
    f32 *vertices;
    s32 triangles;
    Vec3f *first;
    Vec3f *second;
    Vec3f *third;
    s32 found;
    s32 a;
    s32 b;
    s32 c;
    s32 flag;

    found = 0;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&node->position_08);
    render_matrix_current_rotate_euler(node->rotation_14, 0);
    render_matrix_current_scale(&node->scale_20);

    mesh = (CollisionMesh *)HOST(node->mesh_00);
    if (mesh != 0) {
        if ((strips = mesh->strip_count_14) > 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_invert(0);
            render_matrix_transform_point(0, input, &transformed);
            render_matrix_pop();
            point.x = transformed.x - mesh->x_00;
            point.y = transformed.z - mesh->z_08;
            if (mesh->radius_0C >= point.x * point.x + point.y * point.y) {
                point.x = transformed.x;
                point.y = transformed.z;
                p = mesh->strips_58;
                vertices = (f32 *)HOST(mesh->vertices_10);
                do {
                    triangles = p[0] - 2;
                    p += 2;
                    do {
                        a = p[0];
                        b = p[2];
                        c = p[4];
                        flag = *(s16 *)(p + 5);
                        second = (Vec3f *)&vertices[b];
                        if (flag < 0) {
                            first = (Vec3f *)&vertices[c];
                            third = (Vec3f *)&vertices[a];
                        } else {
                            first = (Vec3f *)&vertices[a];
                            third = (Vec3f *)&vertices[c];
                        }
                        found = triangle_contains_xz(&point, first, second, third);
                        if (found != 0) {
                            if (hit != 0) {
                                render_matrix_transform_point(0, first, &hit->first_00);
                                render_matrix_transform_point(0, second, &hit->second_0C);
                                render_matrix_transform_point(0, third, &hit->third_18);
                                hit->selector_32 = node->selector_06;
                                hit->flag_24 = *(s16 *)(p + 5) & 0x7FFF;
                            }
                            break;
                        }
                        p += 2;
                    } while (--triangles > 0);
                    p += 4;
                } while (--strips > 0 && found == 0);
            }
        }
    }

    if (node->child_2C != 0 && found == 0) {
        found = model_probe_triangle_under(input, (CollisionNode *)HOST(node->child_2C), hit);
    }
    render_matrix_pop();
    if (node->next_30 != 0 && found == 0) {
        found = model_probe_triangle_under(input, (CollisionNode *)HOST(node->next_30), hit);
    }
    return found;
}

/* --- 0x801D3574: find the ground triangle nearest a point in a grid --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld, model_data.h): a
 * grid's meshes and cells, a mesh's vertices and corners and a cell's references
 * are guest addresses (model_file_relocate_packed_tables), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the grid cell under the point and, of the referenced triangles containing
 * it in XZ, the one whose plane is nearest the point vertically; with a hit record,
 * stores its corners in world space and its flags. Returns 0 when the cell has
 * triangles but none contains the point, else 1.
 */

s32 ground_grid_nearest_triangle(Vec3f *position, GroundGrid *grid, GroundHit *hit)
{
    Vec3f first;
    Vec3f second;
    Vec3f third;
    Vec3f world;
    Vec3f normal;
    PointXZ local;
    Matrix4x4 matrix;
    Vec3f *saved_first;
    Vec3f *saved_second;
    Vec3f *saved_third;
    s32 count;
    GridReference *ref;
    u32 v0;
    u32 v1;
    u32 v2;
    GridCorner *corner;
    GridMesh *mesh;
    f32 *c;
    s32 column;
    s32 row;
    GridCorner *best_corner;
    GridMesh *best_mesh;
    f32 *a;
    f32 *b;
    s32 columns;
    s32 index;
    f32 best;

    saved_first = &first;
    saved_second = &second;
    saved_third = &third;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (hit != 0) {
        render_matrix_copy_current_out(matrix);
    }
    render_matrix_invert(0);
    render_matrix_transform_point(0, position, &world);
    column = (s32)(world.x - grid->origin_x_08);
    row = (s32)(world.z - grid->origin_z_0C);
    render_matrix_pop();
    column /= grid->cell_width_14;
    row /= grid->cell_depth_16;
    columns = grid->columns_10;
    if (column < 0 || row < 0 || columns <= column || grid->rows_12 <= row) {
        goto done;
    }
    index = column + columns * row;
    count = ((GridCell *)HOST(grid->cells_04))[index].count_00;
    if (count <= 0) {
        goto done;
    }
    best = 3.4028235e38f;
    ref = (GridReference *)HOST(((GridCell *)HOST(grid->cells_04))[index].refs_04);
    do {
        mesh = &((GridMesh *)HOST(grid->meshes_00))[ref->mesh_00];
        corner = &((GridCorner *)HOST(mesh->corners_10))[ref->corner_02];
        c = (f32 *)HOST(mesh->vertices_0C);
        local.x = world.x - mesh->origin_00.x;
        local.y = world.z - mesh->origin_00.z;
        v0 = corner[0].vertex_00;
        v1 = corner[1].vertex_00;
        v2 = corner[2].vertex_00;
        if (corner[2].flags_02 < 0) {
            a = c + v2;
            b = c + v1;
            c += v0;
        } else {
            a = c + v0;
            b = c + v1;
            c += v2;
        }
        if (triangle_contains_xz(&local, (Vec3f *)a, (Vec3f *)b, (Vec3f *)c) != 0) {
            geometry_three_point_normal((Vec3f *)a, (Vec3f *)b, (Vec3f *)c, &normal);
            if (0.0f != normal.y) {
                f32 height = world.x - a[0];
                f32 distance;
                height = normal.x * height;
                height += normal.z * (world.z - a[2]);
                height = a[1] - height / normal.y;
                distance = (f32)__fabs(height - world.y);
                if (distance < best) {
                    best = distance;
                    best_mesh = mesh;
                    best_corner = &corner[2];
                    saved_first->x = a[0];
                    saved_first->y = a[1];
                    saved_first->z = a[2];
                    saved_second->x = b[0];
                    saved_second->y = b[1];
                    saved_second->z = b[2];
                    saved_third->x = c[0];
                    saved_third->y = c[1];
                    saved_third->z = c[2];
                }
            }
        }
        count--;
        ref++;
    } while (count > 0);
    if (3.4028235e38f == best) {
        return 0;
    }
    if (hit != 0) {
        Vec3f *point = &world;

        world.x = first.x + best_mesh->origin_00.x;
        world.y = first.y + best_mesh->origin_00.y;
        world.z = first.z + best_mesh->origin_00.z;
        render_matrix_transform_point(matrix, point, &hit->corners_00[0]);
        world.x = second.x + best_mesh->origin_00.x;
        world.y = second.y + best_mesh->origin_00.y;
        world.z = second.z + best_mesh->origin_00.z;
        render_matrix_transform_point(matrix, &world, &hit->corners_00[1]);
        world.x = third.x + best_mesh->origin_00.x;
        world.y = third.y + best_mesh->origin_00.y;
        world.z = third.z + best_mesh->origin_00.z;
        render_matrix_transform_point(matrix, &world, &hit->corners_00[2]);
        hit->flags_24 = best_corner->flags_02 & 0x7FFF;
    }
done:
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D38D4: find the ground triangle at or below a point in a grid --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld,
 * model_data.h): a grid's meshes and cells, a mesh's vertices and corners and a
 * cell's references are guest addresses (model_file_relocate_packed_tables), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the grid cell under the point (in the current matrix's space) and the first
 * referenced triangle containing it in XZ that the point is not below by more than
 * lbl_8034BDB8; with a hit record, stores its corners in world space and its flags.
 * Returns whether one hit.
 */

s32 ground_grid_triangle_at_or_below(Vec3f *position, GroundGrid *grid, GroundHit *hit)
{
    s32 column;
    s16 columns;
    s32 row;
    Matrix4x4 matrix;
    Vec3f world;
    PointXZ local;
    Vec3f normal;
    s32 count;
    GridFaceReference *ref;
    GridFaceMesh *mesh;
    f32 *a;
    f32 *b;
    GridFace *face;
    f32 *c;
    s32 found;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (hit != 0) {
        render_matrix_copy_current_out(matrix);
    }
    render_matrix_invert(0);
    render_matrix_transform_point(0, position, &world);
    column = (s32)(world.x - grid->origin_x_08);
    row = (s32)(world.z - grid->origin_z_0C);
    render_matrix_pop();
    found = 0;
    column /= grid->cell_width_14;
    row /= grid->cell_depth_16;
    columns = grid->columns_10;
    if (column >= 0 && row >= 0 && columns > column && grid->rows_12 > row) {
        s32 index;
        index = column + grid->columns_10 * row;

        count = ((GridCell *)HOST(grid->cells_04))[index].count_00;
        if (count > 0) {
            ref = (GridFaceReference *)HOST(((GridCell *)HOST(grid->cells_04))[index].refs_04);
            do {
                u32 v0;
                u32 v1;
                u32 v2;

                mesh = &((GridFaceMesh *)HOST(grid->meshes_00))[ref->mesh_00];
                face = (GridFace *)&((u32 *)HOST(mesh->faces_10))[ref->face_02];
                c = (f32 *)HOST(mesh->vertices_0C);
                local.x = world.x - mesh->origin_00.x;
                local.y = world.z - mesh->origin_00.z;
                v0 = face->vertex_00;
                v1 = face->vertex_04;
                v2 = face->vertex_08;
                if (face->flags_0A < 0) {
                    a = c + v2;
                    b = c + v1;
                    c += v0;
                } else {
                    a = c + v0;
                    b = c + v1;
                    c += v2;
                }
                found = triangle_contains_xz(&local, (Vec3f *)a, (Vec3f *)b, (Vec3f *)c);
                if (found != 0) {
                    geometry_three_point_normal((Vec3f *)a, (Vec3f *)b, (Vec3f *)c, &normal);
                    if (-0.0001f > normal.x * (local.x - a[0]) + normal.y * (world.y - mesh->origin_00.y - a[1]) + normal.z * (local.y - a[2])) {
                        found = 0;
                    } else {
                        break;
                    }
                }
                count--;
                ref++;
            } while (count > 0);
            if (found != 0 && hit != 0) {
                Vec3f *point = &world;

                world.x = a[0] + mesh->origin_00.x;
                world.y = a[1] + mesh->origin_00.y;
                world.z = a[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, point, &hit->corners_00[0]);
                world.x = b[0] + mesh->origin_00.x;
                world.y = b[1] + mesh->origin_00.y;
                world.z = b[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, &world, &hit->corners_00[1]);
                world.x = c[0] + mesh->origin_00.x;
                world.y = c[1] + mesh->origin_00.y;
                world.z = c[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, &world, &hit->corners_00[2]);
                hit->flags_24 = face->flags_0A & 0x7FFF;
            }
        }
    }
    return found;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D3BC8: find the ground triangle under a point in a grid --- */

/*
 * Departure from the decomp: the model file keeps its retail layout (model_load_relocate_mld, model_data.h): a
 * grid's meshes and cells, a mesh's vertices and corners and a cell's references
 * are guest addresses (model_file_relocate_packed_tables), read with HOST().
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * decision 0008.
 *
 * Finds the grid cell under the point and the first referenced triangle containing
 * it in XZ; with a hit record, stores its corners in world space and its flags.
 * Returns whether one hit.
 */

s32 ground_grid_triangle_under(Vec3f *position, GroundGrid *grid, GroundHit *hit)
{
    s32 column;
    s16 columns;
    s32 row;
    Matrix4x4 matrix;
    Vec3f world;
    PointXZ local;
    s32 count;
    GridFaceReference *ref;
    GridFaceMesh *mesh;
    f32 *a;
    f32 *b;
    GridFace *face;
    f32 *c;
    s32 found;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (hit != 0) {
        render_matrix_copy_current_out(matrix);
    }
    render_matrix_invert(0);
    render_matrix_transform_point(0, position, &world);
    column = (s32)(world.x - grid->origin_x_08);
    row = (s32)(world.z - grid->origin_z_0C);
    render_matrix_pop();
    found = 0;
    column /= grid->cell_width_14;
    row /= grid->cell_depth_16;
    columns = grid->columns_10;
    if (column >= 0 && row >= 0 && columns > column && grid->rows_12 > row) {
        s32 index;
        index = column + grid->columns_10 * row;

        count = ((GridCell *)HOST(grid->cells_04))[index].count_00;
        if (count > 0) {
            ref = (GridFaceReference *)HOST(((GridCell *)HOST(grid->cells_04))[index].refs_04);
            do {
                u32 v0;
                u32 v1;
                u32 v2;

                mesh = &((GridFaceMesh *)HOST(grid->meshes_00))[ref->mesh_00];
                face = (GridFace *)&((u32 *)HOST(mesh->faces_10))[ref->face_02];
                c = (f32 *)HOST(mesh->vertices_0C);
                local.x = world.x - mesh->origin_00.x;
                local.y = world.z - mesh->origin_00.z;
                v0 = face->vertex_00;
                v1 = face->vertex_04;
                v2 = face->vertex_08;
                if (face->flags_0A < 0) {
                    a = c + v2;
                    b = c + v1;
                    c += v0;
                } else {
                    a = c + v0;
                    b = c + v1;
                    c += v2;
                }
                found = triangle_contains_xz(&local, (Vec3f *)a, (Vec3f *)b, (Vec3f *)c);
                count--;
                ref++;
            } while (count > 0 && found == 0);
            if (found != 0 && hit != 0) {
                Vec3f *point = &world;

                world.x = a[0] + mesh->origin_00.x;
                world.y = a[1] + mesh->origin_00.y;
                world.z = a[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, point, &hit->corners_00[0]);
                world.x = b[0] + mesh->origin_00.x;
                world.y = b[1] + mesh->origin_00.y;
                world.z = b[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, &world, &hit->corners_00[1]);
                world.x = c[0] + mesh->origin_00.x;
                world.y = c[1] + mesh->origin_00.y;
                world.z = c[2] + mesh->origin_00.z;
                render_matrix_transform_point(matrix, &world, &hit->corners_00[2]);
                hit->flags_24 = face->flags_0A & 0x7FFF;
            }
        }
    }
    return found;
}

/* --- 0x801D3E58: a triangle's edge, by index, as a segment --- */

void triangle_edge_segment(
    Segment* segment,
    s32 index,
    Vec3f* points) {
    s32 next_index;

    if (index < 0) {
        return;
    }

    next_index = index + 1;
    if (next_index > 2) {
        next_index = 0;
    }

    segment->start = points[index];
    segment->end = points[next_index];
}

/* --- 0x801D3EB4: where a move crosses a triangle, with the slide along it --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 triangle_move_crossing_with_slide(Vec3f *result, Vec3f *start, Vec3f *end, Vec3f points[3])
{
    f32 matrix[16];
    Line line;
    Plane plane;
    Vec3f candidate;
    Vec3f fallback;
    Vec3f direction;
    f32 min_x, min_z, max_x, max_z;
    f32 current_x, current_z, candidate_x, candidate_z;
    f32 best_distance, distance, other_distance;
    s32 status, fallback_status;

    status = -1;
    fallback_status = -1;
    line.delta.x = end->x - start->x;
    line.delta.y = end->y - start->y;
    line.delta.z = end->z - start->z;
    line.start.x = start->x;
    line.start.y = start->y;
    line.start.z = start->z;
    if (start->x < end->x) {
        min_x = start->x;
        max_x = end->x;
    } else {
        min_x = end->x;
        max_x = start->x;
    }
    if (start->z < end->z) {
        min_z = start->z;
        max_z = end->z;
    } else {
        min_z = end->z;
        max_z = start->z;
    }
    render_matrix_set_identity(matrix);
    render_matrix_rotate_y(matrix, 0x4000);
    direction.x = points[0].x - points[1].x;
    direction.y = 0.0f;
    direction.z = points[0].z - points[1].z;
    render_matrix_transform_direction(matrix, &direction, &plane.normal);
    plane.point.x = points[1].x;
    plane.point.y = points[1].y;
    plane.point.z = points[1].z;
    if (0.0f == geometry_parallel_planes_distance(&line, &plane, &candidate) &&
        min_x <= candidate.x && max_x >= candidate.x &&
        min_z <= candidate.z && max_z >= candidate.z) {
        f32 x0;
        f32 z0;
        f32 x1;
        f32 z1;

        z0 = points[0].z - candidate.z;
        z1 = points[1].z - candidate.z;
        x0 = points[0].x - candidate.x;
        x1 = points[1].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            result->x = candidate.x;
            status = 0;
            result->y = candidate.y;
            result->z = candidate.z;
        } else {
            best_distance = x0 * x0 + z0 * z0;
            other_distance = x1 * x1 + z1 * z1;
            fallback = candidate;
            if (best_distance > other_distance) {
                best_distance = other_distance;
            }
            fallback_status = 0;
        }
    }

    direction.x = points[1].x - points[2].x;
    direction.z = points[1].z - points[2].z;
    render_matrix_transform_direction(matrix, &direction, &plane.normal);
    plane.point.x = points[2].x;
    plane.point.y = points[2].y;
    plane.point.z = points[2].z;
    if (0.0f == geometry_parallel_planes_distance(&line, &plane, &candidate) &&
        min_x <= candidate.x && max_x >= candidate.x &&
        min_z <= candidate.z && max_z >= candidate.z) {
        f32 x0;
        f32 z0;
        f32 x1;
        f32 z1;

        z0 = points[1].z - candidate.z;
        z1 = points[2].z - candidate.z;
        x0 = points[1].x - candidate.x;
        x1 = points[2].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            if (status < 0) {
                result->x = candidate.x;
                status = 1;
                result->y = candidate.y;
                result->z = candidate.z;
            } else {
                current_z = result->z - start->z;
                candidate_x = candidate.x - start->x;
                candidate_z = candidate.z - start->z;
                current_x = result->x - start->x;
                if (current_x * current_x + current_z * current_z >
                    candidate_x * candidate_x + candidate_z * candidate_z) {
                    result->x = candidate.x;
                    status = 1;
                    result->y = candidate.y;
                    result->z = candidate.z;
                }
                return status;
            }
        } else {
            if (fallback_status < 0) {
                best_distance = x0 * x0 + z0 * z0;
                other_distance = x1 * x1 + z1 * z1;
                fallback = candidate;
                if (best_distance > other_distance) {
                    best_distance = other_distance;
                }
                fallback_status = 1;
            } else {
                distance = x0 * x0 + z0 * z0;
                other_distance = x1 * x1 + z1 * z1;
                if (distance > other_distance) {
                    distance = other_distance;
                }
                if (best_distance > distance) {
                    fallback = candidate;
                    best_distance = distance;
                    fallback_status = 1;
                }
            }
        }
    }

    direction.x = points[2].x - points[0].x;
    direction.z = points[2].z - points[0].z;
    render_matrix_transform_direction(matrix, &direction, &plane.normal);
    plane.point.x = points[0].x;
    plane.point.y = points[0].y;
    plane.point.z = points[0].z;
    if (0.0f == geometry_parallel_planes_distance(&line, &plane, &candidate) &&
        min_x <= candidate.x && max_x >= candidate.x &&
        min_z <= candidate.z && max_z >= candidate.z) {
        f32 x0;
        f32 z0;
        f32 x1;
        f32 z1;

        z0 = points[2].z - candidate.z;
        z1 = points[0].z - candidate.z;
        x0 = points[2].x - candidate.x;
        x1 = points[0].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            if (status < 0) {
                result->x = candidate.x;
                status = 2;
                result->y = candidate.y;
                result->z = candidate.z;
            } else {
                candidate_z = candidate.z - start->z;
                current_z = result->z - start->z;
                candidate_x = candidate.x - start->x;
                current_x = result->x - start->x;
                if (current_x * current_x + current_z * current_z >
                    candidate_x * candidate_x + candidate_z * candidate_z) {
                    result->x = candidate.x;
                    status = 2;
                    result->y = candidate.y;
                    result->z = candidate.z;
                }
            }
        } else {
            if (fallback_status < 0) {
                fallback = candidate;
                fallback_status = 2;
            } else {
                distance = x0 * x0 + z0 * z0;
                other_distance = x1 * x1 + z1 * z1;
                if (distance > other_distance) {
                    distance = other_distance;
                }
                if (best_distance > distance) {
                    fallback = candidate;
                    fallback_status = 2;
                }
            }
        }
    }

    if (status < 0 && fallback_status >= 0) {
        result->x = fallback.x;
        result->y = fallback.y;
        result->z = fallback.z;
        status = fallback_status;
    }
    return status;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D44B0: which edge of a triangle a move crosses, and where --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

int triangle_move_crossed_edge(Vec3f *result, Vec3f *start, Vec3f *end, Vec3f points[3])
{
    Line line;
    Line edge;
    Vec3f candidate;
    Vec3f unused;
    f32 min_x;
    f32 min_z;
    f32 max_x;
    f32 max_z;
    f32 x0;
    f32 z0;
    f32 x1;
    f32 z1;
    f32 current_x;
    f32 current_z;
    f32 candidate_x;
    f32 candidate_z;
    f32 dx;
    s32 status;

    status = -1;
    dx = end->x - start->x;
    line.delta.y = 0.0f;
    line.delta.x = dx;
    edge.delta.y = 0.0f;
    line.delta.z = end->z - start->z;
    line.start.x = start->x;
    line.start.y = start->y;
    edge.start.y = start->y;
    line.start.z = start->z;
    if (start->x < end->x) {
        min_x = start->x;
        max_x = end->x;
    } else {
        min_x = end->x;
        max_x = start->x;
    }
    if (start->z < end->z) {
        min_z = start->z;
        max_z = end->z;
    } else {
        min_z = end->z;
        max_z = start->z;
    }
    edge.delta.x = points[0].x - points[1].x;
    edge.delta.z = points[0].z - points[1].z;
    edge.start.x = points[1].x;
    edge.start.z = points[1].z;
    if (0.0f == geometry_closest_points_of_lines(&line, &edge, &candidate, &unused) &&
        min_x <= candidate.x && max_x >= candidate.x && min_z <= candidate.z &&
        max_z >= candidate.z) {
        z0 = points[0].z - candidate.z;
        z1 = points[1].z - candidate.z;
        x0 = points[0].x - candidate.x;
        x1 = points[1].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            result->x = candidate.x;
            status = 0;
            result->z = candidate.z;
        }
    }

    edge.delta.x = points[1].x - points[2].x;
    edge.delta.z = points[1].z - points[2].z;
    edge.start.x = points[2].x;
    edge.start.z = points[2].z;
    if (0.0f == geometry_closest_points_of_lines(&line, &edge, &candidate, &unused) &&
        min_x <= candidate.x && max_x >= candidate.x && min_z <= candidate.z &&
        max_z >= candidate.z) {
        z0 = points[1].z - candidate.z;
        z1 = points[2].z - candidate.z;
        x0 = points[1].x - candidate.x;
        x1 = points[2].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            if (status < 0) {
                result->x = candidate.x;
                status = 1;
                result->z = candidate.z;
            } else {
                current_x = result->x - start->x;
                current_z = result->z - start->z;
                candidate_x = candidate.x - start->x;
                candidate_z = candidate.z - start->z;
                if (current_x * current_x + current_z * current_z >
                    candidate_x * candidate_x + candidate_z * candidate_z) {
                    result->x = candidate.x;
                    status = 1;
                    result->z = candidate.z;
                }
                return status;
            }
        }
    }

    edge.delta.x = points[2].x - points[0].x;
    edge.delta.z = points[2].z - points[0].z;
    edge.start.x = points[0].x;
    edge.start.z = points[0].z;
    if (0.0f == geometry_closest_points_of_lines(&line, &edge, &candidate, &unused) &&
        min_x <= candidate.x && max_x >= candidate.x && min_z <= candidate.z &&
        max_z >= candidate.z) {
        z0 = points[2].z - candidate.z;
        z1 = points[0].z - candidate.z;
        x0 = points[2].x - candidate.x;
        x1 = points[0].x - candidate.x;
        if (0.0f >= x0 * x1 + z0 * z1) {
            if (status < 0) {
                result->x = candidate.x;
                status = 2;
                result->z = candidate.z;
            } else {
                current_x = result->x - start->x;
                current_z = result->z - start->z;
                candidate_x = candidate.x - start->x;
                candidate_z = candidate.z - start->z;
                if (current_x * current_x + current_z * current_z >
                    candidate_x * candidate_x + candidate_z * candidate_z) {
                    result->x = candidate.x;
                    status = 2;
                    result->z = candidate.z;
                }
            }
        }
    }

    return status;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D48BC: is the point (x, z) inside the triangle, seen from above --- */

/* GC/1.3 default flags plus `-opt nopropagation`. */

/* Shared -0.001f area tolerance (.sdata2). */

/*
 * Oriented XZ point-in-triangle test against a two-float query record (x, then z stored in y). The vertices are translated by the
 * query point; the triangle is rejected when the signed area of an edge
 * (a,b), (b,c) or (c,a) falls below the negative tolerance. Each edge
 * u->v forms `uv = u.x * v.z` and `vu = v.x * u.z` and tests `vu - uv`.
 */
s32 triangle_contains_xz(PointXZ *query, Vec3f *a, Vec3f *b, Vec3f *c)
{
    f32 bx;
    f32 bz;
    f32 ax;
    f32 az;
    f32 qx;
    f32 qz;
    f32 cx;
    f32 cz;
    f32 ab;
    f32 ba;
    f32 bc;
    f32 cb;
    f32 ca;
    f32 ac;

    qx = query->x;
    ax = a->x - qx;
    bx = b->x - qx;
    qz = query->y;
    bz = b->z - qz;
    az = a->z - qz;
    ab = ax * bz;
    ba = bx * az;
    if (lbl_8034BDB0 > ba - ab) {
        return 0;
    }

    cx = c->x - qx;
    cz = c->z - qz;
    bc = bx * cz;
    cb = cx * bz;
    if (lbl_8034BDB0 > cb - bc) {
        return 0;
    }

    ca = cx * az;
    ac = ax * cz;
    return !(lbl_8034BDB0 > ac - ca);
}

/*
 * The area tolerance of the triangle tests. The decomp defines it in triangle_move_crossed_edge's
 * file; it stays below the last function so that each reads it as data, as it did
 * before the files were merged, instead of folding the initialiser in.
 */
__declspec(section ".sdata2") const f32 lbl_8034BDB0 = -0.001f;
