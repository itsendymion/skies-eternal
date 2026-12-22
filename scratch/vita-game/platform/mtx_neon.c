/* aurora's matrix product (lib/dolphin/mtx/mtx.c) for the Vita's NEON unit: the same products,
 * summed in another order. runtime.py gives aurora's own version another name. */
#include <arm_neon.h>
#include <dolphin/mtx.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef VITA_EXACT /* an exact build keeps aurora's, as the Mac does */
void C_MTXConcat(const Mtx a, const Mtx b, Mtx ab) {
    const float32x4_t b0 = vld1q_f32(b[0]), b1 = vld1q_f32(b[1]), b2 = vld1q_f32(b[2]);
    float32x4_t row[3];
    for (int i = 0; i < 3; i++) {
        const float32x4_t a_row = vld1q_f32(a[i]);
        float32x4_t sum = vmulq_lane_f32(b0, vget_low_f32(a_row), 0);
        sum = vmlaq_lane_f32(sum, b1, vget_low_f32(a_row), 1);
        sum = vmlaq_lane_f32(sum, b2, vget_high_f32(a_row), 0);
        row[i] = vaddq_f32(sum, vsetq_lane_f32(vgetq_lane_f32(a_row, 3), vdupq_n_f32(0.0f), 3));
    }
    vst1q_f32(ab[0], row[0]); /* stored last: ab may be a or b */
    vst1q_f32(ab[1], row[1]);
    vst1q_f32(ab[2], row[2]);
}
#endif

/* A node's move, turns and size put into the current matrix in one pass (src/engine/render/matrix.c and motion.c),
 * where the game builds a matrix for each and multiplies. A product with such a matrix changes one to three columns,
 * and the rest of it is times 1 and plus 0: the sums left are C_MTXConcat's above, in its order, so the result is the
 * same to the bit (node_check below). The four columns are held three rows deep in a register each. */
typedef float32x4x4_t columns;
static inline columns load_columns(const Mtx m) {
    const float32x2x4_t two = vld4_f32(m[0]);
    const float32x2x4_t third = vld4_lane_f32(m[2], two, 0);
    columns c;
    for (int i = 0; i < 4; i++) {
        c.val[i] = vcombine_f32(two.val[i], third.val[i]);
    }
    return c;
}
static inline void store_columns(Mtx m, const columns c) {
    float32x2x4_t two, third;
    for (int i = 0; i < 4; i++) {
        two.val[i] = vget_low_f32(c.val[i]), third.val[i] = vget_high_f32(c.val[i]);
    }
    vst4_f32(m[0], two);
    vst4_lane_f32(m[2], third, 0);
}
static inline void move(columns *c, const float *by) {
    float32x4_t sum = vmulq_n_f32(c->val[0], by[0]);
    sum = vmlaq_n_f32(sum, c->val[1], by[1]);
    sum = vmlaq_n_f32(sum, c->val[2], by[2]);
    c->val[3] = vaddq_f32(sum, c->val[3]);
}
static inline void size(columns *c, const float *by) {
    for (int i = 0; i < 3; i++) {
        c->val[i] = vmulq_n_f32(c->val[i], by[i]);
    }
}
/* The sine and cosine of a whole-number angle, 65536 to the turn: kept, since most joints hold still from frame to
 * frame. The game's thread alone asks. */
static inline void turn(columns *c, int angle, int from, int to) {
    static struct { int angle; float sine, cosine; } kept[1024];
    const unsigned at = (unsigned)(angle ^ angle >> 10) & 1023;
    if (angle == 0) {
        return;
    }
    if (kept[at].angle != angle) {
        const float radians = (float)angle * 9.587378e-5f;
        kept[at].angle = angle, kept[at].sine = sinf(radians), kept[at].cosine = cosf(radians);
    }
    const float s = kept[at].sine, o = kept[at].cosine;
    const float32x4_t a = c->val[from], b = c->val[to];
    c->val[from] = vmlaq_n_f32(vmulq_n_f32(a, o), b, s);
    c->val[to] = vmlaq_n_f32(vmulq_n_f32(a, -s), b, o);
}
static inline void turns(columns *c, const int *angles, int z_last) {
    if (!z_last) {
        turn(c, angles[2], 0, 1);
    }
    turn(c, angles[1], 2, 0);
    turn(c, angles[0], 1, 2);
    if (z_last) {
        turn(c, angles[2], 0, 1);
    }
}
void vita_matrix_move(Mtx m, const float *by) {
    columns c = load_columns(m);
    move(&c, by);
    store_columns(m, c);
}
void vita_matrix_turns(Mtx m, const int *angles, int z_last) {
    columns c = load_columns(m);
    turns(&c, angles, z_last);
    store_columns(m, c);
}
void vita_matrix_size(Mtx m, const float *by) {
    columns c = load_columns(m);
    size(&c, by);
    store_columns(m, c);
}
void vita_matrix_node(Mtx m, const float *by, const int *angles, int z_last, const float *scale) {
    columns c = load_columns(m);
    move(&c, by);
    turns(&c, angles, z_last);
    size(&c, scale);
    store_columns(m, c);
}

/* VITA_NODE_CHECK=1: 200,000 random nodes both ways at the start. */
void vita_node_check(void) {
    unsigned seed = 1, wrong = 0, zeros = 0;
#define RANDOM() (seed = seed * 1664525u + 1013904223u, (int)(seed >> 8))
#define PART(range) ((float)(RANDOM() % 20001 - 10000) * (range) * 1e-4f)
    for (int n = 0; n < 200000; n++) {
        Mtx plain, quick, by;
        float position[3], scale[3];
        int angles[3];
        const int z_last = RANDOM() & 1;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 4; j++) {
                plain[i][j] = quick[i][j] = PART(j == 3 ? 5000.0f : 1.0f);
            }
            position[i] = (RANDOM() & 7) == 0 ? 0.0f : PART(300.0f);
            scale[i] = (RANDOM() & 1) != 0 ? 1.0f : PART(3.0f);
            angles[i] = (RANDOM() & 3) == 0 ? 0 : RANDOM() % 131072 - 65536;
        }
        C_MTXTrans(by, position[0], position[1], position[2]);
        C_MTXConcat(plain, by, plain);
        for (int i = 0; i < 3; i++) {
            const int axis = z_last ? "\1\0\2"[i] : "\2\1\0"[i];
            if (angles[axis] != 0) {
                C_MTXRotRad(by, "XYZ"[axis], (float)angles[axis] * 9.587378e-5f);
                C_MTXConcat(plain, by, plain);
            }
        }
        C_MTXScale(by, scale[0], scale[1], scale[2]);
        C_MTXConcat(plain, by, plain);
        vita_matrix_node(quick, position, angles, z_last, scale);
        for (int i = 0; i < 12; i++) {
            if (memcmp(&plain[0][i], &quick[0][i], 4) != 0) {
                *(plain[0][i] == 0.0f && quick[0][i] == 0.0f ? &zeros : &wrong) += 1;
            }
        }
    }
    fprintf(stderr, "node check: %u numbers of 2400000 differ, %u zeros by their sign\n", wrong, zeros);
}
