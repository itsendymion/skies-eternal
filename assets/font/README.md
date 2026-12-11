# The built-in system font

The game draws the text it shows before it reads its own font (`FontData.US`) with the
GameCube's IPL ROM font, which is in the console, not on the disc (`src/host/font.c`).
A player can give the console's own font with `--font` or the launcher's System font row;
without one, the port uses this stand-in, compiled in by `cmake/EmbedFile.cmake`.

| File | What it is |
| --- | --- |
| `font_western_free.bin` | Dolphin's free replacement for the Western IPL font, `Data/Sys/GC/font_western.bin` at dolphin-emu/dolphin commit `24911ee730d1` (last changed in `0f1ce0e1f4`, 2016; drawn in `f3aea4b5bc`, 2015), byte for byte. sha256 `4ad991be2b0aa305f09b90a79fc50f57833b30b008890b5ef1336cc3d9d0bae0`. |
| `font-licenses.txt` | Dolphin's licence file for it, unchanged: generated with Dolphin's `gc-font-tool` from Droid Sans, Copyright 2006-2014 Google, Apache License 2.0. |

It has the console font's layout (Yay0-compressed; 24x24 cells, 21x21 to a 512x512
two-bit sheet, characters 0x20 to 0xFF), so the same loader reads both. The packages
carry `font-licenses.txt` with the other licences.
