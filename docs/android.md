# Android

The game runs on Android as an APK (arm64 only). The first device is an AYN Odin 2
Portal (Snapdragon 8 Gen 2, Adreno 740, 1920x1080 at 60 Hz, built-in controls). The second
is an AYN Odin 3 Portal (2026-12-09: Android 15, a 1080x1920 panel shown as 1920x1080
landscape at 120 Hz, density 369 like the Odin 2's, so the launcher draws at 2x; the built-in
pad reports itself as an "Xbox Wireless Controller"). The intro plays at a steady 30 fps.

## Building and installing

On the Mac (CI builds the same APK in the Build workflow's android-arm64-debug job):

```sh
source ~/projects/android-tools/env.sh     # SDK, NDK 30, JDK 17, Gradle 8.12, rustup
cmake --preset android-arm64-release && cmake --build --preset android-arm64-release
tools/android/pipeline_seed.py write       # the starter shader cache, below
gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=$PWD/build/android-arm64-release
adb install -r platforms/android/app/build/outputs/apk/debug/app-debug.apk
```

The release preset is the one to play: the debug one is too slow for a handheld.
platforms/android/README.md has the toolchain details (NDK, Rust's
`aarch64-linux-android` target, JDK 17, Gradle).

## The disc and the font

Android has no command line, so the game always opens the launcher. SDL's file picker
answers with `content://` addresses, which the disc reader can't open yet, so the
disc and font go in the app's own folder on shared storage instead:

    /storage/emulated/0/Android/data/io.github.itsendymion.skieseternal/files/

(`/sdcard/Android/data/...` is the same place.) The launcher finds the first disc
image there (.iso, .gcm, .rvz, .ciso and so on, by name) and `font_western.bin`. Copy
them in with adb, or with a computer's USB file transfer; the device's own file
manager can't reach `Android/data` on Android 11 and later.

```sh
adb shell mkdir -p /sdcard/Android/data/io.github.itsendymion.skieseternal/files
adb push "Skies of Arcadia Legends (USA).rvz" font_western.bin /sdcard/Android/data/io.github.itsendymion.skieseternal/files/
```

The folder is the port's own folder on Android (`skies_user_folder`,
src/host/user_folder.c), so it also holds what that folder holds on the desktop:
`launcher.ini`, `scripts/` (the enemy scripts and `mods/`), the memory card
(`USA/Card A`, where save files go too), and aurora's controller map. A save copied
from the Mac's `~/Library/Application Support/Skies Eternal/USA/Card A` plays on the
handheld. Uninstalling the app deletes the folder.

Three optional folders are found the same way when copied in under these names, and
switched on the first time (the launcher's switch turns them off again):

| Folder | Launcher option | Flag |
|---|---|---|
| `textures/` | Texture pack | `--textures` |
| `lipsync/` | Lip sync | `--lip-sync` |
| `dcmusic/` | Dreamcast soundtrack | `--dreamcast-music` |

The launcher can also make `dcmusic/` on the handheld: copy the Skies of Arcadia
Dreamcast discs into the app's folder (`.chd` files, or each `.gdi` with its tracks in a
folder of its own) and press **Import the Dreamcast music** under Sound
([launcher.md](launcher.md), "The Dreamcast soundtrack's import"). It runs dcaudio, which
the APK carries as `libdcaudio.so` (packaged unpacked, so it can be run), on four cores;
its licence and source archive are in the APK's `assets/licenses/`.

Saves from the Mac go in `USA/Card A/` (the `.gci` files of a play card's `USA/Card A`,
for instance `~/projects/skies-play/card`).

## Controls

