/*
 * vertex_transform: the CPU vertex transforms of the chunk model drawers.
 *
 * Each takes a count, a destination and a source of vertex records and transforms
 * them by the current matrix (matrix_stack_top, the top of the matrix stack): positions
 * by the full 3x4 matrix, normals by its 3x3 part. They differ in the record: 16
 * bytes (a point and a word), 24 bytes (a point and a normal), 28 bytes (those and a
 * word), and vertex_transform_weighted, which weights each transformed vertex into an indexed
 * table for skinned models. Retail has two byte-identical copies of two of them.
 *
 * All but vertex_transform_packed_points are hand-written paired-single assembly in retail, so the
 * decomp has no C for them: they were written from its C references
 * and round as the paired singles do (row_point and
 * row_normal below).
 *
 * The functions are in retail address order (0x802A21C4, then 0x802A5A58 to
 * 0x802A5F2C) and still carry their address names.
 */

#include <math.h>

typedef unsigned int u32;
typedef float f32;

extern f32 (*matrix_stack_top)[4]; /* the current matrix (matrix.c) */
extern f32 vertex_weight_scale;       /* the scale of vertex_transform_weighted's weights */

extern void fn_80239108(const void *matrix, const void *input, void *output, u32 count);

/* One row of the matrix times (x, y, z, 1), as the paired singles evaluate it. */
static inline f32 row_point(const f32 *row, f32 x, f32 y, f32 z)
{
    f32 even = __builtin_fmaf(row[2], z, row[0] * x);
    f32 odd = __builtin_fmaf(row[3], 1.0f, row[1] * y);
    return even + odd;
}

/* One row of the matrix's 3x3 part times a normal. */
static inline f32 row_normal(const f32 *row, f32 x, f32 y, f32 z)
{
    f32 sum = row[0] * x + row[1] * y;
    return __builtin_fmaf(row[2], z, sum);
}

#if defined(__ARM_NEON) && !defined(__aarch64__)
/*
 * 32-bit ARM (the Vita) has no fused multiply-add and a slow scalar unit, so there the two
 * transforms the chunk drawers spend their time in work on whole columns of the matrix. The
 * sums are the same ones, added in another order, so a result can differ in its last bits.
 */
#include <arm_neon.h>
typedef struct {
    float32x4_t x, y, z, w; /* each column of the 3x4 matrix, and a lane that is never kept */
} Columns;

static inline Columns matrix_columns(f32 (*m)[4])
{
    const float32x4_t r0 = vld1q_f32(m[0]), r1 = vld1q_f32(m[1]), r2 = vld1q_f32(m[2]);
    const float32x4x2_t a = vtrnq_f32(r0, r1), b = vtrnq_f32(r2, r2);
    Columns c;
    c.x = vcombine_f32(vget_low_f32(a.val[0]), vget_low_f32(b.val[0]));
    c.y = vcombine_f32(vget_low_f32(a.val[1]), vget_low_f32(b.val[1]));
    c.z = vcombine_f32(vget_high_f32(a.val[0]), vget_high_f32(b.val[0]));
    c.w = vcombine_f32(vget_high_f32(a.val[1]), vget_high_f32(b.val[1]));
    return c;
}

/* The position and normal of the six floats at `src`. */
static inline void transform_pair(const Columns *c, const f32 *src, float32x4_t *position, float32x4_t *normal)
{
    const float32x4_t a = vld1q_f32(src);  /* x y z nx */
    const float32x2_t b = vld1_f32(src + 4); /* ny nz */
    *position = vmlaq_lane_f32(c->w, c->x, vget_low_f32(a), 0);
    *normal = vmulq_lane_f32(c->x, vget_high_f32(a), 1);
    *position = vmlaq_lane_f32(*position, c->y, vget_low_f32(a), 1);
    *normal = vmlaq_lane_f32(*normal, c->y, b, 0);
    *position = vmlaq_lane_f32(*position, c->z, vget_high_f32(a), 0);
    *normal = vmlaq_lane_f32(*normal, c->z, b, 1);
}

/* Six floats: the position's three and the normal's three. */
static inline void store_pair(f32 *dst, float32x4_t position, float32x4_t normal)
{
    vst1q_f32(dst, position);
    vst1_f32(dst + 3, vget_low_f32(normal));
    vst1q_lane_f32(dst + 5, normal, 2);
}
#endif

/* --- 0x802A21C4: transform position/normal pairs by the current 3x4 matrix --- */

