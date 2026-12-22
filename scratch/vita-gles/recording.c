#include "recording.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static u8 *file;
static size_t file_size, position, frame_start;
static int open_frame;

#define SLOTS 16384 /* a power of two */
typedef struct {
    u64 address;
    u32 size, version;
    const u8 *data;
} block;
static block blocks[SLOTS];
u32 gxr_memory_changed = 1;

static block *find(u64 address, u32 size) {
    u32 slot = (u32)((address ^ (u64)size << 32) * 0x9E3779B97F4A7C15u >> 48) & (SLOTS - 1);
    while (blocks[slot].data != NULL && (blocks[slot].address != address || blocks[slot].size != size)) {
        slot = (slot + 1) & (SLOTS - 1);
    }
    return &blocks[slot];
}

const u8 *gxr_memory(u64 address, u32 size, u32 *version) {
    const block *b = find(address, size);
    *version = b->version;
    return b->data;
}

int recording_open(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    fseek(f, 0, SEEK_END);
    file_size = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    file = malloc(file_size);
    if (fread(file, 1, file_size, f) != file_size || file_size < 8 || memcmp(file, "SKGXREC1", 8) != 0) {
        fclose(f);
        return 0;
    }
    fclose(f);
    position = 8;
    return 1;
}

void recording_rewind(void) { position = 8; }

void recording_replay(void) {
    position = frame_start;
    recording_next_frame();
}

void recording_close(void) {
    free(file);
    file = NULL;
    memset(blocks, 0, sizeof(blocks));
    gxr_memory_changed++;
}

int recording_next_frame(void) {
    frame_start = position;
    open_frame = 0;
    while (position + 8 <= file_size) {
        const u8 *tag = file + position, *data = tag + 8;
        u32 length;
        memcpy(&length, tag + 4, 4);
        if (length > file_size - position - 8) {
            break;
        }
        position += 8 + (size_t)length;
        if (!open_frame) {
            gxr_frame_begin();
            open_frame = 1;
        }
        if (memcmp(tag, "STRM", 4) == 0) {
            const size_t used = gxr_stream(data, length);
            if (used != length) {
                fprintf(stderr, "recording: the renderer stopped %zu bytes into %u\n", used, length);
            }
        } else if (memcmp(tag, "MEMO", 4) == 0) {
            static u32 versions;
            u64 address;
            block *b;
            memcpy(&address, data, 8);
            b = find(address, length - 8);
            if (b->data == data + 8) {
                continue; /* played before */
            }
            if (b->data == NULL || memcmp(b->data, data + 8, length - 8) != 0) {
                b->version = ++versions;
                gxr_memory_changed++;
            }
            b->address = address;
            b->size = length - 8;
            b->data = data + 8;
        } else if (memcmp(tag, "FEND", 4) == 0) {
            u32 frame;
            memcpy(&frame, data, 4);
            gxr_frame_end();
            return (int)frame;
        }
    }
    return 0;
}
