# 0037: A Flatpak of the Linux download

Status: accepted (2026-12-08)

Amends [0034](0034-steam-deck.md), which chose a tarball and ruled out a Flatpak because
its sandbox would hide the disc, the EmuDeck folders and Dolphin's font from the
launcher's search. Endymion asked for the release packaging to include a Flatpak for Linux
(2026-12-08): it is how most Linux players, and Steam Deck players in Desktop Mode
(Discover), expect to install an app.

**Decision:**

1. **The Flatpak sits beside the tarball, and repacks it.** `platforms/linux/flatpak/`
   holds the manifest, menu entry, AppStream metadata and `build.sh`, which takes the
   tarball `package.sh` made; the binary is the one the tarball ships, built once on
   Ubuntu 22.04 for x86-64-v3. Shipped as a `.flatpak` bundle from the port's own
   releases, on `org.freedesktop.Platform` 26.08 from Flathub. Not on Flathub: the game
   needs the player's disc, and a build from source there could not fetch aurora's
   prebuilt dependencies.
2. **The app id is `io.github.itsendymion.skieseternal`**, the release identity; nothing
   in the Flatpak names the owner.
3. **The sandbox opens exactly where the launcher looks**, read only: EmuDeck's
   `~/Emulation` and `/run/media` (microSD cards), Dolphin's GC folders; anything else
   through the file-chooser portal. It also gets the GPU and every input device
   (`--device=all`, for SDL's hidraw controller drivers), X11 and Wayland, and sound.
4. **One game folder for both downloads.** Inside the Flatpak the port uses
   `~/.local/share/Skies Eternal/`, which the manifest exposes, rather than the
   sandbox's `~/.var/app/...`: the disc, font, settings and saves are where the README
   says, whichever download the player installed.

docs/flatpak.md has the details.
