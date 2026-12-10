/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Reads files from a Dreamcast GD-ROM image: a .gdi (its track files beside it) or a .chd
 * (MAME's compressed format, through libchdr). The file system is ISO 9660 in the
 * high-density area, whose first track starts at LBA 45000; file extents are absolute LBAs.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct Disc Disc;

typedef struct {
    char path[256]; /* "/SOUND/M0231.MLT" */
    uint32_t lba;
    uint32_t size;
} DiscFile;

/* Opens a .gdi or a .chd (by its contents, not its name) and lists its files. NULL on
 * failure, with a reason in err. */
Disc *disc_open(const char *path, char *err, size_t err_size);
void disc_close(Disc *disc);

size_t disc_file_count(const Disc *disc);
const DiscFile *disc_file(const Disc *disc, size_t index);

/* Reads a whole file into a new buffer (free it). Not thread-safe: one reader at a time. */
uint8_t *disc_read_file(Disc *disc, const DiscFile *file, char *err, size_t err_size);
