# Milestone 2 plan: build the game and reach the title screen

Status: agreed (2026-10-02). Decided with Endymion: native 64-bit (option A);
build-time transforms; macOS, Windows and Android as the required platforms; a
user-supplied IPL font dump; and boot first, then restructure the game code in this
repo (section 9). skiesrebuilt-direct is never modified. Inputs: decomp `decea081`, aurora `d664382`, and the
inventory in `docs/inventory/`. Decomp paths below are relative to
`extern/skiesrebuilt-direct`; aurora paths to `extern/aurora`.

Milestone 1 opens an empty aurora window and measures the gap. Milestone 2 makes the
decomp's own `main` run on PC and macOS and play the boot sequence from the user's disc
up to the title screen.

## 1. Goal and exit criteria

Milestone 2 is done when all of these hold on macOS arm64, Windows x64 and Android
arm64, with Linux x64 building in CI:

1. `skies-eternal --disc <image>` runs the decomp's `main` (`src/matching/main.c`), the
   boot routine `fn_801DC62C` returns 1, and the frame loop runs.
2. The boot sequence plays as it does in Dolphin: the logo model
   (`/title/ts900026.mld`), the warning screen (`/title/warning.mld`), the attract
   script (`ME299A.SCT` or `ME297A.SCT`) in field mode, then the title screen
   (`/title/title0.mld`, `/title/ts900000.mld`).
3. The title menu responds to a gamepad on every platform, and to the keyboard on
   desktop. Touch controls on Android are later work.
4. The attract loop runs for ten minutes in a debug build with AddressSanitizer and
   no fault on desktop, and for ten minutes on an Android device.
5. Sound banks and the title stream load and the game never waits on audio. Output
   is silent. Audible audio is milestone 3.
6. Every function in the binary comes from decomp source, an override or a platform
   shim. Anything not yet provided stops the game with a message that names it.

Not in scope: gameplay after the title, saving to a memory card, audible sound,
widescreen and other enhancements, and release packaging.

The screen sequence comes from the title state table (`the decompiled source:1734-1805`).
Two parts are inferred and need checking at runtime. State 1 sends a first boot to the
attract scripts, and those run in mode 6, the full field engine. So **the first time
the title appears, the field and script engine has already run once**. Section 7
splits the work so the logo and warning screens are a checkpoint of their own.

## 2. Where we start

| Measure | Value | Source |
| --- | --- | --- |
| Game and engine functions with C or asm source | 5,810 of 5,810 (5 in `port/nonmatching/`) | `config/GEAE8P/splits.txt` |
| Game and engine units that compile with host clang | 5,463 of 5,757 | `docs/inventory/HAZARDS.md` |
| Whole-function `asm` units in game and engine scope | 42 | `HAZARDS.md` |
| Units with 64-bit pointer cast warnings | 180 (int to pointer), 303 (pointer to int) | `HAZARDS.md` |
| Platform functions the game calls | 283: aurora implements 145, stubs 14, missing 86 | `docs/inventory/SDK_COVERAGE.md` |
| Initialized retail data the game references | 3,613 symbols, 139,004 bytes | `HAZARDS.md` |
| Zero-initialized data the game references | 1,218 symbols, 94,564 bytes | `HAZARDS.md` |

The decomp side is effectively finished for this purpose. Its only unsourced
game-related functions are two MusyX chorus kernels (`fn_80286680`, `fn_80286818`) and
`fn_80286EE8`, a 0x104-byte render-state helper that 111 units call. Everything else in
this plan is host work.

## 3. Decision: how the game code runs on the host

The decomp's C assumes 32-bit big-endian PowerPC. On a 64-bit little-endian host,
pointers are 8 bytes and disc data is byte-reversed. The decision record index lists
this as the question to settle before milestone 2 compiles game units. Three ways to
handle it:

| | A. Native LP64 | B. Guest memory | C. Static recompilation |
| --- | --- | --- | --- |
| How | Compile the decomp C natively. Fix pointer width and byte order where the code touches disc data, through overrides, transforms and shims. | Compile the decomp C so pointers stay 32-bit and memory stays big-endian, for example through wasm32 and wasm2c or a custom LLVM pass, and translate at every SDK call. | Translate the retail DOL's machine code to host code, as XenonRecomp and N64Recomp do. |
| Fixes pointer width | per unit | everywhere at once | everywhere at once |
| Fixes byte order | per format and access | everywhere at once | everywhere at once |
| First pixel needs | the boot path's fixes | a working compiler pipeline and a translation layer for about 280 SDK calls | a recompiler for Gekko, including paired singles |
| Debugging | native: the debugger shows game structs | the debugger shows guest addresses | machine-code level |
| Fits the project | yes | yes | no, because it doesn't use the decomp |

