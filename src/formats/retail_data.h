#ifndef SKIES_RETAIL_DATA_H
#define SKIES_RETAIL_DATA_H

/*
 * The tables tools/port/linkgen.py generates from config/retail_data.json for the
 * retail data loader (src/formats/retail_data.c, decision 0005).
 *
 * The retail image is the game's data address range, laid out as on the console
 * with each scalar in host byte order. Data symbols whose host layout is retail's
 * are assembler aliases into it, so a unit that indexes from one label into the
 * next reads what retail reads. Symbols that hold pointers (or otherwise change
 * layout on the host) are defined on their own and filled by ops.
 */

#include <stdint.h>

/* A run of `count` scalars: retail offset + i * retail_stride in the DOL becomes host
 * offset + i * host_stride in the symbol. Kinds: 'b' bytes, 'h'/'w'/'d' 2, 4 or
 * 8-byte scalars to swap, 'p' a 32-bit retail address to turn into a host pointer. */
typedef struct SkiesRetailOp {
    uint32_t retail_offset;
    uint32_t host_offset;
    uint32_t count;
    uint32_t retail_stride;
    uint32_t host_stride;
    char kind;
} SkiesRetailOp;

/* A run of scalars in the retail image to swap in place. */
typedef struct SkiesRetailSwap {
    uint32_t offset;
    uint32_t count;
    uint32_t stride;
    char kind;
} SkiesRetailSwap;

enum {
    /* Filled from the DOL at startup. Without it the symbol is still listed, so
     * that retail pointers into it resolve (zeroed data, and data a unit defines). */
    SKIES_RETAIL_LOAD = 1,
    /* symbols.txt has an object starting at this symbol's end: a retail address equal
     * to the end names that object, not one past this symbol. */
    SKIES_RETAIL_END_OBJECT = 2,
};

/* A data symbol outside the image. Sorted by address. */
typedef struct SkiesRetailSymbol {
    uint32_t address;
    uint32_t size;
    void *host;
    uint32_t host_size;
    uint32_t first_op;
    uint32_t op_count;
    uint32_t flags;
} SkiesRetailSymbol;

/* A retail function and its host definition. Sorted by address. */
typedef struct SkiesRetailFunction {
    uint32_t address;
    void (*host)(void);
} SkiesRetailFunction;

extern unsigned char skies_retail_image[];
extern const uint32_t skies_retail_image_start;
extern const uint32_t skies_retail_image_size;
extern const SkiesRetailSwap skies_retail_swaps[];
extern const uint32_t skies_retail_swap_count;
extern const SkiesRetailSymbol skies_retail_symbols[];
extern const uint32_t skies_retail_symbol_count;
extern const SkiesRetailOp skies_retail_ops[];
extern const SkiesRetailFunction skies_retail_functions[];
extern const uint32_t skies_retail_function_count;
/* The SHA-1 of the retail DOL, from the decomp's config.yml. */
extern const char skies_retail_dol_sha1[];

#endif
