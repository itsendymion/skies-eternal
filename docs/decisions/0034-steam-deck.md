# 0034: The Steam Deck and Linux download

Status: accepted (2026-11-24); a Flatpak joins the tarball in [0037](0037-flatpak.md)

The official release ships Android, macOS and a Steam Deck build that other people
download (Endymion, 2026-11-24). Until now Linux was a build-only platform: CI compiled
`linux-x64-debug`, nothing ran it, and nothing packed it.

**Decision:**

1. **One download for the Deck and desktop Linux.** A tarball (`platforms/linux/
   package.sh`) holding the game, a desktop entry and icons, a script that adds the entry
   to the applications menu, and the player's README. The player adds it to Steam as a
   non-Steam game. Not an AppImage (it needs FUSE and adds nothing a folder doesn't
   here), and not a Flatpak (its sandbox would hide the disc, the EmuDeck folders and
   Dolphin's font from the launcher's search).
2. **Built on Ubuntu 22.04 for x86-64-v3, the C++ runtime linked in.** The C library is
   the one thing taken from the player's system, and 22.04's (2.35) is older than every
   SteamOS 3. x86-64-v3 gives the Deck's FMA to the sources retail built with
   multiply-add fusing, so they round as on the Gekko (decision 0013), which a plain
   x86-64 build can't; it costs PCs from before 2013.
3. **The Deck is a handheld, as Android is.** `skies_handheld()` decides the defaults
   both share: full screen, widescreen on, the launcher bigger and made for a finger.
   Detected from Steam's `SteamDeck=1` or the Deck's board name, overridden by
   `SKIES_HANDHELD`.
4. **Nothing in Game Mode needs a keyboard or a file picker.** The launcher finds the
   disc and font where a Deck player keeps them (its own folder, beside the game,
   EmuDeck's GameCube folder, Dolphin's GC folder), and a controller's Select held at
   start opens the launcher as Shift does.
5. **Built by hand, like every platform build.** An opt-in job in the Build workflow
   (`steamdeck`), which Endymion starts; or on the Deck itself in a distrobox container.

docs/steam-deck.md has the details and what is still to check on a Deck.