**Decided: A, native LP64** (Endymion, 2026-10-02). The reasons:

- **Precedent on the same stack.** Dusklight (github.com/TwilitRealm/dusklight) ports
  the Twilight Princess decomp natively on aurora. It reads big-endian data through
  `be16`/`be32` helpers at the point of use (`include/helpers/endian.h`), marks host
  changes `#if TARGET_PC`, and supplies its own `OSThread`, `OSReport` and DSP
  replacement (`src/dusk/`).
- **Aurora is built for A.** It takes host pointers everywhere, and it reads GX data
  as big-endian: vertex arrays (`le=false`, `lib/gx/command_processor.cpp:593-611`),
  display lists (`lib/dolphin/gx/GXDispList.cpp:49-63`) and textures
  (`lib/gfx/texture_convert.cpp:326-432`). **The largest disc payloads, the GX data,
  therefore stay big-endian and untouched.** Only the headers and tables the CPU
  reads need swapping.
- **Truncated pointers fail fast on macOS.** A 64-bit macOS process reserves the low
  4 GB as `__PAGEZERO`, so a pointer that went through a `u32` faults on its first
  use. Aurora reserves the same range for Windows debug builds
  (`lib/dolphin/os/OSMemory.cpp:37-90`).
- **Debuggability decides how fast the rest of the game gets ported.** Under A,
  lldb and Visual Studio show game structures directly.

What A costs, measured or bounded:

- In-place relocation of disc data appears in about 25 units, through `+= (u32)base`
  or `(T*)((u32)p + base)`. Disc structs mix `u32` and real pointer fields: for
  example `Record` in `src/matching/fn_801DAEB8.c:23-32`, the MLD finalizer that every
  title model passes through.
- The game's heap code truncates pointers. `fn_80005968` writes a cell header as
  `s32` words at +0/+4/+8, while the cell struct in `fn_80005B9C` has real pointers.
- Big-endian reads of CPU-side disc data are the unmeasured cost. They are bounded by
  the formats the game loads; section 5.3 sets up the swap points.

Option B stays the fallback. Phase 2 (section 7) ends with a checkpoint that counts
the overrides the title path needed. If the count projects past roughly a fifth of the
5,757 units for the whole game, reopen this decision before Phase 3.

Record as `0003-native-lp64-execution-model.md`.

## 4. How the binary is put together

```
+---------------------------------------------------------------+
| decomp units (read-only), compiled per config/units.json      |
|   -> build-time transforms (mechanical, counted)  build/xform |
|   -> or replaced whole by overrides/<unit>.c (hand-written)   |
+---------------------------------------------------------------+
| bridge: fn_XXXXXXXX -> SDK name wrappers and adapters        |  src/bridge
+---------------------------------------------------------------+
| platform: what aurora lacks (OS, VI, interrupts, audio HW)   |  src/platform
+---------------------------------------------------------------+
| retail data loader: fills data symbols from the disc's DOL   |  src/platform/data
+---------------------------------------------------------------+
| aurora (GX, OS arena/heap/time, DVD, PAD, CARD, AR)          |  extern/aurora
+---------------------------------------------------------------+
```

**Units.** `config/units.json` lists every game, engine and MusyX unit with one of four
treatments: `decomp`, `decomp+transform`, `override` or `excluded`. It is generated
from `splits.txt` and then curated. `excluded` is for SDK units that aurora or the
bridge replaces. `port/nonmatching/` sources count as decomp.

**Transforms.** These are deterministic text rewrites applied to decomp sources and
written under `build/`. Each rule declares how many units it expects to touch, and the
build fails when the count changes. That keeps a pin bump from silently changing
anything. They cover what is mechanical and too widespread for hand overrides:

| Rule | Units | Rewrite |
| --- | ---: | --- |
| CodeWarrior `__declspec(section ...)` | 152 failing | a `-D__declspec(x)=` define may be enough; this has not been tested yet |
| `GXWGFifo : 0xCC008000` direct FIFO writes | 81 | `GXWGFifo.f32 = v` becomes `GXParam1f32(v)` and likewise for each width; aurora's command processor parses the same big-endian stream (`include/dolphin/gx/GXVert.h:128-135`) |
| `__OSBusClock : 0x800000F8` and raw bus-clock reads | 2 + 8 | a host global set to 162,000,000 |
| plain `long` (32 bits on GameCube and Windows, 64 on macOS, Linux and Android) | 232 | `int` |
| game `main` | 1 | renamed so the host entry point can call it |

Agreed 2026-10-02. Record as `0004-build-time-transforms.md`.
The decomp stays unmodified, and the rule set is small and reviewable.

**Overrides.** An override is a hand-written host version of one unit, at
`overrides/<unit>.c`. Its header comment cites the porting rules or behavior-note entry
it follows and records the decomp unit's hash at the time of writing. A pin bump that
changes an overridden unit fails the build until someone reviews the change.

**Bridge.** Game code calls the SDK by address name (`fn_8024DA00` is `GXSetArray`).
The bridge is generated from `docs/inventory/platform_calls.json` and holds one thin
wrapper per call, plus hand-written adapters where aurora differs from the SDK:

- **Opaque SDK objects become handles.** The game embeds SDK structs at GameCube size.
  For example, `fn_8029D0F4.c:6` declares `GXTexObj` as `u32 words[8]`, and
  `fn_802159E0.c:18` keeps a 0x3C-byte `DVDFileInfo`. Aurora's versions are larger:
  GXTexObj is 64 bytes against 32, GXTlutObj 40 against 12, DVDFileInfo 0x58 against
  0x3C, and OSAlarm 0x38 against 0x28 (`include/dolphin/gx/GXStruct.h:64-78`,
  `dvd.h:85-107`, `OSAlarm.h:149-157`). The adapter keeps aurora's object in a side
  table and stores a handle in the game's storage. It mirrors back only the fields the
  game reads, such as the file length and command state. Aurora also takes
  `fileInfo->cb.userData` for itself (`lib/dolphin/dvd/dvd.cpp:1087`), which the
  handle scheme avoids.
- **`GXSetArray` needs a size.** On PC it takes `(attr, data, size, stride, le)`
  (`include/dolphin/gx/GXGeometry.h:35-41`). The SDK form has no size. The adapter
  passes the bytes left in the heap block that contains `data`, which the heap
  override (5.4) can report.
- **Signatures that differ.** `CARDInit` takes `(game, maker)` on PC, so the adapter
  passes `"GEAE"` and `"8P"`. `GXBeginDisplayList` buffers are sized for GameCube
  while aurora's lists are bigger and drop data on overflow (`lib/gx/fifo.hpp:49-52`),
  so the adapter allocates its own buffers.

**Prelude.** One force-included header provides the CodeWarrior intrinsics
(`__cntlzw`, `__rlwinm`, `__rlwimi`, `__fabs`, `__frsqrte`, `__stwbrx`, `__abs`,
`__memcpy`) as inline host code. `__builtin_va_info` cannot be emulated, so its six
game units, all `vsprintf` wrappers (for example `fn_801DBA70`, `fn_801E3010`), get
overrides that use `<stdarg.h>`.

## 5. Platform layer by area

### 5.1 Graphics

Aurora implements 145 of the GX and SDK calls and reads retail big-endian GX data
as-is. The remaining work:

- **Frame boundary.** The game owns its loop. `fn_801DC420` paces each frame:
  `GXCopyDisp`, a loader pump until the retrace count advances, `VISetNextFrameBuffer`,
  `VIFlush`, then `VIWaitForRetrace`. Aurora has no VI retrace functions at all
  (`include/dolphin/vi.h:17-32`). `VIWaitForRetrace` becomes the frame boundary: it
  calls `aurora_end_frame`, handles `aurora_update` events, holds the game to 60 Hz,
  and calls `aurora_begin_frame`. The retrace count advances at that boundary. The
  post-retrace callback (`fn_801DC3AC`, which samples the reset button) runs there
  once per frame. While the window is minimized or paused, the boundary waits instead
  of dropping frames. XFB copies and display copies stay no-ops: aurora presents its
  EFB, and `GXCopyDisp` is already a no-op (`lib/dolphin/gx/GXFrameBuffer.cpp:154-206`).
