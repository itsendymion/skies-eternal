/*
 * The Vita's stand-in for src/host/write_barrier.c: what lets the reader (core 1) read a frame
 * while the game runs the next one. Apps cannot protect pages here, so nothing catches a write.
 * Instead, of what a frame hands the reader:
 *
 * - Texture coordinate lists up to SMALL bytes are copied at the frame's end, and the reader
 *   asks vita_captured for the copy. The game scrolls those inside its models from frame to
 *   frame; over the replay suite on the Mac (SKIES_OVERLAP_CHANGES) they are what changes.
 * - A block freed, or about to be written by a disc read, waits for the reader first, as on the
 *   Mac (skies_gx_drain_before_free; skies_barrier_before_write here).
 */
#include "../../../src/host/platform.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { SMALL = 1024, NOTED = 8192, SLOTS = 16384, BYTES = 512 * 1024, WRITES = 32, TEX0 = 13, TEX7 = 20 };

int skies_barrier_kind;
extern uint32_t gxr_memory_changed;
static struct { const unsigned char *base; uint32_t size; } noted[NOTED];
static uint32_t noted_count, noted_bytes;
static struct Slot { const unsigned char *base; uint32_t frame, size, at; } slots[SLOTS];
static unsigned char copies[BYTES] __attribute__((aligned(16)));
static uint32_t copied, frame = 1, captured_pieces;
static struct { const void *data; size_t size; } writes[WRITES];
static uint32_t write_count;
static int too_many, pending;
static void (*wait_hook)(void);

int skies_barrier_enable(void (*wait)(void), int (*read)(void), int (*reader)(void)) {
    (void)read, (void)reader;
    wait_hook = wait;
    return 1;
}

void skies_barrier_note(const void *data, size_t size) {
    if (skies_barrier_kind < TEX0 || skies_barrier_kind > TEX7 || size > SMALL) {
        return;
    }
    if (noted_count != 0 && noted[noted_count - 1].base == data) { /* the list grew, or is set again */
        if (noted[noted_count - 1].size < size) {
            noted_bytes += size - noted[noted_count - 1].size;
            noted[noted_count - 1].size = size;
        }
        return;
    }
    if (noted_count == NOTED) {
        too_many = 1;
        return;
    }
    noted[noted_count].base = data;
    noted[noted_count++].size = size;
    noted_bytes += (size + 3) & ~3u;
}

static struct Slot *slot_of(const void *base) {
    uint32_t at = ((uint32_t)base >> 1) * 0x9E3779B1u >> 18;
    while (slots[at].frame == frame && slots[at].base != base) {
        at = (at + 1) & (SLOTS - 1);
    }
    return &slots[at];
}

/* Reader: where to read the list at `base` from. */
const void *vita_captured(const void *base) {
    const struct Slot *slot = slot_of(base);
    return slot->frame == frame ? copies + slot->at : base;
}

/* Game thread, just before a frame goes to the reader (which is done with the one before). */
void vita_capture(void) {
    frame++;
    gxr_memory_changed++; /* the arrays it holds have moved */
    copied = captured_pieces = 0;
    for (uint32_t i = 0; i < noted_count; i++) {
        const uint32_t size = noted[i].size;
        struct Slot *slot = slot_of(noted[i].base);
        if (slot->frame == frame && slot->size >= size) {
            continue;
        }
        slot->base = noted[i].base, slot->frame = frame, slot->size = size, slot->at = copied;
        memcpy(copies + copied, noted[i].base, size);
        copied += (size + 3) & ~3u;
        captured_pieces++;
    }
    pending = 1;
}

/* That frame is read: what the reader is given before the next capture (a drain inside a frame)
 * it reads in place. */
void vita_capture_end(void) { frame++, gxr_memory_changed++; }

void vita_capture_stats(unsigned *pieces, unsigned *bytes) { *pieces = captured_pieces, *bytes = copied; }

/* Whether the frame ending now may be read during the next: everything noted fits, and no disc
 * read in flight lands on what it handed over. */
int skies_barrier_can_defer(void) {
    if (too_many || noted_bytes + 4 * noted_count > BYTES) {
        return 0;
    }
    for (uint32_t i = 0; i < write_count; i++) {
        if (skies_gx_handed(writes[i].data, writes[i].size)) {
            return 0;
        }
    }
    return 1;
}

void skies_barrier_frame_end(int deferred) {
    (void)deferred;
    noted_count = noted_bytes = 0;
    too_many = 0;
}

void skies_barrier_lift(void) { pending = 0; }

void skies_barrier_before_write(const void *data, size_t size) {
    if (data == NULL || size == 0) {
        return;
    }
    if (write_count < WRITES) {
        writes[write_count].data = data;
        writes[write_count++].size = size;
    } else {
        too_many = 1;
    }
    if (pending && skies_gx_handed(data, size)) {
        wait_hook();
    }
}

void skies_barrier_write_done(const void *data) {
    for (uint32_t i = 0; i < write_count; i++) {
        if (writes[i].data == data) {
            writes[i] = writes[--write_count];
            return;
        }
    }
}

int skies_barrier_probe_open(const char *path) { (void)path; return 0; }
void skies_barrier_probe_end_begin(void) {}
void skies_barrier_probe_end_done(unsigned int f) { (void)f; }
