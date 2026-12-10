/*
 * GX synchronisation the SDK leaves implicit.
 *
 * On the console the GPU reads a texture when it draws with it, and a block the game
 * frees keeps its bytes until something reuses it, so freeing a texture right after
 * the draws that sample it is harmless. Aurora reads textures when its FIFO processor
 * reaches those draws, which may be after the game has freed (and, under the heap's
 * red zones, poisoned) or reused the block. skies_gx_drain closes the open primitive
 * and waits until aurora has processed every command written so far; the texture
 * heap calls it before it frees a block (src/engine/memory/fn_80005AD8.c). aurora's public
 * GXDrawDone would also do it, but it queues a draw-done token that runs the game's
 * draw-done callback.
 */

#include "../../extern/aurora/lib/gx/fifo.hpp"

extern "C" void skies_gx_end(void);

extern "C" void skies_gx_drain(void) {
    skies_gx_end();
    aurora::gx::fifo::drain();
}