/*
 * Override for src/matching/fn_802A21C4.c (transform position/normal pairs by the
 * current 3x4 matrix), whole-function asm, written from its C reference in
 * the decompiled source and the paired-single arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_position_normal_records / vertex_transform_position_normal_records_copy
 * and vertex_transform_position_normal_pairs).
 *
 * For `count` 24-byte records: the position (words 0-2) becomes M·(x, y, z, 1) and
 * the normal (words 3-5) the 3x3 part M·(nx, ny, nz), not renormalised; there is no
 * trailing word (vertex_transform_position_normal_records's body for 24-byte records). M is the row-major 3x4
 * matrix at matrix_stack_top; the vertex data is in host byte order
 * (src/formats/model_data.c), as vertex_transform_packed_points reads it.
 *
 * Position rows are evaluated as the paired singles do: (m0·x + m2·z) and
 * (m1·y + m3·1) as two fused multiply-adds over single-rounded products, then their
 * sum. Normal rows are (m0·nx + m1·ny) rounded, then m2·nz fused onto it. A record's
 * inputs are read before its outputs are written, so `dst == src` works as in retail.
 *
 * Retail runs a ctr loop that needs count >= 1 (0 would run it 2^32 times); the host
 * transforms nothing for 0.
 */

void vertex_transform_position_normal_pairs(u32 count, f32 *dst, const f32 *src)
{
    f32 (*m)[4] = matrix_stack_top;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count >= 2; count -= 2) {
        float32x4_t p0, n0, p1, n1;
        __builtin_prefetch(src + 48);
        transform_pair(&columns, src, &p0, &n0);
        transform_pair(&columns, src + 6, &p1, &n1);
        store_pair(dst, p0, n0);
        store_pair(dst + 6, p1, n1);
        src += 12;
        dst += 12;
    }
#endif
    for (; count != 0; count--) {
        f32 x = src[0];
        f32 y = src[1];
        f32 z = src[2];
        f32 nx = src[3];
        f32 ny = src[4];
        f32 nz = src[5];

        dst[0] = row_point(m[0], x, y, z);
        dst[1] = row_point(m[1], x, y, z);
        dst[2] = row_point(m[2], x, y, z);
        dst[3] = row_normal(m[0], nx, ny, nz);
        dst[4] = row_normal(m[1], nx, ny, nz);
        dst[5] = row_normal(m[2], nx, ny, nz);
        src += 6;
        dst += 6;
    }
}

/* --- 0x802A5A58: transform points by the current matrix --- */

/*
 * Override for src/matching/fn_802A5A58.c (transform points by the current 3x4
 * matrix), whole-function asm, written from its C reference
 * and the paired-single arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_points / vertex_transform_points_copy)
 * (see the development notes).
 *
 * For `count` 16-byte records, the xyz of each becomes M·(x, y, z, 1) with M the
 * row-major 3x4 matrix at matrix_stack_top, and the fourth word is copied unchanged.
 * The vertex data is in host byte order (src/formats/model_data.c), as vertex_transform_packed_points
 * reads it. Each row is evaluated as the paired singles do: (m0·x + m2·z) and
 * (m1·y + m3·1) as two fused multiply-adds over single-rounded products, then their
 * sum. A record's inputs are read before its outputs are written, so `dst == src`
 * works as in retail.
 *
 * Retail runs a ctr loop that needs count >= 1 (0 would run it 2^32 times); the host
 * transforms nothing for 0.
 */

/*
 * vertex_transform_points: transforms points by the current 3x4 matrix.
 *
 * Game: places model vertices (positions) in the current matrix's space before a draw.
 * In: count; destination and source arrays of 16-byte records (xyz and a word copied
 *   unchanged), in host byte order; the matrix matrix_stack_top.
 * Out: nothing.
 * Side effects: writes each destination record (in place works); nothing for count 0, where
 *   retail would loop 2^32 times.
 * Confirmed: written from the decomp's C reference and the paired-
 *   single arithmetic of the asm (the development notes, the asm-owned render boundaries).
 */
