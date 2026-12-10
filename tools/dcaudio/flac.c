/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * A FLAC encoder for 16-bit stereo 44.1 kHz (flac.h), written for dcaudio from the format's
 * specification (https://xiph.org/flac/format.html).
 *
 * Blocks of 4096 frames. Each block codes its two channels as left and right, left and
 * side, side and right, or mid and side, whichever comes out smallest, and each channel
 * as a constant, verbatim, the best of the fixed polynomial predictors of order 0 to 4,
 * or a linear predictor of up to order 12, whichever is smallest, with its residual
 * Rice-coded in up to 256 partitions, much as the reference encoder's default level
 * does (on the soundtrack it comes within a percent of `flac -5`, file by file). A seek
 * table points at every fifth block (about half a second), so a player finds a loop
 * start without decoding the song from its beginning, and STREAMINFO carries the MD5 of
 * the samples, so `flac -t` can check a file against what was rendered.
 */
#include "flac.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define BLOCK 4096
#define RATE 44100
#define SEEK_EVERY 5 /* blocks between seek points */
#define MAX_FIXED 4
#define MAX_LPC 12       /* the most the format's streamable subset allows at 44.1 kHz */
#define LPC_PRECISION 12 /* the coefficients' bits, as the reference encoder takes for 4096 */
#define PI 3.14159265358979323846
#define MAX_PARTITION_ORDER 8

/* ---- Bits, most significant first --------------------------------------------------- */

typedef struct Bits {
    uint8_t *data;
    size_t size, cap;
    uint64_t pending; /* the low `count` bits are not written yet */
    int count;
    int failed;
} Bits;

static void put_byte(Bits *b, uint8_t byte) {
    if (b->size == b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 1 << 16;
        uint8_t *data = realloc(b->data, cap);
        if (data == NULL) {
            b->failed = 1;
            return;
        }
        b->data = data, b->cap = cap;
    }
    b->data[b->size++] = byte;
}

/* The low `n` bits of value, n at most 32. */
static void put(Bits *b, uint32_t value, int n) {
    if (n == 0)
        return;
    b->pending = b->pending << n | (value & (n == 32 ? 0xFFFFFFFFu : (1u << n) - 1));
    b->count += n;
    while (b->count >= 8) {
        b->count -= 8;
        put_byte(b, (uint8_t)(b->pending >> b->count));
    }
}

static void put_signed(Bits *b, int32_t value, int n) {
    put(b, (uint32_t)value, n);
}

static void align(Bits *b) {
    if (b->count > 0)
        put(b, 0, 8 - b->count);
}

/* ---- Checksums ---------------------------------------------------------------------- */

static uint8_t crc8(const uint8_t *p, size_t n) {
    uint8_t crc = 0;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++)
            crc = (uint8_t)(crc & 0x80 ? crc << 1 ^ 0x07 : crc << 1);
    }
    return crc;
}

static uint16_t crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0;
    while (n--) {
        crc ^= (uint16_t)(*p++ << 8);
        for (int i = 0; i < 8; i++)
            crc = (uint16_t)(crc & 0x8000 ? crc << 1 ^ 0x8005 : crc << 1);
    }
    return crc;
}

/* ---- Subframes ---------------------------------------------------------------------- */

enum { CONSTANT, VERBATIM, FIXED, LPC };

typedef struct Plan {
    int kind;
    int order;     /* FIXED, LPC */
    int precision; /* LPC: the coefficients' bits */
    int shift;     /* LPC */
    int32_t coefficient[MAX_LPC];
    int partition_order;
    int wide; /* 5-bit Rice parameters */
    uint8_t parameter[1 << MAX_PARTITION_ORDER];
    uint64_t bits;
} Plan;

static uint32_t fold(int32_t v) {
    return (uint32_t)v << 1 ^ (uint32_t)(v >> 31);
}

/* The fixed predictor's residual of order `order` at sample i (i >= order). */
static int32_t fixed_residual(const int32_t *x, int i, int order) {
    switch (order) {
    case 0:
        return x[i];
    case 1:
        return x[i] - x[i - 1];
    case 2:
        return x[i] - 2 * x[i - 1] + x[i - 2];
    case 3:
        return x[i] - 3 * x[i - 1] + 3 * x[i - 2] - x[i - 3];
    default:
        return x[i] - 4 * x[i - 1] + 6 * x[i - 2] - 4 * x[i - 3] + x[i - 4];
    }
}

