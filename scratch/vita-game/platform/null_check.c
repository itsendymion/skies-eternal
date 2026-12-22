/* A build with VITA_NULL=1 (survey.py) calls this before the game goes through an empty pointer, which the
 * emulator lets pass and the Vita does not. Each place is told once; where.py names it. */
#include <stdio.h>

void __ubsan_handle_type_mismatch_minimal(void) {
    static void *seen[256];
    static int count;
    void *const from = __builtin_return_address(0);
    for (int i = 0; i < count; i++) {
        if (seen[i] == from) {
            return;
        }
    }
    if (count < 256) {
        seen[count++] = from;
        fprintf(stderr, "EMPTY POINTER at %p\n", from);
    }
}