void vertex_transform_points(u32 count, f32 *dst, const f32 *src)
{
    f32 (*m)[4] = matrix_stack_top;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count != 0; count--, src += 4, dst += 4) {
        const float32x4_t a = vld1q_f32(src); /* x y z and the word */
        float32x4_t position = vmlaq_lane_f32(columns.w, columns.x, vget_low_f32(a), 0);
        __builtin_prefetch(src + 32);
        position = vmlaq_lane_f32(position, columns.y, vget_low_f32(a), 1);
        position = vmlaq_lane_f32(position, columns.z, vget_high_f32(a), 0);
        vst1q_u32((u32 *)dst, vsetq_lane_u32(vgetq_lane_u32(vreinterpretq_u32_f32(a), 3), vreinterpretq_u32_f32(position), 3));
    }
#endif
    for (; count != 0; count--) {
        f32 x = src[0];
        f32 y = src[1];
        f32 z = src[2];
        u32 w = ((const u32 *)src)[3];

        dst[0] = row_point(m[0], x, y, z);
        dst[1] = row_point(m[1], x, y, z);
        dst[2] = row_point(m[2], x, y, z);
        ((u32 *)dst)[3] = w;
        src += 4;
        dst += 4;
    }
}

/* --- 0x802A5AD0: transform points by the current 3x4 matrix, second copy --- */

/*
 * Override for src/matching/fn_802A5AD0.c (transform points by the current 3x4
 * matrix, second copy), whole-function asm, written from its C reference in
 * the decompiled source (byte-identical to vertex_transform_points) and the paired-single
 * arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_points / vertex_transform_points_copy)
 * (see the development notes).
 *
 * For `count` 16-byte records, the xyz of each becomes M·(x, y, z, 1) with M the
 * row-major 3x4 matrix at matrix_stack_top, and the fourth word is copied unchanged.
 * The vertex data is in host byte order (src/formats/model_data.c), as vertex_transform_packed_points
 * reads it. Each row is evaluated as the paired singles do: (m0·x + m2·z) and
 * (m1·y + m3·1) as two fused multiply-adds over single-rounded products, then their
 * sum. A record's inputs are read before its outputs are written, so `dst == src`
 * works as in retail.
 *
 * Retail runs a ctr loop that needs count >= 1 (0 would run it 2^32 times); the host
 * transforms nothing for 0.
 */

void vertex_transform_points_copy(u32 count, f32 *dst, const f32 *src)
{
    f32 (*m)[4] = matrix_stack_top;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count != 0; count--, src += 4, dst += 4) {
        const float32x4_t a = vld1q_f32(src); /* x y z and the word */
        float32x4_t position = vmlaq_lane_f32(columns.w, columns.x, vget_low_f32(a), 0);
        __builtin_prefetch(src + 32);
        position = vmlaq_lane_f32(position, columns.y, vget_low_f32(a), 1);
        position = vmlaq_lane_f32(position, columns.z, vget_high_f32(a), 0);
        vst1q_u32((u32 *)dst, vsetq_lane_u32(vgetq_lane_u32(vreinterpretq_u32_f32(a), 3), vreinterpretq_u32_f32(position), 3));
    }
#endif
    for (; count != 0; count--) {
        f32 x = src[0];
        f32 y = src[1];
        f32 z = src[2];
        u32 w = ((const u32 *)src)[3];

        dst[0] = row_point(m[0], x, y, z);
        dst[1] = row_point(m[1], x, y, z);
        dst[2] = row_point(m[2], x, y, z);
        ((u32 *)dst)[3] = w;
        src += 4;
        dst += 4;
    }
}

/* --- 0x802A5B48: transform position/normal records by the current 3x4 matrix --- */

/*
 * Override for src/matching/fn_802A5B48.c (transform position/normal records by the
 * current 3x4 matrix), whole-function asm, written from its C reference in
 * the decompiled source and the paired-single arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_position_normal_records / vertex_transform_position_normal_records_copy
 * and vertex_transform_position_normal_pairs).
 *
 * For `count` 28-byte records: the position (words 0-2) becomes M·(x, y, z, 1) and
 * the normal (words 3-5) the 3x3 part M·(nx, ny, nz), not renormalised; word 6 is
 * copied unchanged. M is the row-major 3x4 matrix at matrix_stack_top; the vertex data
 * is in host byte order (src/formats/model_data.c), as vertex_transform_packed_points reads it.
 *
 * Position rows are evaluated as the paired singles do: (m0·x + m2·z) and
 * (m1·y + m3·1) as two fused multiply-adds over single-rounded products, then their
 * sum. Normal rows are (m0·nx + m1·ny) rounded, then m2·nz fused onto it. A record's
 * inputs are read before its outputs are written, so `dst == src` works as in retail.
 *
 * Retail runs a ctr loop that needs count >= 1 (0 would run it 2^32 times); the host
 * transforms nothing for 0.
 */