/* The plan's residual from sample `order` on; 0 if an LPC residual overflows 32 bits. */
static int residual(const int32_t *x, int n, const Plan *p, int32_t *out) {
    for (int i = p->order; i < n; i++) {
        if (p->kind == FIXED) {
            out[i] = fixed_residual(x, i, p->order);
            continue;
        }
        int64_t sum = 0;
        for (int j = 0; j < p->order; j++)
            sum += (int64_t)p->coefficient[j] * x[i - j - 1];
        int64_t r = x[i] - (sum >> p->shift);
        if (r < -(INT64_C(1) << 30) || r >= INT64_C(1) << 30)
            return 0;
        out[i] = (int32_t)r;
    }
    return 1;
}

/* The Rice parameter for `count` folded values summing to `sum`, and its cost in bits
 * (count * (k + 1) for the stop bits and low bits, about sum >> k for the quotients). */
static int rice_parameter(uint64_t sum, uint32_t count, uint64_t *bits) {
    int best = 0;
    uint64_t best_bits = UINT64_MAX;
    int k = 0;
    while (k < 30 && ((uint64_t)count << (k + 1)) < sum)
        k++;
    for (int t = k > 0 ? k - 1 : 0; t <= k + 1 && t <= 30; t++) {
        uint64_t cost = (uint64_t)count * (uint64_t)(t + 1) + (sum >> t);
        if (cost < best_bits)
            best = t, best_bits = cost;
    }
    *bits = best_bits;
    return best;
}

/* Partitions the residual and picks each partition's Rice parameter; returns the
 * residual's cost in bits. */
static uint64_t partition(const int32_t *res, int n, Plan *p) {
    int finest = 0;
    while (finest < MAX_PARTITION_ORDER && n % (2 << finest) == 0 && (n >> (finest + 1)) > p->order)
        finest++;
    uint64_t sums[1 << MAX_PARTITION_ORDER];
    uint32_t counts[1 << MAX_PARTITION_ORDER];
    int parts = 1 << finest, size = n >> finest;
    for (int part = 0; part < parts; part++) {
        int from = part == 0 ? p->order : part * size, to = (part + 1) * size;
        sums[part] = 0;
        for (int i = from; i < to; i++)
            sums[part] += fold(res[i]);
        counts[part] = (uint32_t)(to - from);
    }
    uint64_t best_bits = UINT64_MAX;
    for (int po = finest;; po--) {
        uint64_t bits = 2 + 4;
        uint8_t parameter[1 << MAX_PARTITION_ORDER];
        int wide = 0;
        for (int part = 0; part < (1 << po); part++) {
            uint64_t cost;
            parameter[part] = (uint8_t)rice_parameter(sums[part], counts[part], &cost);
            wide |= parameter[part] > 14;
            bits += cost;
        }
        bits += (uint64_t)(wide ? 5 : 4) << po;
        if (bits < best_bits) {
            best_bits = bits;
            p->partition_order = po;
            p->wide = wide;
            memcpy(p->parameter, parameter, (size_t)1 << po);
        }
        if (po == 0)
            break;
        for (int part = 0; part < (1 << (po - 1)); part++) {
            sums[part] = sums[2 * part] + sums[2 * part + 1];
            counts[part] = counts[2 * part] + counts[2 * part + 1];
        }
    }
    return best_bits;
}

/* The linear predictor for x: the autocorrelation of the block under a Tukey window, the
 * Levinson-Durbin recursion for every order up to MAX_LPC, the order whose error promises
 * the fewest bits, and its coefficients quantised to LPC_PRECISION bits as the reference
 * encoder does (carrying each one's rounding error into the next). 0 when there is none. */
