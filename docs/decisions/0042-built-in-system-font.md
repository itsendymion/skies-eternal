# 0042: A built-in stand-in for the console's font

Status: accepted (2026-12-11)

The game draws the text it shows before it reads its own font (`FontData.US`) with the
GameCube's IPL ROM font (`text_setup_console_font`, `text_draw_queued_character`; the port's
`OSLoadFont` and `OSGetFontTexel` are in `src/host/font.c`). The ROM is not on the disc, so
the port asked every player for a dump, `font_western.bin`, and stopped with an error box
when there was none. The launcher let a player press Set Sail without one, straight into that
error (Endymion, 2026-12-11), and most players have no dump.

**Decision:**

1. **The port builds in Dolphin's free replacement font.** Dolphin ships
   `Data/Sys/GC/font_western.bin`, drawn from Droid Sans with its `gc-font-tool` in the IPL
   font's exact format (Yay0; 24x24 cells, 21x21 to a 512x512 two-bit sheet), under the
   Apache License 2.0. `assets/font` holds it byte for byte, with Dolphin's licence file;
   `cmake/EmbedFile.cmake` compiles it in, and every package carries the licence.
2. **The player's own font still wins.** `--font`, then `font_western.bin` in the start
   folder, then the stand-in. The launcher still finds a dump in Dolphin's `GC` folder and
   beside the game, as before.
3. **The font is optional in the launcher.** Its row has the on/off switch the other file
   rows have, says "Built in" and what that means when none is chosen, and checks a chosen
   file the way the game will read it. Set Sail never waits for it.
4. **A font that won't load is not fatal.** The game logs it and uses the stand-in: the font
   only draws text shown before the game's own font is read, and a font path gone stale in
   `launcher.ini` should not keep anyone from playing. The error box remains only for a
   build whose own copy fails to decode.

Players will hardly ever see it. From boot to the title (1500 frames, on the Mac,
2026-12-11) a debugger counted no calls to the console-font glyph drawer: the game's own
font is loaded by frame 10, and the Sega and Overworks screens are pictures. Read from code,
the user is a disc-error screen that early, which the port's drive never raises; forced with
the debugger, the stand-in drew it cleanly. Runs with no font, with `--font` and with a junk
`--font` file all reached the title with the stand-in or the given font, as logged.

Generating a stand-in was the option the font plan left for later
(the development notes, "The console font is not on the disc"). Taking Dolphin's rather
than drawing one keeps the glyphs players already see in Dolphin without a dump.
