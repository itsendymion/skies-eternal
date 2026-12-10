# The first Android bring-up (Odin 2 Portal, 2026-11-23)

The port had an Android preset, a Gradle wrapper and a CI job since milestone 2, but had
never run on a device. The first device was an AYN Odin 2 Portal (Snapdragon 8 Gen 2,
Adreno 740, Android 13 / SDK 33, a 7-inch 1920x1080 screen), reached over USB adb from
the Mac. It booted to the title and the 3D attract intro at a steady 30 frames a second
(30.2 over 4 s, five hitches over 40 ms) on the first install. Everything that stood in
the way was around the game, not in it.

## The build

- **The minimum API level decides which libc calls exist.** The app targets
  `android-28`. bionic has `backtrace` only from API 33 and `timespec_get` only from API
  29, so the release preset failed to link on main although CI's debug job had built
  before: the 2D caller trace and the cel-shade trace (`backtrace`) and quick moves'
  clock (`timespec_get`) had arrived since. The traces are off on Android; quick moves
  read `CLOCK_MONOTONIC`. `gx_copy.cpp` also includes aurora's `gx.hpp`, which needs
  Abseil, so `skies_runtime` links it. Rule: a host feature that reaches for a POSIX or
  C11 call checks bionic's API level, and the Build workflow's Android job is run after
  one (it is the only thing that compiles for Android).
- **Gradle 9 is too new for AGP 8.7**; brew's `gradle` is 9.3, so Gradle 8.12 (what CI
  uses) lives in `~/projects/android-tools/gradle-8.12`. Brew's `rust` has no Android
  target; brew's `rustup` (keg-only) with `aarch64-linux-android` does. The Mac's SDK is
  brew's `android-commandlinetools` (`/opt/homebrew/share/android-commandlinetools`), not
  `~/Library/Android/sdk`. `source ~/projects/android-tools/env.sh` sets it all.
- **Gradle's strip step doesn't run with NDK 30**, so the first APK carried a 123 MB
  unstripped `libmain.so`. The CMake build now keeps the full library at
  `build/android-arm64-release/android/libmain.so` (for symbolising crash backtraces)
  and packages a copy without debug info: 51 MB.

## Giving the game its disc

- **On Android SDL's pref path is private and its file picker answers with `content://`
  addresses.** The launcher's Choose file... gave a URI the disc reader (a file path to
  aurora's nod) can't open, and the port's own folder (`SDL_GetPrefPath`, where
  launcher.ini, scripts/ and the card live) is under `/data/data/<package>`, out of
  reach of adb push or a computer. `skies_user_folder` (src/host/user_folder.c) is the
  pref path on the desktop and `getExternalFilesDir` on Android:
  `/sdcard/Android/data/io.github.itsendymion.skieseternal/files/`, reachable by adb and
  USB file transfer (not by the device's own file manager since Android 11). The
  launcher finds the first disc image and `font_western.bin` there. Opening `content://`
  addresses (a file descriptor from the ContentResolver, read as `/proc/self/fd/N`) is
  still to do.

## The launcher on a handheld

- **aurora turns SDL's touch-to-mouse events off and passes ImGui only mouse and
  keyboard events**, so a tap on the launcher reached nothing: the launcher showed, found
  the disc, and could not be started. The first fix polled the fingers once a frame;
  adb's `input tap` (down and up within a frame) was then still missed, while a 150 ms
  press worked. The launcher now collects finger events with `SDL_AddEventWatch` (under
  a lock: Android sends them from its UI thread), clicks where a finger lifts, and
  scrolls when it has travelled more than about 10 points.
- **Scrolling by mouse-wheel notches doesn't feel like a touch screen.** The first touch
  scroll turned the finger's travel into wheel notches: it lost the travel before the
  10-point threshold, stopped dead when the finger lifted, and the 12-point scrollbar
  couldn't be grabbed at all (Endymion: "doesn't scroll very far", wants to drag the
  scrollbar). It now sets the scrolled window's position one to one from where the
  finger went down (`ImGui::SetScrollY` on the window `FindHoveredWindowEx` finds, or
  its nearest scrollable parent), glides after a flick (the last 0.1 s of motion,
  decaying with a 0.325 s time constant, as phones do), and treats a finger on or just
  left of a scrollbar as a mouse held on the bar's centre line, with
  `ConfigScrollbarScrollByPage` off so the grab jumps to the finger. Checked headless
  (ImGui 1.91.9b, synthetic finger events): a 400-point drag scrolls 400, a 3,600
  points/s flick glides about 900 more, a bar drag of half its height scrolls half the
  list.