void vertex_transform_position_normal_records(u32 count, f32 *dst, const f32 *src)
{
    f32 (*m)[4] = matrix_stack_top;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count != 0; count--, src += 7, dst += 7) {
        const u32 word = ((const u32 *)src)[6];
        float32x4_t position, normal;
        __builtin_prefetch(src + 56);
        transform_pair(&columns, src, &position, &normal);
        store_pair(dst, position, normal);
        ((u32 *)dst)[6] = word;
    }
#endif
    for (; count != 0; count--) {
        f32 x = src[0];
        f32 y = src[1];
        f32 z = src[2];
        f32 nx = src[3];
        f32 ny = src[4];
        f32 nz = src[5];
        u32 word = ((const u32 *)src)[6];

        dst[0] = row_point(m[0], x, y, z);
        dst[1] = row_point(m[1], x, y, z);
        dst[2] = row_point(m[2], x, y, z);
        dst[3] = row_normal(m[0], nx, ny, nz);
        dst[4] = row_normal(m[1], nx, ny, nz);
        dst[5] = row_normal(m[2], nx, ny, nz);
        ((u32 *)dst)[6] = word;
        src += 7;
        dst += 7;
    }
}

/* --- 0x802A5D20: transform position/normal records by the current 3x4 matrix, second copy --- */

/*
 * Override for src/matching/fn_802A5D20.c (transform position/normal records by the
 * current 3x4 matrix, second copy), whole-function asm, written from its C reference
 * (byte-identical to vertex_transform_position_normal_records) and the paired-single
 * arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_position_normal_records / vertex_transform_position_normal_records_copy
 * and vertex_transform_position_normal_pairs).
 *
 * For `count` 28-byte records: the position (words 0-2) becomes M·(x, y, z, 1) and
 * the normal (words 3-5) the 3x3 part M·(nx, ny, nz), not renormalised; word 6 is
 * copied unchanged. M is the row-major 3x4 matrix at matrix_stack_top; the vertex data
 * is in host byte order (src/formats/model_data.c), as vertex_transform_packed_points reads it.
 *
 * Position rows are evaluated as the paired singles do: (m0·x + m2·z) and
 * (m1·y + m3·1) as two fused multiply-adds over single-rounded products, then their
 * sum. Normal rows are (m0·nx + m1·ny) rounded, then m2·nz fused onto it. A record's
 * inputs are read before its outputs are written, so `dst == src` works as in retail.
 *
 * Retail runs a ctr loop that needs count >= 1 (0 would run it 2^32 times); the host
 * transforms nothing for 0.
 */

void vertex_transform_position_normal_records_copy(u32 count, f32 *dst, const f32 *src)
{
    f32 (*m)[4] = matrix_stack_top;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count != 0; count--, src += 7, dst += 7) {
        const u32 word = ((const u32 *)src)[6];
        float32x4_t position, normal;
        __builtin_prefetch(src + 56);
        transform_pair(&columns, src, &position, &normal);
        store_pair(dst, position, normal);
        ((u32 *)dst)[6] = word;
    }
#endif
    for (; count != 0; count--) {
        f32 x = src[0];
        f32 y = src[1];
        f32 z = src[2];
        f32 nx = src[3];
        f32 ny = src[4];
        f32 nz = src[5];
        u32 word = ((const u32 *)src)[6];

        dst[0] = row_point(m[0], x, y, z);
        dst[1] = row_point(m[1], x, y, z);
        dst[2] = row_point(m[2], x, y, z);
        dst[3] = row_normal(m[0], nx, ny, nz);
        dst[4] = row_normal(m[1], nx, ny, nz);
        dst[5] = row_normal(m[2], nx, ny, nz);
        ((u32 *)dst)[6] = word;
        src += 7;
        dst += 7;
    }
}

/* --- 0x802A5EF8: transform packed points by the current matrix (the library routine) --- */

void vertex_transform_packed_points(u32 count, void *output, const void *input)
{
    fn_80239108(matrix_stack_top, input, output, count);
}

/* --- 0x802A5F2C: weighted position and normal transform --- */

