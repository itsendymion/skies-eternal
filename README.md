<p align="center"><img src="assets/title/eternal-logo.png" alt="Skies of Arcadia Eternal" width="560"></p>

# Skies of Arcadia Eternal for the PS Vita

*Skies of Arcadia Legends* (GameCube) running natively on the PS Vita, at the original's 30 frames a second and with the
picture filling the Vita's screen.

This branch holds the source of the Vita version, which has its own releases (`vita-1.0`). The versions for Windows,
macOS, Linux, the Steam Deck and Android are on the [main branch](../../tree/main), and what they add in graphics
options isn't in this one.

**It contains nothing from the game.** You need your own disc.

> An unofficial fan project, not affiliated with or endorsed by SEGA, Nintendo or Sony.
> *Skies of Arcadia* is a trademark of SEGA.

## What you need

- **A PS Vita that runs homebrew** (HENkaku or h-encore, with "Enable Unsafe Homebrew" on in HENkaku's settings) and
  [VitaShell](https://github.com/TheOfficialFloW/VitaShell).
- **Your own disc image** of *Skies of Arcadia Legends*, the USA release (GEAE8P), as a plain `.iso`, and 1.5 GB of
  room on the memory card for it. (The European one, GEAP8P, has only been tried in an emulator.) If yours is an `.rvz` or `.ciso`, Dolphin turns it into an `.iso` (right-click the
  game, Convert File).
- **Recommended: `libshacccg.suprx`**, Sony's shader compiler, in `ur0:data`. Many Vita homebrew programs need it, so
  you may have it already; the ShaRKF00D app installs it. The game brings the shaders it needs and plays without the
  compiler, but if it meets one we missed, that thing isn't drawn.

## Installing it

1. Download `skies-eternal-vita-1.0.vpk` from the [Releases](../../releases) page, copy it to the Vita and install it
   with VitaShell.
2. Copy your `.iso` into `ux0:data/skies-game` (make the folder if it isn't there). Any file name works.
3. Start **Skies Eternal** from the home screen.

Saves are in `ux0:data/skies-game/saves`, in Dolphin's own format (`.gci`), so they copy either way between the Vita,
Dolphin and the other versions of this port.

## Controls

| Vita | GameCube |
| --- | --- |
| Cross, circle, square, triangle | A, B, X, Y |
| Left stick, right stick, D-pad | the stick, the C-stick, the D-pad |
| L, R | L, R |
| Select | Z |
| Start | Start |

## Options

The first start writes `ux0:data/skies-game/options.txt`. Open it in VitaShell's text editor and take away the `#` in
front of an option to turn it on: saving anywhere, loading where you saved, fewer or more random battles, quicker
ladders, and the original 4:3 picture instead of the full screen.

## Good to know

- The cheats menu (L + R + Start), the launcher, photo mode and the graphics options of the other versions aren't in this
  one.
- If something goes wrong, `ux0:data/skies-game/errors.txt` says what the game was doing. Please attach it to an issue
  and say that it's the Vita version.

## How it works

The game's own code, from the [decompilation](https://github.com/itsendymion/skies-decompiled), is compiled for the
Vita's processor, and three of its cores share the work: one runs the game, one turns the GameCube's graphics commands
into the Vita's, and one mixes the sound. `scratch/vita-gles` is that graphics half, written for this version, and
`scratch/vita-game` the rest of what the Vita needs.

## Building it

It is built on a Mac, with [VitaSDK](https://vitasdk.org/) in `~/vitasdk` (with its `vitaGL`, `vitashark`,
`SceShaccCgExt`, `mathneon` and `taihen` packages), Homebrew's `llvm`, `llvm@21`, `lld` and `sdl3`, and Python with
`Pillow`.

```sh
git clone --recursive -b vita https://github.com/itsendymion/skies-eternal
cd skies-eternal
cmake --preset macos-release                 # fetches the libraries whose headers it uses
cmake --build build/macos-release --target generated/free_font_bin.c generated/region_maps.c generated/bundled_mods.c
zsh scratch/vita-game/build.sh               # build/vita-game/app
python3 scratch/vita-game/bubble.py          # build/vita-game/skies-eternal.vpk
```

## Credits

- [vitaGL](https://github.com/Rinnegatamante/vitaGL) and [vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK) by
  Rinnegatamante, which the drawing stands on (LGPL-3.0), with
  [SceShaccCgExt](https://github.com/bythos14/SceShaccCgExt) by bythos14 (LGPL-2.1) and math-neon by Lachlan
  Tychsen-Smith (MIT).
- [VitaSDK](https://vitasdk.org/) and everyone who keeps the Vita's homebrew scene going, and
  [Vita3K](https://vita3k.org/), the emulator much of the testing ran in.
- [aurora](https://github.com/encounter/aurora) by Luke Street and contributors,
  [Dolphin](https://dolphin-emu.org/) and [Lua](https://www.lua.org/), as for the other versions.
- Much of the porting work was done with Claude, Anthropic's AI model.

The installer holds these libraries' licences, in `licenses`.

## License

MIT for the port's own code; see [LICENSE](LICENSE). The game code under `src/game`, `src/engine` and `src/musyx` is
reverse-engineered from SEGA's game, and this project claims no rights over it. `tools/dcaudio` is a separate tool
whose renderer builds against Highly Theoretical, so it is GPLv3.
