/*
 * The game's heap allocator on the host (heap_init_descriptors and the units around it, a
 * copy of the SDK's OSAlloc in the game's own code). porting rules: "ABI and data
 * assumptions to preserve now" and "Volatile current heap index — heap_current_index".
 *
 * The allocator keeps its retail shape: up to N heap descriptors at the start of
 * the arena, 32-byte aligned cells with a 0x20-byte header, the minimum split of
 * 0x60, first fit or best fit (heap_best_fit), and coalescing on free. On the host
 * a cell header holds two pointers and a size (24 bytes), which still fits in
 * the 0x20 bytes retail reserves, so allocations stay 32-byte aligned and keep
 * their retail spacing.
 */

#ifndef SKIES_OVERRIDE_HEAP_H
#define SKIES_OVERRIDE_HEAP_H

#include <stdint.h>

typedef signed int s32;
typedef unsigned int u32;

typedef struct HeapCell {
    struct HeapCell *previous;
    struct HeapCell *next;
    s32 size;
} HeapCell;

typedef struct HeapDescriptor {
    s32 size;
    HeapCell *free;
    HeapCell *allocated;
} HeapDescriptor;

#define HEAP_HEADER_SIZE 0x20
#define HEAP_ALIGNMENT 0x20
#define HEAP_MIN_CELL 0x40
#define HEAP_MIN_SPLIT 0x60

/* Rounds a host address up or down to the heap alignment. */
#define HEAP_ROUND_UP(pointer) ((char *)(((uintptr_t)(pointer) + (HEAP_ALIGNMENT - 1)) & ~(uintptr_t)(HEAP_ALIGNMENT - 1)))
#define HEAP_ROUND_DOWN(pointer) ((char *)((uintptr_t)(pointer) & ~(uintptr_t)(HEAP_ALIGNMENT - 1)))

extern HeapDescriptor *heap_descriptors; /* the descriptor array */
extern s32 heap_descriptor_count;             /* its length */

/* The allocator (src/engine/memory/heap.c), by retail address. */
s32 heap_check(s32 heap);                                 /* check a heap; free payload or -1 */
void heap_destroy(s32 pool_index);                          /* destroy a heap */
s32 heap_create(void *start, void *end);                   /* create a heap; its index or -1 */
void *heap_init_descriptors(void *arenaStart, void *arenaEnd, s32 heapCount); /* place the descriptors */
int heap_set_current(int heap_index);                           /* set the current heap; the old one */
void *heap_shrink_allocation(s32 pool_index, void *allocation, s32 size);      /* shrink in place */
void heap_free(s32 heapIndex, void *allocation);         /* free */
void *heap_allocate_zeroed(s32 pool_index, u32 size);               /* allocate zero-filled */
void *heap_allocate(s32 heapIndex, u32 size);                /* allocate */
HeapCell *heap_insert_free_cell(HeapCell *list, HeapCell *cell);     /* insert into a free list, coalescing */

/* The arena the allocator owns, as host addresses. Retail keeps it in the u32s
 * heap_arena_start_retail and heap_arena_end_retail, which cannot hold a host pointer; only
 * heap_check's checks and the soft-reset path (boot_clear_static_data_band, milestone 3) read it. */
extern char *skies_heap_arena_lo;
extern char *skies_heap_arena_hi;

/* Checks every heap after an allocation or free when SKIES_HEAP_CHECK is set
 * (heap.c). */
extern void skies_heap_debug_check(const char *operation, s32 heap, void *block, u32 size);

/*
 * Red zones (plan section 5.4, debug builds with AddressSanitizer). The heap lives in
 * MEM1, one host allocation, so ASan cannot see a block overrun on its own. The
 * allocator therefore poisons free memory, every cell header and the slack past
 * the size a caller asked for, and unpoisons exactly that size on allocation: a
 * write past a block stops at the write. The heap units themselves read and write
 * headers, so they are compiled without instrumentation (HEAP_UNSANITIZED,
 * the attribute on each function in heap.c).
 */
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define SKIES_HEAP_RED_ZONES 1
#endif
#endif
#ifdef SKIES_HEAP_RED_ZONES
extern void __asan_poison_memory_region(void const volatile *address, __SIZE_TYPE__ size);
extern void __asan_unpoison_memory_region(void const volatile *address, __SIZE_TYPE__ size);
#define HEAP_POISON(address, size) __asan_poison_memory_region((address), (__SIZE_TYPE__)(size))
#define HEAP_UNPOISON(address, size) __asan_unpoison_memory_region((address), (__SIZE_TYPE__)(size))
#define HEAP_UNSANITIZED __attribute__((no_sanitize("address")))
#else
#define HEAP_POISON(address, size) ((void)0)
#define HEAP_UNPOISON(address, size) ((void)0)
#define HEAP_UNSANITIZED
#endif

#endif
