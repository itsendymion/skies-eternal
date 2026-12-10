/*
 * 2D caller trace (--trace-2d-callers <file>, docs/widescreen.md "Edge pinning: who draws
 * what"): for each 2D primitive the widescreen stretch looks at that reaches within
 * 96 pixels of a side (or past it), its screen rectangle
 * (640x480), its texture and the game functions on the stack, so a HUD or menu piece
 * at an edge can be traced to the function that draws it. Distinct (stack, rectangle,
 * texture) entries are kept with the frames they were drawn in, and the table is
 * rewritten every 600 frames and at exit. Needs --widescreen and a wide window (the
 * stretch only looks at 2D in a wide frame). Off by default; macOS and Linux only
 * (backtrace and dladdr; Linux needs the executable's symbols exported to name them).
 */
/* dladdr and Dl_info need it on glibc; before any system header. */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "platform.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Android's bionic has backtrace only from API 33; the app targets 28. */
#if (defined(__APPLE__) || defined(__linux__)) && !defined(__ANDROID__)
#include <dlfcn.h>
#include <execinfo.h>
#define HAVE_BACKTRACE 1
#endif

#define DEPTH 24      /* stack frames read */
#define SKIP 1        /* skies_trace_2d_callers_begin's own frame */
#define ENTRIES 65536 /* distinct entries kept */
#define RANGES 12     /* frame ranges kept per entry; later ones extend the last */
#define GAP 30        /* frames apart that start a new range */

typedef struct {
    uint64_t key;
    void *stack[DEPTH];
    int depth;
    short x0, y0, x1, y1; /* rounded to 8 pixels */
    char texture[64];
    unsigned count;
    unsigned ranges[RANGES][2];
    int nranges;
} Entry;

static Entry *entries;
static void *begun[DEPTH + SKIP]; /* the stack at the open primitive's GXBegin */
static int begun_depth;
static int used;
static char *path;
static unsigned dumped;
static int stretched_only; /* --trace-2d-stretched */

static uint64_t mix(uint64_t h, uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    return h;
}

static void dump(void) {
    FILE *f;

    if (path == NULL || entries == NULL) {
        return;
    }
    f = fopen(path, "w");
    if (f == NULL) {
        return;
    }
    fprintf(f, "# x0\ty0\tx1\ty1\ttexture\tcount\tframes\tstack (innermost first)\n");
    for (int i = 0; i < ENTRIES; i++) {
        const Entry *e = &entries[i];

        if (e->key == 0) {
            continue;
        }
        fprintf(f, "%d\t%d\t%d\t%d\t%s\t%u\t", e->x0, e->y0, e->x1, e->y1, e->texture, e->count);
        for (int r = 0; r < e->nranges; r++) {
            fprintf(f, r ? ",%u-%u" : "%u-%u", e->ranges[r][0], e->ranges[r][1]);
        }
        fputc('\t', f);
        for (int d = 0; d < e->depth; d++) {
#ifdef HAVE_BACKTRACE
            Dl_info info;
            if (dladdr(e->stack[d], &info) && info.dli_sname != NULL) {
                fprintf(f, d ? " %s" : "%s", info.dli_sname);
                continue;
            }
#endif
            fprintf(f, d ? " %p" : "%p", e->stack[d]);
        }
        fputc('\n', f);
    }
    fclose(f);
}

/*
 * Game: none (host debug option).
 * In: path, the file to write (truncated).
 * Out: none.
 * Side effects: turns the trace on; the table is written at exit.
 * Confirmed: the edge-pinning traces of docs/widescreen.md.
 */
void skies_trace_2d_callers_open(const char *file) {
#ifdef HAVE_BACKTRACE
    entries = calloc(ENTRIES, sizeof(Entry));
    path = entries != NULL ? strdup(file) : NULL;
    if (path != NULL) {
        atexit(dump);
    }
#else
    (void)file;
    skies_log(SKIES_LOG_ERROR, "skies::trace", "--trace-2d-callers needs backtrace (macOS or Linux)");
#endif
}

int skies_trace_2d_callers_on(void) { return path != NULL; }