static int lpc_plan(const int32_t *x, int n, int bps, Plan *p) {
    double w[BLOCK], r[MAX_LPC + 1], a[MAX_LPC + 1], error[MAX_LPC + 1], lpc[MAX_LPC][MAX_LPC];
    int taper = n / 4; /* Tukey(0.5): a raised cosine over each quarter */
    for (int i = 0; i < n; i++) {
        double g = 1.0;
        if (i < taper)
            g = 0.5 - 0.5 * cos(PI * i / taper);
        else if (i >= n - taper)
            g = 0.5 - 0.5 * cos(PI * (n - 1 - i) / taper);
        w[i] = x[i] * g;
    }
    for (int lag = 0; lag <= MAX_LPC; lag++) {
        double sum = 0.0;
        for (int i = lag; i < n; i++)
            sum += w[i] * w[i - lag];
        r[lag] = sum;
    }
    if (r[0] <= 0.0)
        return 0;
    double err = r[0];
    int orders = 0;
    memset(a, 0, sizeof a);
    for (int m = 0; m < MAX_LPC; m++) {
        double k = -r[m + 1];
        for (int j = 0; j < m; j++)
            k -= a[j] * r[m - j];
        k /= err;
        double next[MAX_LPC];
        for (int j = 0; j < m; j++)
            next[j] = a[j] + k * a[m - 1 - j];
        next[m] = k;
        memcpy(a, next, sizeof(double) * (size_t)(m + 1));
        err *= 1.0 - k * k;
        if (!(err > 0.0))
            break;
        for (int j = 0; j <= m; j++)
            lpc[m][j] = -a[j]; /* x[i] is predicted as the sum of lpc[j] * x[i - j - 1] */
        error[m + 1] = err;
        orders = m + 1;
    }
    if (orders == 0)
        return 0;
    int order = 1;
    double best = 1e300;
    for (int m = 1; m <= orders; m++) {
        double per_sample = 0.5 * log2(0.5 * error[m] / n); /* the residual's bits, as the reference encoder expects them */
        double bits = (per_sample > 0.0 ? per_sample : 0.0) * (n - m) + (double)m * (bps + LPC_PRECISION);
        if (bits < best)
            best = bits, order = m;
    }

    double cmax = 0.0;
    for (int j = 0; j < order; j++)
        cmax = fabs(lpc[order - 1][j]) > cmax ? fabs(lpc[order - 1][j]) : cmax;
    if (!(cmax > 0.0))
        return 0;
    int log2cmax;
    frexp(cmax, &log2cmax);
    int shift = LPC_PRECISION - 1 - log2cmax;
    if (shift > 15)
        shift = 15;
    if (shift < 0)
        return 0;
    int32_t qmax = (1 << (LPC_PRECISION - 1)) - 1, qmin = -(1 << (LPC_PRECISION - 1));
    double carry = 0.0;
    for (int j = 0; j < order; j++) {
        carry += lpc[order - 1][j] * (double)(1 << shift);
        long q = lround(carry);
        q = q > qmax ? qmax : q < qmin ? qmin : q;
        carry -= (double)q;
        p->coefficient[j] = (int32_t)q;
    }
    p->kind = LPC;
    p->order = order;
    p->precision = LPC_PRECISION;
    p->shift = shift;
    return 1;
}

static Plan plan(const int32_t *x, int n, int bps) {
    Plan best, p;
    int32_t res[BLOCK];
    memset(&best, 0, sizeof best);
    int i;
    for (i = 1; i < n && x[i] == x[0]; i++)
        ;
    if (i == n) {
        best.kind = CONSTANT;
        best.bits = 8 + (uint64_t)bps;
        return best;
    }
    best.kind = VERBATIM;
    best.bits = 8 + (uint64_t)n * (uint64_t)bps;
    if (n <= 2 * MAX_LPC)
        return best;

    /* The fixed order whose residual is smallest in sum. */
    uint64_t total[MAX_FIXED + 1] = {0};
    for (i = MAX_FIXED; i < n; i++)
        for (int order = 0; order <= MAX_FIXED; order++) {
            int32_t r = fixed_residual(x, i, order);
            total[order] += (uint64_t)(r < 0 ? -(int64_t)r : r);
        }
    memset(&p, 0, sizeof p);
    p.kind = FIXED;
    for (int order = 1; order <= MAX_FIXED; order++)
        if (total[order] < total[p.order])
            p.order = order;
    residual(x, n, &p, res);
    p.bits = 8 + (uint64_t)p.order * (uint64_t)bps + partition(res, n, &p);
    if (p.bits < best.bits)
        best = p;

    memset(&p, 0, sizeof p);
    if (lpc_plan(x, n, bps, &p) && residual(x, n, &p, res)) {
        p.bits = 8 + (uint64_t)p.order * (uint64_t)(bps + p.precision) + 4 + 5 + partition(res, n, &p);
        if (p.bits < best.bits)
            best = p;
    }
    return best;
}

