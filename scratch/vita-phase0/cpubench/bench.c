/* The port's own hot float code, timed the same way on the Mac and the Vita: the chunk
 * drawers' vertex transform (src/engine/render/vertex_transform.c, which rounds like the
 * paired singles through fmaf) and aurora's C_MTXConcat. Built twice on the Vita: as is,
 * and with fmaf as a plain multiply-add (VFPv3 has no fused multiply-add instruction, so
 * fmaf is a library routine there). */
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef NO_FMA
#define fmaf(a, b, c) ((a) * (b) + (c))
#endif

typedef unsigned int u32;
typedef float f32;
f32 (*matrix_stack_top)[4];
f32 vertex_weight_scale = 1.0f;
void fn_80239108(const void *matrix, const void *input, void *output, u32 count) {
    (void)matrix; (void)input; (void)output; (void)count;
}
#include "../../../src/engine/render/vertex_transform.c"

typedef f32 Mtx[3][4];
static void concat(const Mtx a, const Mtx b, Mtx m) {
    for (int r = 0; r < 3; r++) {
        m[r][0] = 0 + a[r][2] * b[2][0] + ((a[r][0] * b[0][0]) + (a[r][1] * b[1][0]));
        m[r][1] = 0 + a[r][2] * b[2][1] + ((a[r][0] * b[0][1]) + (a[r][1] * b[1][1]));
        m[r][2] = 0 + a[r][2] * b[2][2] + ((a[r][0] * b[0][2]) + (a[r][1] * b[1][2]));
        m[r][3] = a[r][3] + (a[r][2] * b[2][3] + (a[r][0] * b[0][3] + (a[r][1] * b[1][3])));
    }
}

extern unsigned long long bench_now_us(void);

#define VERTS 1024
static f32 src[VERTS * 6], dst[VERTS * 6];
static Mtx mats[64];

/* Runs each workload for a fixed amount of work; prints microseconds and a checksum. */
void cpubench_run(void (*print)(const char *line)) {
    char line[160];
    unsigned long long t0, t1;
    double sum = 0;
    Mtx m = {{0.9f, -0.1f, 0.2f, 3.0f}, {0.1f, 0.95f, -0.2f, -1.0f}, {-0.2f, 0.2f, 0.9f, 2.0f}};
    for (int i = 0; i < VERTS * 6; i++) src[i] = (f32)((i * 37) % 101) * 0.01f - 0.5f;
    for (int i = 0; i < 64; i++) memcpy(mats[i], m, sizeof m), mats[i][0][3] += i * 0.01f;
    matrix_stack_top = m;

    t0 = bench_now_us();
    for (int k = 0; k < 2000; k++) vertex_transform_position_normal_pairs(VERTS, dst, src);
    t1 = bench_now_us();
    for (int i = 0; i < VERTS * 6; i++) sum += dst[i];
    snprintf(line, sizeof line, "vertex_transform_position_normal_pairs: 2,048,000 vertices in %llu us (%.1f ns each), sum %.4f",
             t1 - t0, (t1 - t0) * 1000.0 / 2048000, sum);
    print(line);

    sum = 0;
    t0 = bench_now_us();
    for (int k = 0; k < 2000; k++) vertex_transform_points(VERTS, dst, src);
    t1 = bench_now_us();
    for (int i = 0; i < VERTS * 4; i++) sum += dst[i];
    snprintf(line, sizeof line, "vertex_transform_points: 2,048,000 points in %llu us (%.1f ns each), sum %.4f",
             t1 - t0, (t1 - t0) * 1000.0 / 2048000, sum);
    print(line);

    sum = 0;
    t0 = bench_now_us();
    for (int k = 0; k < 40000; k++)
        for (int i = 0; i < 63; i++) concat(mats[i], mats[(i + k) & 63], mats[i + 1 < 64 ? i + 1 : 0]);
    t1 = bench_now_us();
    for (int i = 0; i < 64; i++) sum += mats[i][1][3];
    snprintf(line, sizeof line, "MTXConcat: 2,520,000 in %llu us (%.1f ns each), sum %.4g", t1 - t0,
             (t1 - t0) * 1000.0 / 2520000, sum);
    print(line);
}