/*
 * Game: none (host debug option, --trace-2d-stretched <file>).
 * In: path, the file to write (truncated), in --trace-2d-callers's format.
 * Out: none.
 * Side effects: turns the caller trace on for the textured 2D primitives the widescreen
 *   stretch widens only (gx_draw.c's widen_2d notes them, with their rectangle before
 *   the stretch), so a picture the stretch distorts can be found by texture and drawer.
 * Confirmed: the intro text and the full-screen picture sweep (2026-11-23,
 *   docs/widescreen.md).
 */
void skies_trace_2d_stretched_open(const char *file) {
    skies_trace_2d_callers_open(file);
    stretched_only = 1;
}

int skies_trace_2d_stretched_on(void) { return path != NULL && stretched_only; }

/*
 * Game: none (called by GXBegin's adapter, src/sdk/gx_draw.c).
 * In: none.
 * Out: none.
 * Side effects: remembers the stack, the drawer's call to GXBegin: a primitive is
 *   closed, and so looked at, by the next GX call, which may be another function's.
 */
void skies_trace_2d_callers_begin(void) {
#ifdef HAVE_BACKTRACE
    if (path != NULL) {
        begun_depth = backtrace(begun, DEPTH + SKIP);
    }
#endif
}

/*
 * Game: none (called by skies_widescreen_stretch for each 2D primitive it looks at).
 * In: the primitive's screen rectangle in 640x480 space, and its texture's name (or a
 *   size and format; "-" for none).
 * Out: none.
 * Side effects: adds the call's stack, rectangle and texture to the table (the stack from skies_trace_2d_callers_begin), or the frame
 *   to its entry's ranges; rewrites the file every 600 frames.
 */
void skies_trace_2d_callers_note(float x0, float y0, float x1, float y1, const char *texture) {
#ifdef HAVE_BACKTRACE
    void *const *stack = begun;
    const unsigned frame = skies_vi_frames();
    int depth;
    uint64_t key = 1469598103934665603ull;
    Entry *e;

    if (path == NULL) {
        return;
    }
    depth = begun_depth - SKIP;
    if (depth < 0) {
        depth = 0;
    }
    for (int d = 0; d < depth; d++) {
        key = mix(key, (uint64_t)(uintptr_t)stack[SKIP + d]);
    }
    const short r[4] = {(short)(x0 / 8) * 8, (short)(y0 / 8) * 8, (short)(x1 / 8) * 8, (short)(y1 / 8) * 8};
    for (int i = 0; i < 4; i++) {
        key = mix(key, (uint64_t)(uint16_t)r[i]);
    }
    for (const char *c = texture; *c; c++) {
        key = mix(key, (uint64_t)(unsigned char)*c);
    }
    if (key == 0) {
        key = 1;
    }
    for (unsigned i = (unsigned)(key % ENTRIES), n = 0; n < ENTRIES; i = (i + 1) % ENTRIES, n++) {
        e = &entries[i];
        if (e->key == key) {
            break;
        }
        if (e->key == 0) {
            if (used >= ENTRIES * 3 / 4) {
                static int warned;
                if (!warned) {
                    warned = 1;
                    skies_log(SKIES_LOG_WARNING, "skies::trace", "--trace-2d-callers: table full at frame %u; new entries are dropped",
                              frame);
                }
                return; /* full: later entries are dropped */
            }
            used++;
            e->key = key;
            memcpy(e->stack, stack + SKIP, sizeof(void *) * (size_t)depth);
            e->depth = depth;
            e->x0 = r[0];
            e->y0 = r[1];
            e->x1 = r[2];
            e->y1 = r[3];
            snprintf(e->texture, sizeof(e->texture), "%s", texture);
            break;
        }
    }
    e->count++;
    if (e->nranges > 0 && frame <= e->ranges[e->nranges - 1][1] + GAP) {
        e->ranges[e->nranges - 1][1] = frame;
    } else if (e->nranges < RANGES) {
        e->ranges[e->nranges][0] = e->ranges[e->nranges][1] = frame;
        e->nranges++;
    } else {
        e->ranges[RANGES - 1][1] = frame;
    }
    if (frame >= dumped + 600) {
        dumped = frame;
        dump();
    }
#else
    (void)x0;
    (void)y0;
    (void)x1;
    (void)y1;
    (void)texture;
#endif
}
