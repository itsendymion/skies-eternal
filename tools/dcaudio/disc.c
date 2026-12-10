/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * GD-ROM images (disc.h). A .gdi lists the tracks, one file each: "number lba type
 * sector_size file offset", type 4 for data, sectors of 2352 bytes (the 2048 bytes of
 * user data 16 bytes in) or 2048. A .chd holds the same frames compressed in hunks, each
 * frame 2352 bytes of sector and 96 of subcode, its tracks one after another (each padded
 * to 4 frames) and described by metadata, "CHGD" for a GD-ROM.
 *
 * Where a CHD's high-density track starts differs between the tools that made it (some
 * keep a pregap in front of its data), so its LBA 45000 is found from the file system's
 * volume descriptor, which is the track's sector 16.
 */
#include "disc.h"
#include "util.h"

#include <libchdr/chd.h>

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define HD_START 45000u   /* the high-density area's first LBA */
#define MAX_TRACKS 99
#define MAX_FILES 4096
#define CHD_FRAME 2448    /* 2352 + 96 bytes of subcode */

typedef struct {
    uint32_t lba;        /* the track's first LBA */
    uint32_t frames;     /* sectors it holds */
    uint32_t size;       /* bytes a sector takes in the image: 2352 or 2048 */
    uint32_t data;       /* where its 2048 bytes start in it: 16 or 0 */
    char path[1024];     /* .gdi: the track's file */
    uint64_t first;      /* .chd: the frame its LBA is */
} Track;

struct Disc {
    Track tracks[MAX_TRACKS];
    int count;
    /* .gdi */
    FILE *open_file;
    int open_track;
    /* .chd */
    FILE *chd_file;
    chd_file *chd;
    uint8_t *hunk;
    uint32_t hunk_bytes, hunk_frames, cached_hunk;
    DiscFile *files;
    size_t file_count;
};

static void say(char *err, size_t size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(err, size, format, args);
    va_end(args);
}

