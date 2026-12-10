/*
 * 2D draw trace (--trace-2d <file>, docs/widescreen.md): every orthographic draw's
 * screen rectangle in 640x480 space and its texture's pack name, written by aurora
 * (aurora::gfx::set_trace_2d). For planning widescreen layouts. Off by default.
 */
#include <aurora/gfx.hpp>

extern "C" {
#include "platform.h"
}

/*
 * Game: none (host debug option).
 * In: path, the file to write (truncated).
 * Out: none.
 * Side effects: aurora appends one line per distinct texture and screen rectangle drawn
 *   under an orthographic projection, flushed per line.
 * Confirmed: the boot, title and field traces of docs/widescreen.md.
 */
extern "C" void skies_trace_2d_open(const char *path) { aurora::gfx::set_trace_2d(path); }