The built-in controls are an Xbox-style pad to SDL, mapped as on the desktop: A, B, X,
Y by position (the bottom face button is the GameCube's A), the analog triggers are L
and R, R1 is Z, Start is Start. Save anywhere is L+R+Z.

## The launcher on a handheld

The launcher is laid out for a 1280x720 window. On a screen whose system asks for bigger
things (Android's density: 2.31 on the Odin 2's 7-inch screen) it grows to fill the
window and up to a third past that, never past what the system asks
(`ui_scale_for`, launcher_ui.cpp): 2x on the Odin 2. Past the fit it lays out compact (a
smaller logo and footer, the panel the full width), as if the window were 960x540. A
desktop monitor asks for 1, so a desktop window keeps its size. The game starts full
screen on Android, hiding the status and navigation bars; in a window the Odin 2 gave
1920x970. `tools/launcher/preview.py --size 1920x1080 --scale 1 "odin:deck=0,ui=2"` draws
it as the handheld shows it. (1.5x, the plain fit, was still hard to read in the hand.)

Touch: aurora turns SDL's touch-to-mouse events off, so the launcher takes the finger
events itself. A tap clicks where the finger lifts. A finger that travels more than
about 10 points drags what is under it one to one, and a flick keeps the list gliding
and slowing as a phone's does (a touch stops it without clicking). A finger on the
scrollbar, or within about a thumb's width to its left, holds the scrollbar: the grab
jumps under the finger and follows it. On a handheld the bar is drawn 18 points wide
instead of 12. The built-in controls work too: the D-pad moves between the options
and A presses.

## The starter shader cache

Aurora skips a draw whose pipeline is still compiling, and a new install has none
compiled, so the first time each scene plays things appear late: on the Odin 3's first run
of the intro (2026-12-09) Endymion saw "a lot of stuff pop into existence". Recorded with the
cache emptied and again with it filled, the filled runs match frame for frame, and the
empty one draws the fortress's searchlights about half a second late
([lessons-learned.md](lessons-learned.md), "A new install has no shader pipelines").

Aurora merges `initial_pipeline_cache.db` into its cache at startup and compiles every
config in it in the background, the earliest used first. It opens the file through SDL by
a relative name, which on Android reads the APK's assets, so no code is needed:
`tools/android/pipeline_seed.py write` copies the configs of the Mac's own cache
(`~/Library/Application Support/Skies Eternal/pipeline_cache.db`, or `--from`) that match
the aurora being built into `build/android-arm64-release/android/assets/`, and Gradle
packages it. The configs are pipeline state, not compiled shaders, so one cache serves every
GPU. On the Odin 3 the launcher's footer counts the 4,460 down ("The crew is caulking the
hull") in about a minute, and a fresh install's intro then draws everything on time.
The configs come from running the game, so the file stays under `build/`; CI's APK has none.

## Defaults

The launcher starts with widescreen on (the screen is 16:9 and the game fills it).
Smooth motion stays at 30 until it has been measured on a device.

## App icon

The icon is the launcher's ship (`ship()` in launcher_ui.cpp), drawn at the same
coordinates as vectors by `tools/android/app_icon.py`, so the two stay one ship. It is
an adaptive icon (`res/mipmap-anydpi-v26`): a background layer, the ship as the
foreground layer, and a one-colour monochrome layer that Android 13's themed icons tint
(the trim is a gap through the hull, the portholes and the cabin lamp are holes, the
wing is drawn at half strength). The legacy PNGs in `res/mipmap-*dpi` are the same
layers flattened at 48 dp for launchers older than adaptive icons; at minSdk 28 every
device takes the adaptive one, so they are only a fallback.

The script holds five looks: `sky` (the launcher's morning sky and cloud sea), `sunset`
(the ship crossing a low sun), `spyglass` (the launcher's navy panel and gold rim
around a round window on the sky), `moon` (the sunset with a bigger moon and the ship
rimmed in navy) and `moonlit` (a night sky with stars, a big gold moon behind the whole
ship, the ship rimmed in navy so its pale sails stand out from the moon). The app uses
`moonlit` (Endymion's pick, 2026-11-24). The resources are generated:
change the script and rerun it rather than editing them.

```sh
pip install cairosvg pillow
python3 tools/android/app_icon.py write [--variant sky|sunset|spyglass|moon|moonlit]
python3 tools/android/app_icon.py preview      # build/app-icon/icon-*.png: masks, sizes, themed
```