- **Missing GX calls** (`SDK_COVERAGE.md`):
  - Draw-sync tokens are returned at once, since aurora drains the FIFO.
  - FIFO limit and query calls, `GXResetWriteGatherPipe` and `GXAbortFrame` become
    no-ops.
  - Texture regions and the TLUT region callback need small adapters.
  - The GP metric calls return zero.
  - `GXPeekARGB` returns a constant and logs until something needs it.
  - `TEXGet`, `TEXReleasePalette`, `DSAddCacheNode` and `DSGetCacheObj` are pure SDK
    data-structure code, so they compile from the decomp's own SDK source, as
    `rand` and `qsort` already do.
- **Asm-owned render boundaries.** The title path needs C versions of the sprite
  emitters (`fn_801D538C`, `fn_801D56C8`, `fn_801D5A50`, `fn_801D5DD8`), the frame
  tables (`fn_801D61F4`, `fn_801D6398`), the sprite draw `fn_80005D98`, the fade quads
  `fn_801CB8E0`, `fn_801D65B4`, and the point transforms `fn_802A5A58` to `fn_802A5F2C`.
  Each has a C reference and caller contract in porting rules ("Assembly-owned
  replacement boundaries"). The GQR fast casts in them become saturating C
  conversions. Keep the retail quirks that note lists, such as `fn_802A5F2C`'s normal
  accumulation.
- **`fn_80286EE8` has no source.** It is the render-state step that 111 units call
  between a matrix push and `fn_8028B498`. Model drawing on the title path will reach
  it. Recovering it is decomp work: ask for it upstream early, or write host C from
  the retail disassembly on the owner's machine.
- **Risks to check on the first model:**
  - Aurora ignores raw CP array-base writes inside display lists
    (`lib/gx/regs.cpp:679-680`).
  - Aurora cannot resolve a texture loaded by physical address from a display list
    (`regs.cpp:476-500`).
  - The engine binds textures through `GXInitTexObj` and `GXLoadTexObj`
    (`fn_8029D0F4`), which is the supported path. Whether MLD `NGDL` lists carry their
    own CP or BP loads needs checking on `ts900026.mld`.

### 5.2 Input

- `fn_801D6E58` is the game's pad boundary. It is asm-owned, so it becomes an
  override written from its C reference, reading aurora's `PADRead`. The contract to
  keep is in porting rules:
  - four 0x1C-byte records;
  - held, pressed and released masks;
  - START and Z swapped on pad 0;
  - stick scaling `s8sat(128 * v / 56)` with Y inverted;
  - rumble as a duty cycle.
- `fn_801D74FC`'s pad aliasing then works unchanged.
- Aurora leaves the keyboard unbound by default (`lib/dolphin/pad/pad.cpp:202-228`), so
  the platform installs a default keyboard map.
- The reset button (`OSGetResetButtonState`) and the START+B+X combo map to a hotkey.

### 5.3 File I/O

- **Disc.** Call `aurora_dvd_open` with the image from `--disc`, or from a config file,
  before boot. Path lookup is case-insensitive (`lib/dolphin/dvd/dvd.cpp:992-1041`).
- **Callback timing is the main contract.** Aurora runs DVD callbacks on its worker
  thread (`dvd.cpp:494-546`). CARD and ARQ callbacks run inside the call
  (`lib/dolphin/card.cpp:864-901`, `lib/dolphin/AR.cpp:85-109`). Retail callers rely
  on completion arriving later. The font loader writes state 1 after it submits its
  read, and the callback writes state 2 (porting rules, "Deferred file completion").
  An early callback leaves it stuck.

  The platform therefore keeps a **pending-interrupt queue**. Every DVD, CARD, ARQ,
  alarm and audio callback is queued and runs on the game thread under the interrupt
  lock, at three kinds of point:
  - when `OSRestoreInterrupts` or `OSEnableInterrupts` re-enables interrupts;
  - inside polling calls such as `DVDGetCommandBlockStatus`;
  - at the frame boundary.

  Real hardware may deliver an interrupt at any instruction while interrupts are
  enabled. These points are a subset of that, so they never deliver a callback where
  retail could not. The busy-wait in `fn_801A47D8` makes progress because the loader
  call it spins on polls the DVD status.
- **Byte order of disc data.** Add host swap points at the game's load boundary, not
  at each reader:
  - the whole-file loader `fn_801CC3C4`;
  - the AKLZ decompressor `fn_801C6714`;
  - the MLD finalizer `fn_801DAEB8`;
  - the character loader `fn_8006C124`.

  Each disc format gets one override that swaps its CPU-read headers and tables in
  place and relocates offsets into host pointers. Where a 4-byte slot cannot hold a
  host pointer, the override writes into a host-side table instead. GX payloads stay
  big-endian. The first formats are those the title path loads: AKLZ, MLD (`NGDL`
  and `NGDG` display lists), the font file `FontData.US` (0x13020 bytes,
  `fn_801E36A0`), SCT scripts, and the MusyX `.mlt`, `.samp` and `.p16` files.
- **The console font is not on the disc.** Boot loads the IPL ROM font
  (`fn_801E3718` calls `OSLoadFont`), and the glyph drawer `fn_801E203C` calls
  `OSGetFontTexel`. Aurora defines neither. The platform implements both and reads a
  user-supplied IPL font dump in the format Dolphin uses (agreed). Generating a substitute from
  a free font is a later option. Without either, boot stops with a clear message.
- **Memory card.** Milestone 2 needs only the probe and mount at boot to succeed or
  report "no card". Aurora backs cards with a GCI folder (`card.cpp:43-71`).

### 5.4 OS, memory and timing

Aurora provides only `OSInit`, arena, heap, time, cache and address
(`cmake/aurora_os.cmake`). The platform adds the rest:

- **Memory.** `AuroraConfig.mem1Size` and `mem2Size` default to 0, which leaves no
  arena (`lib/dolphin/os/OSMemory.cpp:29-34`), so set both explicitly. Host structs
  with pointers are larger than retail ones, so MEM1 should be bigger than 24 MB
  (start at 64 MB) and ARAM 16 MB. `OSGetPhysicalMemSize` and
  `OSGetConsoleSimulatedMemSize` still report 24 MB, so `lbl_803475AC` stays 0.
- **Boot.** `fn_801DC62C` is asm and is replaced by an override written from its C
  reference (`the decompiled source:1399`). porting rules ("fn_801DC62C") lists what to
  keep: the five heap handles, the five fixed buffers, the 24 MB flag, and the order of
  subsystem inits after GX setup. The host version scales the heap sizes and drops the
  XFB and FIFO carving.
- **Game heap.** `fn_800059D4`, `fn_80005968`, `fn_80005A44`, `fn_80005B50`,
  `fn_80005B9C` and the free path get one override. It keeps the heap indices, zeroed
  allocation, 32-byte alignment and the volatile current-heap index (porting rules,
  "Volatile current heap index"). It adds a "block extent" query for the `GXSetArray`
  adapter and red zones for debug builds.
- **Interrupts.** `OSDisableInterrupts` and `OSRestoreInterrupts` (7 caller units) take
  a recursive host lock and return the previous level. Restoring the level drains the
  pending-interrupt queue (5.3).
- **Alarms.** `OSCreateAlarm`, `OSSetPeriodicAlarm` and `OSCancelAlarm` run off the
  same queue against `OSGetTime`. The game's only alarm is the one-second play-time
  counter `fn_80228948` (`the decompiled source:933`). Aurora's 40.5 MHz tick equals the
  GameCube's bus clock / 4 (`include/dolphin/os.h:99-102`), so tick arithmetic carries
  over unchanged.
- **Reporting and halting.** `OSReport`, `OSPanic` and `OSFatal` are compiled out in
  aurora (`lib/dolphin/os/OSReport.cpp:11-43`); the platform routes them to aurora's
  log. `OSResetSystem` ends the session. A real soft reset depends on `fn_801DBBF0`
  zeroing static ranges by retail address and on `fn_8022A7F4` and `fn_8022A824`
  keeping a cache directory at raw address 0x80800000. Both need overrides, and both
  can wait for milestone 3, with reset meaning restart until then.
- **Smaller items.** `OSGetSoundMode` and `OSSetSoundMode` read and write the config.
  `PPCSync` and the cache operations are no-ops. The game creates no OS threads.
- **Retail undefined behaviour.** Compile game units with
  `-ftrivial-auto-var-init=zero`. That gives every unassigned local in porting rules
  ("Retail bugs the port must handle") a defined value without touching source.
  Null-page reads, such as `fn_800D6C04` reading through address 4, still need
  overrides when the title path reaches them.

### 5.5 Audio

**Recommendation: compile MusyX from the decomp and replace only the hardware under
it.** 351 of the 354 MusyX functions are decomp source, built against the vendored
headers in `third_party/musyx-154`. The hardware boundary MusyX needs:

- **AI DMA:** four 0x280-byte buffers at 32 kHz, with a callback each time one is
  consumed.
- **DSP task:** MusyX starts a task with its own microcode (`lbl_802FE3A0`) and sends
  command lists by mailbox (`fn_8028541C`). The host never runs that microcode. A host
  "DSP" executes the command lists that `salBuildCommandList`, itself decomp C,
  produces.
- **ARAM** through aurora's emulated AR and ARQ.

Dusklight does the same for JAudio with its own DSP replacement (`src/dusk/audio/`). The
alternative is AxioDL's amuse, a MusyX-compatible engine. It would replace the game's
audio behaviour rather than run it, so it is not recommended.

For milestone 2, the host DSP acknowledges each command list and outputs silence. AI
callbacks are queued at the hardware rate, about 3.3 per 60 Hz frame. That keeps bank
loads, streams and sequence timing moving. The game loads two sound banks in mode 2
with a blocking call (`fn_80219378`) before the first logo, so this silent path is a
Phase 3 prerequisite. The real mixer is milestone 3: ADPCM decode, resampling, volume,
aux buses and SDL output. So are the asm reverb and crosstalk kernels (`fn_80285FD8`,
`fn_80285E48`), and the two unsourced chorus kernels (`fn_80286680`, `fn_80286818`),
which have no C reference yet. The port-only `fn_80218678` and `fn_80217830` come from
`port/nonmatching/`.

## 6. Build system and retail data

**Compilers and flags.** Use clang for game units on every platform, including
clang-cl on Windows. MSVC is not an option for the decomp C. Each unit is its own
translation unit, compiled with:

- `-std=gnu99 -fsigned-char -fno-strict-aliasing -fwrapv -fno-builtin`
- `-ftrivial-auto-var-init=zero`
- the prelude header

Warnings are off except the pointer-cast and implicit-declaration families, which
`tools/inventory` already tracks.

**Floating point.** Set `-ffp-contract` explicitly. Leaving it to each platform's
default fuses differently on arm64 and x86-64, which porting rules flags for several
units, among them the grid helpers.

**CMake.**

- `cmake/SkiesGame.cmake` reads `config/units.json`, applies transforms and swaps in
  overrides.
- Presets: `macos-debug` and `macos-release` (arm64), `windows-x64-debug` and
  `windows-x64-release` (clang-cl, Ninja), `android-arm64-debug` and
  `android-arm64-release` (NDK clang), `linux-x64-debug`, and an `asan` variant.
- GitHub Actions builds all four platforms, runs `tests/`, and checks that
  `docs/inventory/` matches a fresh `inventory` run. CI has no disc. Boot checks run
  on the owner's machine through `--frames N --screenshot <dir>`.

**Android.** Aurora supports Android, and Dusklight ships on it. The port needs its
own packaging and a few platform pieces:

- **Toolchain.** Aurora's Android build requires the vendored SDL provider
  (`cmake/AuroraSDL3Provider.cmake:164-166`). Dawn has a prebuilt `android-aarch64`
  package (`cmake/AuroraDawnProvider.cmake:83-90`). nod has no Android prebuilt
  (`cmake/AuroraNodProvider.cmake:16`), so the build needs Rust with the
  `aarch64-linux-android` target to compile it.
- **Packaging.** A Gradle project under `platforms/android/` wraps SDL's activity and
  aurora's Java sources (`extern/aurora/platforms/android/java`) and loads the game as
  a shared library. Only arm64 is built.
- **Disc and font files.** The user picks the disc image and font dump with Android's
  document picker. The app keeps read access to them and passes them to
  `aurora_dvd_open` and the font loader. Whether aurora's `SDL_IOFromFile` accepts a
  `content://` URI or needs a copy into app storage is the first thing to check.
- **Lifecycle.** Pause and resume reach the game through aurora's `AURORA_PAUSED` and
  `AURORA_UNPAUSED` events. The frame boundary (5.1) already waits while paused.
- **Graphics.** Dawn runs on Vulkan 1.1 there. Dusklight treats OpenGL ES as
  best-effort, and so should we.
- **Char signedness.** `char` is unsigned on Android arm64 by default, which
  `-fsigned-char` already covers.

**Unimplemented functions trap.** A link step lists the undefined symbols and generates
stubs that log the symbol name and stop. The binary therefore links from Phase 1 on,
and the stub count is the progress measure. A generated `docs/inventory/BOOT.md`
records the units built from decomp, transformed or overridden, the stub count, and
data-layout coverage.

**Prototype consistency.** Caller and callee prototypes sometimes disagree
(porting rules, "ABI and data assumptions"). Where they differ only in the
interleaving of int and float arguments, arm64 and SysV x86-64 still agree. Windows x64
assigns argument registers by position, so those calls break there. A checker compares
every call-site declaration with the defining unit through the clang AST, lists the
mismatches in the inventory, and transforms or overrides fix them. 30 units still use
unprototyped `extern f();` declarations, which promote `float` arguments to `double`.
The checker covers those too.

**Retail data is loaded at startup, not at build time.** The 3,613 initialized symbols
come from the user's DOL. Aurora exposes it through `DVDGetDOLLocation`
(`lib/dolphin/dvd/dvd.cpp:719`). The loader works like this:

1. The build generates a manifest from decomp source and config only. Each data symbol
   gets a host definition of its declared C type, plus a layout program: copy bytes,
   swap 2, 4 or 8, or a pointer field.
2. Layouts come from, in order:
   1. the C type the referencing units declare, read from the clang AST;
   2. the `data:` annotation in `symbols.txt`;
   3. `config/data_layouts.json` for symbols whose declarations conflict or are
      untyped, each entry citing its evidence.
3. At startup the loader slices each symbol from the DOL by its `symbols.txt` extent
   and swaps scalars by type. It resolves pointer fields by looking up the retail
   address in `symbols.txt` and writing the host address of that symbol plus the
   offset, function pointers included.
4. A value in a `u32` field that looks like an address stays a retail address. The
   game faults on its first use, which points straight at the unit that needs an
   override.

The repository then never contains retail bytes, CI builds the full binary without a
disc, and one build works with any user's copy. The 1,218 zero-initialized symbols
are plain host definitions from the same manifest. The 293 retail `jumptable_`
symbols are compiler output and are not loaded. Record as
`0005-runtime-retail-data.md`.

## 7. Order of work

Each phase ends with a checkpoint that can be seen and tested.

**Phase 0: decide and scaffold.**
- Agree on decisions 0003 (execution model), 0004 (transforms), 0005 (runtime retail
  data) and 0006 (MusyX with a host DSP).
- Add `config/units.json`, `cmake/SkiesGame.cmake`, the Windows, Android and Linux presets,
  and CI.
- Checkpoint: every non-asm unit compiles on all four platforms in CI. That means
  5,463 today, plus the 152 declspec and 81 FIFO units through transforms.

**Phase 1: link.**
- Generate the bridge, the prelude, data-symbol definitions and trap stubs.
- Override the six varargs units.
- Checkpoint: `skies-eternal` links on all four platforms, and the Android APK
  installs and starts. Without a disc it exits
  with a clear message. `BOOT.md` lists the stubs.

**Phase 2: runtime spine.**
- Build the retail data loader.
- Write overrides for the heap and for boot (`fn_801DC62C`).
- Add the VI frame boundary, the interrupt lock and pending-interrupt queue, `OSReport`
  and `OSFatal`, the DVD and SDK-object handle adapters, and silent MusyX hardware
  with a stub DSP.
- Checkpoint: boot returns 1, and the frame loop runs 600 frames drawing the black
  fade quad, clean under ASan.
- **Execution-model review:** count the overrides so far and project the total. This
  is the point to switch to option B if A is going badly.

**Phase 3: first screens.**
- Font: the IPL font plus `FontData.US`.
- The AKLZ loader, MLD relocation and swapping, and texture registration
  (`fn_80227810`).
- The sprite and fade asm units, and the glyph drawer `fn_801E203C` (FIFO transform
  plus `OSGetFontTexel`).
- The mode-2 sound-bank loads.
- The pad override.
- Checkpoint: the logo and warning screens render and time out as in Dolphin, with a
  side-by-side screenshot.

**Phase 4: attract and title.**
- Get the field engine through `ME299A.SCT` and `ME297A.SCT`: maps, models, camera
  and script, which takes the asm transform units, effect paths and more formats.
- Then the title state `fn_80229E54`: `title0.mld`, `ts900000.mld`, the `.mlt` bank
  and the `m02s.p16` stream through the silent path.
- A development-only option can set the "attract already ran" flag `lbl_8034782C` to
  bring the title up early while the attract work continues. It must be off by
  default and never ship on.
- Checkpoint: the title screen renders and its menu responds.

**Phase 5: hold the line.**
- Run the ten-minute attract soak under ASan on macOS and Windows, and on an
  Android device.
- Fix the stubs the soak reaches.
- Update `README.md` and `AGENTS.md`, and commit the inventory.
- Checkpoint: the exit criteria in section 1.

Phases 0 and 1 need no disc and can run in cloud sessions. Phases 2 to 5 need the
owner's machine, or a disc image the session can read (see `AGENTS.md`).

## 8. Risks and open questions

| Risk | Effect | Mitigation |
| --- | --- | --- |
| Override volume under option A grows too large | slow progress through the rest of the game | review at the end of Phase 2; option B as the fallback |
| The attract scripts require much of the field engine | the title checkpoint is large | logo and warning checkpoint first; development-only shortcut to the title |
| IPL font availability | boot cannot draw text without it | user-supplied dump first; generated substitute later |
| Aurora display-list limits (CP array base, textures by address) | missing geometry or textures in MLD models | check on the first model; a host pre-pass on the list, or a fix upstream in aurora |
| Size growth of host structs overflows fixed buffers sized by constants | memory corruption | ASan and heap red zones in debug; overrides at the sites found |
| Windows x64 argument passing with mismatched prototypes | wrong arguments only on Windows | prototype checker (section 6) |
| Floating-point fusing differs between arm64 and x86-64 | small divergences between platforms | fixed `-ffp-contract`; compare traces |
| Aurora missing pieces (VI, OS, audio) | host code we own | keep it in `src/platform` and offer generic parts upstream |
| Callback timing races | intermittent hangs | everything through the pending-interrupt queue, never inline |
| Android file access and the nod build | the disc can't be opened, or the build needs Rust | check `content://` access early; Rust in the Android CI image |
| Android memory and GPU limits | low-end devices fail | 64 MB MEM1 is small for a phone; target Vulkan 1.1 devices and treat GLES as best-effort |

Answered questions (2026-10-02):

1. Native LP64 (option A): yes, with the Phase 2 review as the exit.
2. Mechanical build-time transforms alongside hand overrides: yes.
3. Required platforms: macOS, Windows and Android; Linux builds in CI only.
4. User-supplied IPL font dump for milestone 2: yes.
5. When the port takes over the game code: boot first, then restructure (section 9).

## 9. After milestone 2: owning the game code

The decomp's shape is a matching artifact. Every function is its own file named by
address, and each file declares its own partial structs. Milestone 2 compiles it
unchanged because the running game is the only practical check that later changes
preserve behaviour. Once the title boots:

1. **Import once.** Copy the game and engine sources from the pinned decomp commit into
   this repo, with their overrides and transforms applied, as the port's own code.
   The submodule stays as the reference. skiesrebuilt-direct is never modified.
2. **Restructure module by module.** Merge function files into subsystem modules with
   shared headers, real names and single struct definitions, using decompiled source
   and porting rules as the specification.
3. **Check every step against the running game.** Compare boot-to-title screenshots and
   the frame traces of key state from milestone 2 before and after each module moves.
4. **Re-architect at the GameCube seams.** Asset loading, rendering, audio, input and
   saves were already behind the port's own layers in milestone 2. These are where new
   designs land first, for example assets parsed into native structures instead of
   patched in place.

Record as `0007-own-the-game-code-after-boot.md`. Milestone 3 plans the import and its
tooling.
