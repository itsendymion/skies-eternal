# Electrum's swirling ground: a scroll added to byte-swapped units

Session 30 (Endymion's pad30, 2026-11-09). In the fortress, Electrum's cast fills the
ground with a green swirl. In the port it showed as long streaks and tiles that
overlapped where they shouldn't. The purple glow before it was fine.

## How it was found

1. **A soak with random battles** (tools/soak/soak.py, from frame 158,000) met an
   Electrum cast at frame 176,156; the swirl runs ~176,270 to ~176,400.
2. **Trace the swirl's draws.** aurora's draw trace (local only) keyed by texture
   (64x64_c9d681bd41214c2d, the rosette disc) dumped each fan's vertices and its
   GX_VA_TEX0 array: stride 6, {u, v} big-endian at 8 fractional bits, then the next
   vertex's host-order index. In the first battle that draws the effect (frame
   93,013), the centre was (0x0161, 0xFC7F) and one ring vertex 0x01FE where its
   neighbours (0x0101, 0x010B) put it at 0x00FE: one texture width (0x100) off. At
   176,301, four ring vertices were 0x22BF/0x22C9/0x22D9/0x22ED against a centre of
   0x221F: all one width too high.
3. **Watching writes during the swirl caught nothing** (a page watch, then one narrowed
   to the array with a thread re-protecting the page). The first try only caught the
   party HUD's colour (fn_80027C04), which shares the page and unprotected it for the
   rest of the frame.
4. **The file as loaded was right.** Dumping the model file before and after
   skies_model_file_to_host showed the units untouched by the conversion, and the
   disc's values were consistent: centre (0x0063, 0xFF7D), the bad ring vertex
   (0x0000, 0xFF7D). So something adds an offset after loading.
5. **A watch armed at load** on the file's units named the writer at frame 93,013:
   fn_80230920, reached through fn_8023080C from fn_8005E9D4 (the effect's per-frame
   handler, which passes its config's pair_07C).

## The cause

fn_80230920 compiles from the decomp and does `p[1] += offset[0]` on each vertex's u
and v. The port leaves those units big-endian (GX reads them as an array), so the host
added a host-order step to a byte-swapped value: the carry ran from the unit's high
byte into its low byte. A unit whose low byte didn't carry came out 0x100 higher than
its neighbours that did. Every value seen fits a total host-order step of -0x1FF on u
(0x0063 to 0x0161, 0x0003 to 0x0101, 0x0000 to 0x01FE).

## The fix

src/engine/graphics/fn_80230920.c loads and stores each unit big-endian (and the strip counts of
0x43 and up, which the converter leaves big-endian). After it, the same fan reads
centre 0xFE64 and the ring vertex 0xFE01: one uniform offset, 0x63 apart as on the
disc. Captures every 5 frames from 176,260 to 176,405 with and without the fix show
the streaks replaced by the cloudy swirl.

## What else it fixes

Nine callers scroll through fn_8023080C or fn_802307EC: the battle effect handlers
fn_8004A40C, fn_80044B24, fn_800454A0, fn_80059D6C, fn_8005E9D4, fn_80045CD8 and
fn_80041664, the node colour command fn_8005A694, and the stage objects fn_8000E02C and
fn_8007E44C. Any effect or stage model with a scrolling texture drew it wrong the same
way.