- **A layout in pixels is half size on a 7-inch 1080p screen.** The launcher was laid
  out for a 1280x720 window, so on the Odin its 17-pixel body text was about 1.4 mm tall
  (Endymion's photo: "hard to read the text"). Every length in launcher_ui.cpp now goes
  through a UI scale: the layout grown to fill the window, capped by what the system
  asks for on top of the pixel density. SDL's display scale is the product of the two:
  2 on a Retina Mac with pixel density 2 (so 1, unchanged), 2.31 on the Odin with
  pixel density 1. Fonts are rasterized at the pixel density.
- **An Android window leaves the status and navigation bars showing.** The launcher
  logged a 1920x970 window and came out at 1.35x rather than 1.5x. The game now starts
  full screen there (aurora's `startFullscreen`, SDL's immersive mode).

## Textures

- **A shimmer is the game's until Dolphin says otherwise.** With the HD pack on the
  Odin, Soltis's walls glinted with fine coloured specks, and I put it down to the pack
  having no mipmaps (it showed on the Mac too) and built mip chains for it. Endymion
  asked to see it first, wondering if it was the walls' own effect. It was: the same
  save at the same spot in Dolphin (no pack), the port without the pack, and the port
  with the pack with and without mips all show the glints changing frame to frame by the
  same amount, and the back-wall crops with and without mips are byte-identical. The
  mips only change the pack's own fine patterns (pillars, slanted panels, side walls),
  which alias a little less. Before naming a cause for a visual, capture Dolphin at the
  same spot ([compare with Dolphin](../lessons-learned.md) is the standing rule); "it
  shows on the Mac too" only rules out the platform.

## Frame rate

- **A feature that renders while the game waits must yield to the game's clock.** On
  the Odin, Endymion played with `--fps 120`, cel shading, bump maps and the HD pack, and
  heard the sound crackle once he left the title. The live capture (2026-11-23, 15:41 to
  15:50) showed the game at 53% speed after loading route 121c: 37.8 s for 600 ticks
  instead of 20.0, about 3.6 pictures a tick, 56.6 pictures a second. The display was at
  120 Hz the whole time and the GPU was 99% busy at its top clock (680 MHz), with each
  picture costing about 17.7 ms. `--fps` makes a tick's pictures while the game waits for
  its next tick, and each waits for the GPU, so four 17.7 ms pictures held every 33 ms
  tick to about 63 ms. The sound is made per tick, so it ran dry too: AudioFlinger
  reported 0 underruns on the port's track the whole time, while the port's own queue
  emptied, paused at 0 queued and resumed (the crackle). Time an Android slowdown
  against the game's ticks (`SKIES_FPS=stats=…` logs seconds per 600 ticks), not
  against the display or the audio service. The fix is `govern_tick`
  (`src/features/graphics/frame_rate.c`): when ticks come late it drops one picture a
  tick until they don't, and tries one more after a while. With it the village settles at
  1 picture a tick and Soltis at 2 or 3, all at full speed (`tools/android/bench.py`).
- **`dlsym(RTLD_DEFAULT, ...)` doesn't reach libandroid.so from an app's library.**
  `ask_android_rate` looked up `ANativeWindow_setFrameRate` that way and logged "could
  not ask Android for 120 pictures a second (needs Android 11)" on Android 13; the panel
  ran at 120 Hz only because the system had it there. It opens `libandroid.so` by name
  now and logs "asked Android for 120 pictures a second". When an NDK call is looked up
  at run time to keep a lower minimum API, `dlopen` the library that exports it.
