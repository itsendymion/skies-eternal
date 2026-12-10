/*
 * The engine behind src/host/disc_layout.h: disc formats described as tables of
 * records, swapped from big-endian to host order (decision 0014).
 */

#include "disc_layout.h"

#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "disc_layout.c converts big-endian disc data for a little-endian host"
#endif

static void swap16(uint8_t *p) {
    uint8_t t = p[0];
    p[0] = p[1];
    p[1] = t;
}

static void swap32(uint8_t *p) {
    uint8_t t0 = p[0], t1 = p[1];
    p[0] = p[3];
    p[1] = p[2];
    p[2] = t1;
    p[3] = t0;
}

/* Calls `field(width, offset)` for each field of `fields`; returns the size. */
static uint32_t walk_fields(const char *fields, uint8_t *data, uint32_t available) {
    uint32_t offset = 0;
    const char *c = fields;

    while (*c != '\0') {
        uint32_t repeat = 0;
        uint32_t width;

        while (*c >= '0' && *c <= '9') {
            repeat = repeat * 10 + (uint32_t)(*c - '0');
            c++;
        }
        if (repeat == 0) {
            repeat = 1;
        }
        width = *c == 'w' ? 4 : *c == 'h' ? 2 : 1;
        for (uint32_t i = 0; i < repeat; i++) {
            if (data != NULL && offset + width <= available) {
                if (width == 4) {
                    swap32(data + offset);
                } else if (width == 2) {
                    swap16(data + offset);
                }
            }
            offset += width;
        }
        c++;
    }
    return offset;
}

uint32_t skies_layout_size(const char *fields) {
    return walk_fields(fields, NULL, 0);
}

uint32_t skies_layout_swap(uint8_t *data, const char *fields, uint32_t available) {
    return walk_fields(fields, data, available);
}

/* A table's position or count, read from its parent record: big-endian while
 * checking (nothing swapped yet), native once the parent is swapped. */
static int64_t value(SkiesLayoutValue kind, uint32_t operand, const uint8_t *file, uint32_t length,
                     uint32_t parent, int swapped) {
    const uint8_t *p = file + parent + operand;

    if (kind == SKIES_LAYOUT_CONSTANT) {
        return operand;
    }
    if (kind == SKIES_LAYOUT_HALF) {
        if ((uint64_t)parent + operand + 2 > length) {
            return -1;
        }
        int16_t half;
        if (swapped) {
            memcpy(&half, p, 2);
        } else {
            half = (int16_t)(p[0] << 8 | p[1]);
        }
        return half;
    }
    if ((uint64_t)parent + operand + 4 > length) {
        return -1;
    }
    uint32_t word;
    if (swapped) {
        memcpy(&word, p, 4);
    } else {
        word = (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
    }
    return word;
}

static int walk(uint8_t *file, uint32_t length, const SkiesLayoutTable *tables, size_t count, uint32_t parent,
                int apply, const char **problem) {
    for (size_t t = 0; t < count; t++) {
        const SkiesLayoutTable *table = &tables[t];
        int64_t at = value(table->at_kind, table->at, file, length, parent, apply);
        int64_t records = value(table->count_kind, table->count, file, length, parent, apply);
        uint32_t size = skies_layout_size(table->fields);
        uint32_t stride = table->stride != 0 ? table->stride : size;

        if (at < 0 || records < 0 || (uint64_t)at + (uint64_t)stride * (uint64_t)(records ? records - 1 : 0) +
                                             (records ? size : 0) > length) {
            *problem = table->name;
            return 0;
        }
        for (int64_t i = 0; i < records; i++) {
            uint32_t record = (uint32_t)(at + (int64_t)stride * i);
            if (apply) {
                skies_layout_swap(file + record, table->fields, size);
            }
            if (table->inside_count != 0 &&
                !walk(file, length, table->inside, table->inside_count, record, apply, problem)) {
                return 0;
            }
        }
    }
    return 1;
}

int skies_layout_apply(uint8_t *file, uint32_t length, const SkiesLayoutTable *tables, size_t count,
                       const char **problem) {
    const char *unused;

    if (problem == NULL) {
        problem = &unused;
    }
    *problem = NULL;
    if (!walk(file, length, tables, count, 0, 0, problem)) {
        return 0;
    }
    return walk(file, length, tables, count, 0, 1, problem);
}
