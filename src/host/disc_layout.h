/*
 * Disc formats as layout tables (decision 0014, "declarative converters").
 *
 * A converter describes its format as tables of records instead of walking it by hand:
 * where each table starts, how many records it has, how far apart they are, what
 * fields each record holds, and the tables inside each record. One engine
 * (src/host/disc_layout.c) swaps every field of every record from the disc's
 * big-endian order to the host's. The converter keeps what is particular to its
 * format: recognising the big-endian form, the bounds it checks before anything
 * changes, and what the game does with the result.
 *
 * Fields are a string of widths, each optionally preceded by a decimal count: `b` a
 * byte (left as it is), `h` a halfword, `w` a word (an integer or a float alike).
 * "20b3w" is a 20-byte name followed by three words.
 */
#ifndef SKIES_DISC_LAYOUT_H
#define SKIES_DISC_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

/* Where a table's first record is, or how many records it has. */
typedef enum SkiesLayoutValue {
    SKIES_LAYOUT_CONSTANT,  /* the value itself */
    SKIES_LAYOUT_HALF,      /* a signed halfword at that offset in the parent (host order by then) */
    SKIES_LAYOUT_WORD,      /* a word at that offset in the parent (host order by then) */
} SkiesLayoutValue;

typedef struct SkiesLayoutTable {
    const char *name;                           /* what the records are, for messages */
    const char *fields;                         /* each record's fields */
    SkiesLayoutValue at_kind;
    uint32_t at;                                /* the first record, from the file's start */
    SkiesLayoutValue count_kind;
    uint32_t count;
    uint32_t stride;                            /* 0: the fields' size */
    const struct SkiesLayoutTable *inside;      /* tables each record points to */
    size_t inside_count;
} SkiesLayoutTable;

/* The bytes `fields` covers. */
uint32_t skies_layout_size(const char *fields);

/* Swaps the fields of one record at `data`; a field that does not end within
 * `available` bytes is left as it is. Returns the bytes the fields cover. */
uint32_t skies_layout_swap(uint8_t *data, const char *fields, uint32_t available);

/* Swaps every record of each table, in order, then the tables inside each record. A
 * table's position and count are read from its parent record after the parent is
 * swapped (the file's start for a top-level table). Returns 0, changing nothing, when
 * a record would not fit in `length`; `*problem` then names the table. */
int skies_layout_apply(uint8_t *file, uint32_t length, const SkiesLayoutTable *tables, size_t count,
                       const char **problem);

#endif