/*
 * Override for src/matching/fn_802A5F2C.c (weighted position/normal transform into an
 * indexed table), whole-function asm, written from its C reference in
 * the decompiled source and the paired-single arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (vertex_transform_weighted) (see
 * the development notes).
 *
 * For `count` 28-byte source records: the position (words 0-2) is transformed by the
 * full 3x4 matrix at matrix_stack_top and the normal (words 3-5) by its 3x3 part, as
 * vertex_transform_position_normal_records does. Word 6 holds the destination index in its low 16 bits and the
 * weight in its high 16 bits, scaled by vertex_weight_scale; the destination is the 24-byte
 * record `dst + index * 0x18`. Without accumulation (`mode` bits 8-15 clear) it gets
 * w·pos and w·nrm. With accumulation the position becomes old + w·pos (fused), but the
 * normal becomes nrm + w·nrm (fused): retail loads the old normal and then adds the
 * freshly transformed normal in its place, so each accumulation replaces the normal
 * with (1 + w)·nrm. That retail slip is kept; fixing it would change
 * lighting on multi-weight vertices. The vertex data, word 6 included, is in host
 * byte order (src/formats/model_data.c), as vertex_transform_packed_points reads it.
 *
 * Retail converts the weight through the 0x43300000 double bias, which is exact for a
 * 16-bit value, then rounds the product to single. Retail's loop (subic./bne) needs
 * count >= 1 (0 would run it 2^32 times); the host transforms nothing for 0.
 */

/*
 * vertex_transform_weighted: weighted position and normal transform into an indexed table.
 *
 * Game: blends a model's vertices from several matrices, as for skinned models (inferred:
 *   each source record carries a weight and a destination index).
 * In: count; the 24-byte destination table; 28-byte source records (position, normal, index
 *   and weight word, in host byte order); mode (bits 8-15 accumulate); the matrix
 *   matrix_stack_top and weight scale vertex_weight_scale.
 * Out: nothing.
 * Side effects: writes or accumulates w * position and w * normal; accumulating replaces the
 *   normal with (1 + w) * normal, retail's slip, kept because fixing it would change the
 *   lighting of multi-weight vertices.
 * Confirmed: written from the decomp's C reference and the asm; the
 *   kept quirk is named in the development notes section 5.1.
 */
void vertex_transform_weighted(u32 count, f32 *dst, const f32 *src, u32 mode)
{
    f32 (*m)[4] = matrix_stack_top;
    u32 accumulate = (mode >> 8) & 0xFF;
    f32 scale = vertex_weight_scale;

#if defined(__ARM_NEON) && !defined(__aarch64__)
    const Columns columns = matrix_columns(m);
    for (; count != 0; count--, src += 7) {
        const u32 word = ((const u32 *)src)[6];
        const f32 w = (f32)(word >> 16) * scale;
        f32 *out = dst + (word & 0xFFFF) * 6;
        float32x4_t position, normal;
        __builtin_prefetch(src + 56);
        transform_pair(&columns, src, &position, &normal);
        if (accumulate == 0) {
            position = vmulq_n_f32(position, w);
            normal = vmulq_n_f32(normal, w);
        } else {
            position = vmlaq_n_f32(vcombine_f32(vld1_f32(out), vld1_dup_f32(out + 2)), position, w);
            normal = vmlaq_n_f32(normal, normal, w);
        }
        store_pair(out, position, normal);
    }
#endif
    for (; count != 0; count--) {
        f32 pos[3];
        f32 nrm[3];
        u32 word = ((const u32 *)src)[6];
        f32 w = (f32)(word >> 16) * scale;
        f32 *out = dst + (word & 0xFFFF) * 6;
        int i;

        pos[0] = row_point(m[0], src[0], src[1], src[2]);
        pos[1] = row_point(m[1], src[0], src[1], src[2]);
        pos[2] = row_point(m[2], src[0], src[1], src[2]);
        nrm[0] = row_normal(m[0], src[3], src[4], src[5]);
        nrm[1] = row_normal(m[1], src[3], src[4], src[5]);
        nrm[2] = row_normal(m[2], src[3], src[4], src[5]);
        src += 7;

        if (accumulate == 0) {
            for (i = 0; i < 3; i++) {
                out[i] = w * pos[i];
                out[3 + i] = w * nrm[i];
            }
        } else {
            for (i = 0; i < 3; i++) {
                out[i] = __builtin_fmaf(pos[i], w, out[i]);
                out[3 + i] = __builtin_fmaf(nrm[i], w, nrm[i]);
            }
        }
    }
}
