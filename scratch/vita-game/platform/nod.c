/* nod's interface (nod.h) over a plain GameCube disc image (.iso) or a pack of one (pack.py: LZ4
 * blocks, only those a session reads, for a slow way to the Vita). nod itself, with its compressed
 * formats, is written in Rust. VITA_DISC_LOG=file lists the blocks that are read, for pack.py. */
#include <nod.h>

#include <SDL3/SDL_mutex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Image {
    NodDiscStream stream;
    SDL_Mutex *lock;
    int uses;
    uint8_t boot[0x440];
    uint8_t *fst, *dol;
    uint32_t fst_size, dol_size, entries;
    /* a pack: where each block starts in the file (its end is the next one's start) */
    uint32_t *table, blocks, unpacked_index;
    uint64_t length;
    uint8_t *packed, *unpacked;
    FILE *log;
    uint8_t *logged;
} Image;

enum { BLOCK = 0x10000 };

struct NodHandle {
    Image *image;
    uint64_t start, length, at; /* a file's extent, or the whole disc */
};

static uint32_t be(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static size_t read_file(Image *image, uint64_t offset, void *out, size_t length) {
    size_t total = 0;
    while (total < length) {
        const int64_t got = image->stream.read_at(image->stream.user_data, offset + total, (uint8_t *)out + total, length - total);
        if (got <= 0) {
            break;
        }
        total += (size_t)got;
    }
    return total;
}

/* LZ4's block format. Returns the size unpacked, or 0 when the data is broken. */
static size_t unpack(const uint8_t *in, size_t in_size, uint8_t *out, size_t room) {
    const uint8_t *const in_end = in + in_size;
    uint8_t *at = out, *const end = out + room;
    while (in < in_end) {
        const uint8_t token = *in++;
        size_t count = token >> 4, back;
        uint8_t more = 255;
        while (count >= 15 && more == 255 && in < in_end) {
            count += more = *in++;
        }
        if (count > (size_t)(in_end - in) || count > (size_t)(end - at)) {
            return 0;
        }
        memcpy(at, in, count);
        at += count, in += count;
        if (in >= in_end) {
            break; /* the last sequence is literals alone */
        }
        if (in_end - in < 2) {
            return 0;
        }
        back = in[0] | (size_t)in[1] << 8;
        in += 2;
        count = token & 15, more = 255;
        while (count >= 15 && more == 255 && in < in_end) {
            count += more = *in++;
        }
        count += 4;
        if (back == 0 || back > (size_t)(at - out) || count > (size_t)(end - at)) {
            return 0;
        }
        for (; count != 0; --count, ++at) {
            *at = at[-(ptrdiff_t)back];
        }
    }
    return (size_t)(at - out);
}

static const uint8_t *block_of(Image *image, uint32_t index) {
    const uint32_t start = image->table[index], size = image->table[index + 1] - start;
    if (image->unpacked_index == index) {
        return image->unpacked;
    }
    if (size == 0) {
        fprintf(stderr, "the disc pack lacks block %u, which the game reads; make it again with that block\n", (unsigned)index);
        exit(3);
    }
    if (size > BLOCK || read_file(image, start, image->packed, size) != size) {
        return NULL;
    }
    image->unpacked_index = index;
    if (size == BLOCK) {
        memcpy(image->unpacked, image->packed, BLOCK);
    } else if (unpack(image->packed, size, image->unpacked, BLOCK) == 0) {
        image->unpacked_index = UINT32_MAX;
        return NULL;
    }
    return image->unpacked;
}

static void log_blocks(Image *image, uint64_t offset, size_t length) {
    for (uint32_t i = (uint32_t)(offset / BLOCK); length != 0 && i <= (offset + length - 1) / BLOCK; ++i) {
        if (i < 0x8000 && !image->logged[i]) {
            image->logged[i] = 1;
            fprintf(image->log, "%u\n", (unsigned)i);
        }
    }
}

static int64_t read_at(Image *image, uint64_t offset, void *out, size_t length) {
    size_t total = 0;
    SDL_LockMutex(image->lock);
    if (image->log != NULL) {
        log_blocks(image, offset, length);
    }
    if (image->table == NULL) {
        total = read_file(image, offset, out, length);
    } else {
        if (offset + length > image->length) {
            length = offset < image->length ? (size_t)(image->length - offset) : 0;
        }
        while (total < length) {
            const uint64_t from = offset + total;
            const size_t within = (size_t)(from % BLOCK);
            const size_t piece = length - total < BLOCK - within ? length - total : BLOCK - within;
            const uint8_t *block = block_of(image, (uint32_t)(from / BLOCK));
            if (block == NULL) {
                break;
            }
            memcpy((uint8_t *)out + total, block + within, piece);
            total += piece;
        }
    }
    SDL_UnlockMutex(image->lock);
    return (int64_t)total;
}

/* A pack starts with "SKYPACK1", the disc's length (64-bit) and its number of blocks. */
static void open_pack(Image *image) {
    uint32_t head[5];
    if (read_file(image, 0, head, sizeof(head)) != sizeof(head) || memcmp(head, "SKYPACK1", 8) != 0) {
        return;
    }
    const size_t size = ((size_t)head[4] + 1) * sizeof(uint32_t);
    image->length = head[2] | (uint64_t)head[3] << 32;
    image->blocks = head[4];
    image->unpacked_index = UINT32_MAX;
    image->packed = malloc(BLOCK);
    image->unpacked = malloc(BLOCK);
    image->table = malloc(size);
    if (read_file(image, sizeof(head), image->table, size) != size) {
        memset(image->table, 0, size);
    }
}

static NodHandle *handle_of(Image *image, uint64_t start, uint64_t length) {
    NodHandle *handle = calloc(1, sizeof(*handle));
    handle->image = image;
    handle->start = start;
    handle->length = length;
    __atomic_add_fetch(&image->uses, 1, __ATOMIC_SEQ_CST);
    return handle;
}

static uint8_t *load(Image *image, uint32_t offset, uint32_t size) {
    uint8_t *data = size != 0 && size < 64u << 20 ? malloc(size) : NULL;
    if (data != NULL && read_at(image, offset, data, size) != (int64_t)size) {
        free(data);
        data = NULL;
    }
    return data;
}

const char *nod_error_message(void) { return "not a plain GameCube disc image"; }

enum NodResult nod_disc_open_stream(const NodDiscStream *stream, const NodDiscOptions *options, NodHandle **out) {
    Image *image = calloc(1, sizeof(*image));
    uint8_t header[0x100];
    (void)options;
    *out = NULL;
    image->stream = *stream;
    image->lock = SDL_CreateMutex();
    open_pack(image);
    if (getenv("VITA_DISC_LOG") != NULL && (image->log = fopen(getenv("VITA_DISC_LOG"), "a")) != NULL) {
        setvbuf(image->log, NULL, _IONBF, 0);
        image->logged = calloc(1, 0x8000);
    }
    if (read_at(image, 0, image->boot, sizeof(image->boot)) != sizeof(image->boot) || be(image->boot + 0x1C) != 0xC2339F3Du) {
        stream->close(stream->user_data);
        free(image);
        return NOD_RESULT_ERR_FORMAT;
    }
    *out = handle_of(image, 0, image->table != NULL ? image->length : (uint64_t)stream->stream_len(stream->user_data));
    image->fst_size = be(image->boot + 0x428);
    image->fst = load(image, be(image->boot + 0x424), image->fst_size);
    if (read_at(image, be(image->boot + 0x420), header, sizeof(header)) == sizeof(header)) {
        for (int i = 0; i < 18; i++) { /* the program ends where its last section does */
            const uint32_t end = be(header + i * 4) + be(header + 0x90 + i * 4);
            image->dol_size = end > image->dol_size ? end : image->dol_size;
        }
        image->dol = load(image, be(image->boot + 0x420), image->dol_size);
    }
    if (image->fst == NULL || image->dol == NULL) {
        nod_free(*out);
        *out = NULL;
        return NOD_RESULT_ERR_FORMAT;
    }
    image->entries = be(image->fst + 8);
    return NOD_RESULT_OK;
}

enum NodResult nod_disc_open_partition_kind(NodHandle *disc, uint32_t kind, const NodPartitionOptions *options, NodHandle **out) {
    (void)options;
    *out = kind == NOD_PARTITION_KIND_DATA ? handle_of(disc->image, 0, disc->length) : NULL;
    return *out != NULL ? NOD_RESULT_OK : NOD_RESULT_ERR_NOT_FOUND;
}

enum NodResult nod_partition_open_file(NodHandle *partition, uint32_t index, NodHandle **out) {
    const uint8_t *entry = partition->image->fst + (size_t)index * 12;
    *out = NULL;
    if (index == 0 || index >= partition->image->entries || entry[0] != 0) {
        return NOD_RESULT_ERR_NOT_FOUND;
    }
    *out = handle_of(partition->image, be(entry + 4), be(entry + 8));
    return NOD_RESULT_OK;
}

void nod_free(NodHandle *handle) {
    if (handle != NULL) {
        Image *image = handle->image;
        free(handle);
        if (__atomic_sub_fetch(&image->uses, 1, __ATOMIC_SEQ_CST) == 0) {
            image->stream.close(image->stream.user_data);
            if (image->log != NULL) {
                fclose(image->log);
            }
            free(image->table), free(image->packed), free(image->unpacked), free(image->logged);
            free(image->fst);
            free(image->dol);
            free(image);
        }
    }
}

int64_t nod_read(NodHandle *handle, uint8_t *buffer, size_t length) {
    int64_t got;
    if (handle->at >= handle->length) {
        return 0;
    }
    if (length > handle->length - handle->at) {
        length = (size_t)(handle->length - handle->at);
    }
    got = read_at(handle->image, handle->start + handle->at, buffer, length);
    handle->at += (uint64_t)(got > 0 ? got : 0);
    return got == 0 && length != 0 ? -1 : got;
}

int64_t nod_seek(NodHandle *handle, int64_t offset, int32_t whence) {
    const int64_t at = offset + (whence == 1 ? (int64_t)handle->at : whence == 2 ? (int64_t)handle->length : 0);
    if (at < 0) {
        return -1;
    }
    handle->at = (uint64_t)at;
    return at;
}

enum NodResult nod_disc_header(const NodHandle *disc, NodDiscHeader *out) {
    _Static_assert(sizeof(*out) == 0x400, "the disc header");
    memcpy(out, disc->image->boot, sizeof(*out));
    return NOD_RESULT_OK;
}

enum NodResult nod_partition_meta(const NodHandle *partition, NodPartitionMeta *out) {
    const Image *image = partition->image;
    memset(out, 0, sizeof(*out));
    out->raw_boot = (NodBlob){image->boot, sizeof(image->boot)};
    out->raw_dol = (NodBlob){image->dol, image->dol_size};
    out->raw_fst = (NodBlob){image->fst, image->fst_size};
    return NOD_RESULT_OK;
}

void nod_partition_iterate_fst(const NodHandle *partition, NodFstCallback callback, void *user_data) {
    const Image *image = partition->image;
    const char *names = (const char *)image->fst + (size_t)image->entries * 12;
    for (uint32_t i = 1; i < image->entries;) {
        const uint8_t *entry = image->fst + (size_t)i * 12;
        const uint32_t next = callback(i, entry[0] != 0 ? NOD_NODE_KIND_DIRECTORY : NOD_NODE_KIND_FILE,
                                       names + (be(entry) & 0xFFFFFF), be(entry + 8), user_data);
        if (next == NOD_FST_STOP) {
            break;
        }
        i = next;
    }
}
