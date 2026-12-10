# 0036: The Mac app and its download

Status: accepted (2026-12-08)

The official release ships macOS as a download players open with a double-click
(Endymion, 2026-12-08). Until now the Mac build was a bare `skies-eternal` executable,
started from Terminal, linked against Homebrew's SDL3, abseil, libpng, FreeType and zstd
and built for the macOS it was built on (27).

**Decision:**

1. **An app, "Skies Eternal.app", in a disk image.** `platforms/macos/make-app.sh` puts
   the game, dcaudio, the Info.plist and the icon together (the build target `app`);
   `platforms/macos/package.sh` strips it, adds the licences and the README and writes
   a DMG with a link to Applications. The executable keeps its name, so a double-click
   and Terminal start the same program, and the build directory keeps its bare
   `skies-eternal` for the tools that run it.
2. **Apple silicon only** (arm64), as the Mac builds already were. A universal build
   waits for demand (Endymion, 2026-12-08).
3. **Self-contained, for macOS 13 and later.** The `macos-app` preset builds SDL3 from
   source and fetches abseil, libpng, FreeType and zstd rather than finding Homebrew's,
   so the game needs only the system's libraries; package.sh refuses a build that links
   anything outside /usr/lib and /System. Homebrew's own builds target the newest macOS,
   so linking them would hold the app to it too.
4. **Signed ad hoc, not notarized.** A Developer ID certificate carries its holder's
   legal name, and the release goes out under the pseudonym Endymion. Apple silicon runs
   nothing unsigned, and an ad-hoc signature names nobody. The cost is Gatekeeper's
   first-launch refusal, which the README walks through (Open Anyway in Privacy &
   Security on macOS 15 and later, Control-click > Open before it).
5. **Nothing of the builder's in what ships.** The bundle identifier is
   `io.github.itsendymion.skieseternal`; package.sh fails if the build machine's home
   folder, user name, full name or git identity shows in any file of the image, and the
   preset maps the source folder out of `__FILE__`.

docs/macos.md has the details.