static uint32_t le32(const uint8_t *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* ---- .gdi ---------------------------------------------------------------------------- */

static int load_gdi(Disc *disc, const char *path, char *err, size_t err_size) {
    FILE *f = dc_fopen(path, "rb");
    char line[2048], folder[1024];
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *back = strrchr(path, '\\');
    if (back != NULL && (slash == NULL || back > slash)) {
        slash = back;
    }
#endif
    if (f == NULL) {
        say(err, err_size, "can't open %s", path);
        return 0;
    }
    snprintf(folder, sizeof folder, "%.*s", slash != NULL ? (int)(slash - path + 1) : 0, path);
    if (fgets(line, sizeof line, f) == NULL) {
        fclose(f);
        say(err, err_size, "%s is empty", path);
        return 0;
    }
    while (fgets(line, sizeof line, f) != NULL && disc->count < MAX_TRACKS) {
        unsigned number, lba, type, size;
        int used = 0;
        char *name, *end;
        if (sscanf(line, "%u %u %u %u %n", &number, &lba, &type, &size, &used) < 4 || used == 0) {
            continue;
        }
        /* The name runs to the last field (an offset, always 0); it may be quoted. */
        name = line + used;
        end = name + strlen(name);
        while (end > name && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
            *--end = 0;
        }
        while (end > name && end[-1] != ' ' && end[-1] != '\t') {
            --end;
        }
        while (end > name && (end[-1] == ' ' || end[-1] == '\t')) {
            --end;
        }
        *end = 0;
        if (*name == '"') {
            ++name;
            if (end > name && end[-1] == '"') {
                end[-1] = 0;
            }
        }
        if (type != 4) {
            continue; /* audio */
        }
        Track *t = &disc->tracks[disc->count++];
        t->lba = lba;
        t->size = size;
        t->data = size == 2352 ? 16 : 0;
        t->frames = 0xFFFFFFFFu;
        snprintf(t->path, sizeof t->path, "%s%s", folder, name);
    }
    fclose(f);
    disc->open_track = -1;
    return 1;
}

/* ---- .chd ---------------------------------------------------------------------------- */

static int read_frame(Disc *disc, uint64_t frame, uint8_t **out) {
    uint32_t hunk = (uint32_t)(frame / disc->hunk_frames);
    if (hunk != disc->cached_hunk) {
        if (chd_read(disc->chd, hunk, disc->hunk) != CHDERR_NONE) {
            return 0;
        }
        disc->cached_hunk = hunk;
    }
    *out = disc->hunk + (frame % disc->hunk_frames) * CHD_FRAME;
    return 1;
}

static int load_chd(Disc *disc, const char *path, char *err, size_t err_size) {
    const chd_header *header;
    chd_error status;
    uint64_t frame = 0;
    int hd = -1;
    disc->chd_file = dc_fopen(path, "rb");
    if (disc->chd_file == NULL) {
        say(err, err_size, "can't open %s", path);
        return 0;
    }
    status = chd_open_file(disc->chd_file, CHD_OPEN_READ, NULL, &disc->chd);
    if (status != CHDERR_NONE) {
        say(err, err_size, "%s: %s", path, chd_error_string(status));
        return 0;
    }
    header = chd_get_header(disc->chd);
    if (header->unitbytes != CHD_FRAME || header->hunkbytes % CHD_FRAME != 0) {
        say(err, err_size, "%s isn't a CD or GD-ROM image", path);
        return 0;
    }
    disc->hunk_bytes = header->hunkbytes;
    disc->hunk_frames = header->hunkbytes / CHD_FRAME;
    disc->hunk = malloc(disc->hunk_bytes);
    disc->cached_hunk = 0xFFFFFFFFu;
    for (uint32_t index = 0; index < MAX_TRACKS; index++) {
        char text[512] = {0}, type[64] = {0}, subtype[64] = {0}, pgtype[64] = {0}, pgsub[64] = {0};
        int number = 0, frames = 0, pad = 0, pregap = 0, postgap = 0;
        uint32_t length = 0, tag = 0;
        uint8_t flags = 0;
        int got = 0;
        if (chd_get_metadata(disc->chd, GDROM_TRACK_METADATA_TAG, index, text, sizeof text - 1, &length, &tag,
                             &flags) == CHDERR_NONE) {
            got = sscanf(text, GDROM_TRACK_METADATA_FORMAT, &number, type, subtype, &frames, &pad, &pregap, pgtype,
                         pgsub, &postgap);
        } else if (chd_get_metadata(disc->chd, CDROM_TRACK_METADATA2_TAG, index, text, sizeof text - 1, &length,
                                    &tag, &flags) == CHDERR_NONE) {
            got = sscanf(text, CDROM_TRACK_METADATA2_FORMAT, &number, type, subtype, &frames, &pregap, pgtype, pgsub,
                         &postgap);
        } else if (chd_get_metadata(disc->chd, CDROM_TRACK_METADATA_TAG, index, text, sizeof text - 1, &length,
                                    &tag, &flags) == CHDERR_NONE) {
            got = sscanf(text, CDROM_TRACK_METADATA_FORMAT, &number, type, subtype, &frames);
        } else {
            break;
        }
        if (got < 4) {
            break;
        }
        if (strncmp(type, "MODE1", 5) == 0 && disc->count < MAX_TRACKS) {
            Track *t = &disc->tracks[disc->count];
            t->frames = (uint32_t)frames;
            t->size = strcmp(type, "MODE1") == 0 ? 2048 : 2352;
            t->data = t->size == 2352 ? 16 : 0;
            t->first = frame;
            t->lba = 0;
            if (number >= 3 && hd < 0) {
                hd = disc->count;
            }
            disc->count++;
        }
        /* Each track's frames are padded to a multiple of 4. */
        frame += ((uint64_t)frames + 3) & ~(uint64_t)3;
    }
    if (hd < 0) {
        say(err, err_size, "%s has no high-density data track: is it a Dreamcast disc?", path);
        return 0;
    }
    /* Find the volume descriptor near the high-density track's start: that frame is
     * LBA 45016. Later tracks follow on from it. */
    {
        Track *t = &disc->tracks[hd];
        int found = 0;
        for (uint32_t k = 0; k < 600 && k < t->frames && !found; k++) {
            uint8_t *sector;
            if (!read_frame(disc, t->first + k, &sector)) {
                break;
            }
            if (k >= 16 && memcmp(sector + t->data, "\001CD001", 6) == 0) {
                t->first += k - 16;
                t->frames -= k - 16;
                t->lba = HD_START;
                found = 1;
            }
        }
        if (!found) {
            say(err, err_size, "%s: no ISO 9660 file system in its high-density area", path);
            return 0;
        }
        for (int i = hd + 1; i < disc->count; i++) {
            disc->tracks[i].lba = disc->tracks[i - 1].lba + disc->tracks[i - 1].frames;
        }
        /* The low-density tracks are never read. */
        memmove(disc->tracks, disc->tracks + hd, sizeof(Track) * (disc->count - hd));
        disc->count -= hd;
    }
    return 1;
}

/* ---- Reading ------------------------------------------------------------------------- */

/* Reads the 2048 bytes of user data of one sector. */
static int read_sector(Disc *disc, uint32_t lba, uint8_t *out) {
    int best = -1;
    for (int i = 0; i < disc->count; i++) {
        if (disc->tracks[i].lba <= lba && (best < 0 || disc->tracks[i].lba > disc->tracks[best].lba)) {
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    Track *t = &disc->tracks[best];
    if (disc->chd != NULL) {
        uint8_t *frame;
        if (lba - t->lba >= t->frames || !read_frame(disc, t->first + (lba - t->lba), &frame)) {
            return 0;
        }
        memcpy(out, frame + t->data, 2048);
        return 1;
    }
    if (disc->open_track != best) {
        if (disc->open_file != NULL) {
            fclose(disc->open_file);
        }
        disc->open_file = dc_fopen(t->path, "rb");
        disc->open_track = disc->open_file != NULL ? best : -1;
        if (disc->open_file == NULL) {
            return 0;
        }
    }
    long long offset = (long long)(lba - t->lba) * t->size + t->data;
#ifdef _WIN32
    if (_fseeki64(disc->open_file, offset, SEEK_SET) != 0) {
#else
    if (fseeko(disc->open_file, (off_t)offset, SEEK_SET) != 0) {
#endif
        return 0;
    }
    return fread(out, 1, 2048, disc->open_file) == 2048;
}

static int read_bytes(Disc *disc, uint32_t lba, uint32_t size, uint8_t *out) {
    uint8_t sector[2048];
    for (uint32_t done = 0; done < size; done += 2048, lba++) {
        if (!read_sector(disc, lba, sector)) {
            return 0;
        }
        memcpy(out + done, sector, size - done < 2048 ? size - done : 2048);
    }
    return 1;
}

/* Lists a directory's files, and its subdirectories' (ISO 9660 records). */
static int walk(Disc *disc, uint32_t lba, uint32_t size, const char *prefix, int depth) {
    uint8_t *data;
    if (depth > 8 || size > (16u << 20)) {
        return 0;
    }
    data = malloc(size + 2048);
    if (data == NULL || !read_bytes(disc, lba, size, data)) {
        free(data);
        return 0;
    }
    for (uint32_t o = 0; o < size;) {
        uint32_t length = data[o];
        if (length == 0) {
            o = (o / 2048 + 1) * 2048; /* records don't cross sectors */
            continue;
        }
        if (o + length > size || length < 34) {
            break;
        }
        const uint8_t *record = data + o;
        uint32_t extent = le32(record + 2), bytes = le32(record + 10);
        uint8_t flags = record[25], name_length = record[32];
        char name[256], path[256];
        o += length;
        if (name_length == 1 && (record[33] == 0 || record[33] == 1)) {
            continue; /* . and .. */
        }
        snprintf(name, sizeof name, "%.*s", name_length, (const char *)record + 33);
        char *version = strchr(name, ';');
        if (version != NULL) {
            *version = 0;
        }
        snprintf(path, sizeof path, "%s/%s", prefix, name);
        if (flags & 2) {
            walk(disc, extent, bytes, path, depth + 1);
        } else if (disc->file_count < MAX_FILES) {
            DiscFile *file = &disc->files[disc->file_count++];
            snprintf(file->path, sizeof file->path, "%s", path);
            file->lba = extent;
            file->size = bytes;
        }
    }
    free(data);
    return 1;
}

Disc *disc_open(const char *path, char *err, size_t err_size) {
    Disc *disc = calloc(1, sizeof *disc);
    uint8_t magic[8] = {0}, pvd[2048];
    FILE *f = dc_fopen(path, "rb");
    int ok;
    uint32_t hd = 0xFFFFFFFFu;
    if (f == NULL) {
        say(err, err_size, "can't open %s", path);
        free(disc);
        return NULL;
    }
    size_t got = fread(magic, 1, sizeof magic, f);
    fclose(f);
    ok = got == 8 && memcmp(magic, "MComprHD", 8) == 0 ? load_chd(disc, path, err, err_size)
                                                       : load_gdi(disc, path, err, err_size);
    if (!ok) {
        disc_close(disc);
        return NULL;
    }
    for (int i = 0; i < disc->count; i++) {
        if (disc->tracks[i].lba >= HD_START && disc->tracks[i].lba < hd) {
            hd = disc->tracks[i].lba;
        }
    }
    if (hd == 0xFFFFFFFFu || !read_sector(disc, hd + 16, pvd) || memcmp(pvd, "\001CD001", 6) != 0) {
        say(err, err_size, "%s doesn't look like a Dreamcast disc (no file system at LBA %u)", path, HD_START + 16);
        disc_close(disc);
        return NULL;
    }
    disc->files = calloc(MAX_FILES, sizeof(DiscFile));
    /* The root directory's record is at 156 in the volume descriptor. */
    if (!walk(disc, le32(pvd + 156 + 2), le32(pvd + 156 + 10), "", 0)) {
        say(err, err_size, "%s: can't read its root directory", path);
        disc_close(disc);
        return NULL;
    }
    return disc;
}

void disc_close(Disc *disc) {
    if (disc == NULL) {
        return;
    }
    if (disc->open_file != NULL) {
        fclose(disc->open_file);
    }
    if (disc->chd != NULL) {
        chd_close(disc->chd);
    }
    if (disc->chd_file != NULL) {
        fclose(disc->chd_file);
    }
    free(disc->hunk);
    free(disc->files);
    free(disc);
}

size_t disc_file_count(const Disc *disc) { return disc->file_count; }

const DiscFile *disc_file(const Disc *disc, size_t index) { return &disc->files[index]; }

uint8_t *disc_read_file(Disc *disc, const DiscFile *file, char *err, size_t err_size) {
    uint8_t *data = malloc(file->size + 2048);
    if (data == NULL || !read_bytes(disc, file->lba, file->size, data)) {
        say(err, err_size, "can't read %s from the disc", file->path);
        free(data);
        return NULL;
    }
    return data;
}
