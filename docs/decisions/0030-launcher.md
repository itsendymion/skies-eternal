# 0030: A launcher in the game's own window that writes the command line

Status: accepted (2026-11-20)

Every option the port adds is a command-line flag (docs/flags.md lists 70-odd). That
suits scripted runs, but not a player who double-clicks the app, nor Android, where there
is no command line at all, and Endymion wanted to stop typing flags to try them.

**Decision:**

1. **In the game's window, before the game.** Started without `--disc` (or with
   `--launcher`), main initialises aurora and runs the launcher's own frame loop with
   aurora's Dear ImGui, the UI layer the cheats menu and the shader notice already use.
   No second program to build, sign or ship, and the same code on macOS, Windows, Linux
   and Android. aurora also offers RmlUi (HTML and CSS); ImGui needed no new asset
   pipeline and its draw lists are enough for the look (decision 3 below).
2. **It writes a command line, nothing else.** The launcher's only output is argv: the
   flags given, then the ones its settings stand for. main reads that argv exactly as it
   reads a typed one, so a launched game and a typed one cannot differ, a soft reset
   restarts the process with the launcher's argv (no launcher the second time), and
   play.sh's recordings replay with the same flags (`--launcher-record`). A flag given
   on the command line wins and shows locked.
3. **One table of options.** Each option is a row in `launcher_model.cpp` naming the
   flags it stands for and the flags that lock it; adding a flag to the launcher is a row
   there and a line in docs/launcher.md. Test and trace flags stay off it.
4. **Drawn, not painted.** The sky, clouds, islands, ship and Moon Stones are draw-list
   shapes; the only art is the Eternal logo and two OFL typefaces (assets/launcher).
   Endymion liked the hand-drawn look as it is (2026-11-20).
5. **Settings beside the scripts.** `launcher.ini` (key = value) in SDL's pref folder,
   where the scripts folder already lives; the mod list writes the scripts folder's
   `mods/load_order.txt`, the file the scripts already read (decision 0023).

**Not covered yet:** picking the disc on Android (SDL's picker gives a content URI that
the disc reader can't open), and options that must be known before aurora starts
(`--card-dir`, `--dump-textures`, `--background`), which stay command-line only.
