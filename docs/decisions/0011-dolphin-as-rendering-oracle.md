# 0011: Dolphin as the oracle for what the port draws

Status: accepted (2026-10-04)

Milestone 2 got the game running through the title, the attract demo and New Game
with no memory errors, but nothing checked what it drew. The first look showed a red
title screen, no 3D models at all, and wrong fades. A crash-free run does not show
these; only a comparison with the real game does.

**Decision:** Dolphin running the user's disc is the reference for the port's output.
The port and Dolphin each save frames and texture dumps from the same boot, and the
comparison drives the fixes:

- `--capture <frame,...>` (with `--capture-dir`) saves the listed frames as PNGs
  (`src/devtools/capture.cpp`): at the end of the frame it reads back aurora's colour
  target. Frames count from boot as `--frames` counts them.
- `--dump-textures <dir>` turns on aurora's texture dumps, which use Dolphin's file
  names (`tex1_<w>x<h>_<hash>_<format>`). The same name means the same source bytes,
  so the decoded pixels must match Dolphin's dump of that name.
- `tools/oracle/oracle.py` drives a Dolphin build with the local automation service
  (Endymion's `dolphin-ai` fork) started with the debugger on (`-d`, so breakpoints
  fire under the JIT). It saves Dolphin's frames, reads retail memory, logs a retail
  function's arguments and caller at a breakpoint, and compares texture dumps.

Frames from the two do not line up exactly: the port's frame count starts at the
game's first frame, and Dolphin counts presented frames from power-on. Compare by
content, then use breakpoints and memory reads for the exact values.

All of this output comes from the user's disc and stays out of git (decision 0005).

## First findings

- Textures: all 130 the port used up to the title decode exactly as Dolphin decodes
  them.
- The identity matrix `lbl_803007C8`, the base of the game's matrix stack, was declared
  only as bytes and stayed big-endian, so every model was scaled to nothing. It now
  has a curated layout.
- Byte structures such as `GXColor` were swapped as words because `symbols.txt`
  annotates them `data:4byte` (CodeWarrior copies a 4-byte structure with one
  `lwz`). `tools/port/datalayout.py` now trusts a declared structure of bytes over
  the annotation; plain `u8`/`char` declarations still defer to it. The frame fade's
  colours read from Dolphin's memory confirmed the byte order.
- A matching unit's float literal is bound to a retail constant when the decomp
  relinks, so the matching check never compares its value. The six Euler rotation
  helpers fn_80292000..fn_80292A60 write the degree factor `0.017453292f`, but their
  retail constants (read in Dolphin) are 2π/65536: Ninja angles have 65536 units per
  turn. Every character joint was rotated by about 180 times too much. The
  `retail-literal` transform makes such a literal read its retail constant.