static void put_subframe(Bits *b, const int32_t *x, int n, int bps, const Plan *p) {
    int32_t res[BLOCK];
    switch (p->kind) {
    case CONSTANT:
        put(b, 0x00, 8);
        put_signed(b, x[0], bps);
        return;
    case VERBATIM:
        put(b, 0x02, 8);
        for (int i = 0; i < n; i++)
            put_signed(b, x[i], bps);
        return;
    }
    put(b, (uint32_t)(p->kind == FIXED ? 0x08 | p->order : 0x20 | (p->order - 1)) << 1, 8);
    for (int i = 0; i < p->order; i++)
        put_signed(b, x[i], bps);
    if (p->kind == LPC) {
        put(b, (uint32_t)(p->precision - 1), 4);
        put_signed(b, p->shift, 5);
        for (int j = 0; j < p->order; j++)
            put_signed(b, p->coefficient[j], p->precision);
    }
    residual(x, n, p, res);
    put(b, p->wide ? 1 : 0, 2);
    put(b, (uint32_t)p->partition_order, 4);
    int size = n >> p->partition_order;
    for (int part = 0; part < (1 << p->partition_order); part++) {
        int k = p->parameter[part];
        put(b, (uint32_t)k, p->wide ? 5 : 4);
        for (int i = part == 0 ? p->order : part * size; i < (part + 1) * size; i++) {
            uint32_t u = fold(res[i]);
            uint32_t q = u >> k;
            while (q >= 32)
                put(b, 0, 32), q -= 32;
            put(b, 1, (int)q + 1);
            put(b, u, k);
        }
    }
}

/* ---- Frames ------------------------------------------------------------------------- */

static void put_frame(Bits *b, const int16_t *pcm, int n, uint32_t number) {
    static const int assignment[4] = {1, 8, 9, 10}; /* left-right, left-side, side-right, mid-side */
    int32_t left[BLOCK], right[BLOCK], mid[BLOCK], side[BLOCK];
    for (int i = 0; i < n; i++) {
        left[i] = pcm[2 * i];
        right[i] = pcm[2 * i + 1];
        mid[i] = (left[i] + right[i]) >> 1;
        side[i] = left[i] - right[i];
    }
    Plan pl = plan(left, n, 16), pr = plan(right, n, 16), pm = plan(mid, n, 16), ps = plan(side, n, 17);
    uint64_t cost[4] = {pl.bits + pr.bits, pl.bits + ps.bits, ps.bits + pr.bits, pm.bits + ps.bits};
    int mode = 0;
    for (int m = 1; m < 4; m++)
        if (cost[m] < cost[mode])
            mode = m;

    size_t start = b->size;
    put(b, 0xFFF8, 16);                           /* sync, fixed block size */
    put(b, n == BLOCK ? 12 : 7, 4);               /* 4096, or 16 bits of size - 1 below */
    put(b, 9, 4);                                 /* 44.1 kHz */
    put(b, (uint32_t)assignment[mode], 4);
    put(b, 4 << 1, 4);                            /* 16 bits, reserved bit */
    if (number < 0x80) {                          /* the block's number, UTF-8 coded */
        put(b, number, 8);
    } else if (number < 0x800) {
        put(b, 0xC0 | number >> 6, 8), put(b, 0x80 | (number & 0x3F), 8);
    } else if (number < 0x10000) {
        put(b, 0xE0 | number >> 12, 8), put(b, 0x80 | (number >> 6 & 0x3F), 8), put(b, 0x80 | (number & 0x3F), 8);
    } else {
        put(b, 0xF0 | number >> 18, 8), put(b, 0x80 | (number >> 12 & 0x3F), 8);
        put(b, 0x80 | (number >> 6 & 0x3F), 8), put(b, 0x80 | (number & 0x3F), 8);
    }
    if (n != BLOCK)
        put(b, (uint32_t)(n - 1), 16);
    if (b->failed)
        return;
    put(b, crc8(b->data + start, b->size - start), 8);
    switch (mode) {
    case 0:
        put_subframe(b, left, n, 16, &pl), put_subframe(b, right, n, 16, &pr);
        break;
    case 1:
        put_subframe(b, left, n, 16, &pl), put_subframe(b, side, n, 17, &ps);
        break;
    case 2:
        put_subframe(b, side, n, 17, &ps), put_subframe(b, right, n, 16, &pr);
        break;
    default:
        put_subframe(b, mid, n, 16, &pm), put_subframe(b, side, n, 17, &ps);
        break;
    }
    align(b);
    if (b->failed)
        return;
    put(b, crc16(b->data + start, b->size - start), 16);
}

/* ---- MD5 (RFC 1321), STREAMINFO's signature of the samples ------------------------- */

static uint32_t rotl(uint32_t x, int c) {
    return x << c | x >> (32 - c);
}

static void md5_block(uint32_t h[4], const uint8_t *p) {
    static const uint32_t K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static const int R[16] = {7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21};
    uint32_t w[16], a = h[0], b = h[1], c = h[2], d = h[3];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[4 * i] | (uint32_t)p[4 * i + 1] << 8 | (uint32_t)p[4 * i + 2] << 16 |
               (uint32_t)p[4 * i + 3] << 24;
    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int g;
        if (i < 16)
            f = (b & c) | (~b & d), g = i;
        else if (i < 32)
            f = (d & b) | (~d & c), g = (5 * i + 1) & 15;
        else if (i < 48)
            f = b ^ c ^ d, g = (3 * i + 5) & 15;
        else
            f = c ^ (b | ~d), g = (7 * i) & 15;
        uint32_t t = d;
        d = c, c = b;
        b += rotl(a + f + K[i] + w[g], R[(i >> 4) * 4 + (i & 3)]);
        a = t;
    }
    h[0] += a, h[1] += b, h[2] += c, h[3] += d;
}

/* The MD5 of the samples as little-endian 16-bit values, interleaved, as FLAC defines it. */
static void md5_samples(const int16_t *pcm, long frames, uint8_t out[16]) {
    uint32_t h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    uint64_t bytes = (uint64_t)frames * 4;
    uint8_t block[64];
    size_t fill = 0;
    for (long i = 0; i < frames * 2; i++) {
        block[fill++] = (uint8_t)pcm[i];
        block[fill++] = (uint8_t)((uint16_t)pcm[i] >> 8);
        if (fill == 64)
            md5_block(h, block), fill = 0;
    }
    block[fill++] = 0x80;
    if (fill > 56) {
        memset(block + fill, 0, 64 - fill);
        md5_block(h, block), fill = 0;
    }
    memset(block + fill, 0, 56 - fill);
    for (int i = 0; i < 8; i++)
        block[56 + i] = (uint8_t)(bytes * 8 >> (8 * i));
    md5_block(h, block);
    for (int i = 0; i < 16; i++)
        out[i] = (uint8_t)(h[i / 4] >> (8 * (i % 4)));
}

/* ---- The stream --------------------------------------------------------------------- */

static void put64(Bits *b, uint64_t value) {
    put(b, (uint32_t)(value >> 32), 32);
    put(b, (uint32_t)value, 32);
}

int dc_flac_write(FILE *f, const int16_t *pcm, long frames) {
    long blocks = (frames + BLOCK - 1) / BLOCK;
    long points = (blocks + SEEK_EVERY - 1) / SEEK_EVERY;
    size_t *offset = malloc(sizeof(size_t) * (size_t)(points > 0 ? points : 1));
    Bits body = {0}, head = {0};
    uint32_t smallest = 0xFFFFFF, largest = 0;
    int ok = offset != NULL;

    for (long block = 0; ok && block < blocks; block++) {
        long at = block * BLOCK;
        int n = (int)(frames - at < BLOCK ? frames - at : BLOCK);
        size_t start = body.size;
        if (block % SEEK_EVERY == 0)
            offset[block / SEEK_EVERY] = start;
        put_frame(&body, pcm + 2 * at, n, (uint32_t)block);
        ok = !body.failed;
        uint32_t size = (uint32_t)(body.size - start);
        smallest = size < smallest ? size : smallest;
        largest = size > largest ? size : largest;
    }
    if (blocks == 0)
        smallest = 0;

    if (ok) {
        put(&head, 0x664C6143, 32);                       /* "fLaC" */
        put(&head, points > 0 ? 0 : 0x80, 8), put(&head, 34, 24); /* STREAMINFO */
        put(&head, BLOCK, 16), put(&head, BLOCK, 16);
        put(&head, smallest, 24), put(&head, largest, 24);
        put(&head, RATE, 20), put(&head, 2 - 1, 3), put(&head, 16 - 1, 5);
        put(&head, (uint32_t)((uint64_t)frames >> 32), 4), put(&head, (uint32_t)frames, 32);
        uint8_t md5[16];
        md5_samples(pcm, frames, md5);
        for (int i = 0; i < 16; i++)
            put(&head, md5[i], 8);
        if (points > 0) {
            put(&head, 0x80 | 3, 8), put(&head, (uint32_t)(points * 18), 24); /* SEEKTABLE, the last */
            for (long i = 0; i < points; i++) {
                long block = i * SEEK_EVERY, at = block * BLOCK;
                put64(&head, (uint64_t)at);
                put64(&head, (uint64_t)offset[i]);
                put(&head, (uint32_t)(frames - at < BLOCK ? frames - at : BLOCK), 16);
            }
        }
        ok = !head.failed;
    }
    ok = ok && fwrite(head.data, 1, head.size, f) == head.size;
    ok = ok && (body.size == 0 || fwrite(body.data, 1, body.size, f) == body.size);
    free(head.data);
    free(body.data);
    free(offset);
    return ok;
}
