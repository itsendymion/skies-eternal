# Architecture plan: from decomp-shaped units to modules

Status: **accepted** (Endymion, 2026-11-14), recorded as
[decision 0021](decisions/0021-restructure-into-modules.md). He chose the import all at
once, starting now alongside the playthrough. Progress is tracked at the end of this file.

This plan carries out [decision 0007](decisions/0007-own-the-game-code-after-boot.md)
("boot first, then make the game code the port's own"), which was accepted on
2026-10-02 and deferred through milestones 3 and 4. It maps the code into modules,
shows where the existing add-ons go, proposes an order that keeps the game playable and
comparable with Dolphin after every step, and lists the risks.

## The short version

- **Import the decomp once.** Copy every unit the port builds into this repository
  exactly as the build compiles it today (transforms applied, override where there is
  one), proven by compiling to identical code. The transform pipeline retires; the
  decomp stays as the pinned, read-only reference.
- **Consolidate module by module**, bottom-up: merge the one-function files into
  source files that follow the original game's own files, give each module one header
  with one definition of each struct and one prototype per function, and give
  functions real names where the port has worked out what they do.
- **Every step is checked two ways:** a move that should change nothing must compile to
  the same per-function code (checkable in a cloud session, no disc), and a fixed set
  of recorded replays must produce the same random-number trace and the same captured
  frames on the Mac.
- **Add-ons move behind three small seams**: an options table, named hooks, and a typed
  game-state interface. Those seams are also the first stones of the modding platform.
- **Which features should wait.** Flag-gated add-ons (bloom, logo, cheats, texture
  packs) can keep landing at any time. Widescreen, 120 fps and lip sync should each wait
  for the modules they cut through (listed under [Deep features](#deep-features)).

## Where the code is today

Numbers are from `config/units.json` and the tree at `c2ef42d`.

| What | Count |
| --- | --- |
| Decomp units (one function per file, named by retail address) | 6,930 |
| compiled from the decomp as is | 2,157 |
| compiled through build-time transforms | 1,280 |
| replaced by a hand-written override in `overrides/` | 2,675 (344,000 lines, plus 50 shared headers) |
| excluded (SDK, debugger, C library: aurora or the host replaces them) | 818 |
| Host code in `src/` (`bridge/`, `platform/`, `main/`, `prelude/`) | 23,000 lines in 60 files |
| Distinct retail names (`fn_8…`, `lbl_8…`) the host code refers to | 1,265 |

By region of the retail image: 5,320 game functions (`0x80005600` to `0x80231900`), 436
engine functions (the Ninja-style renderer and maths, `0x80286FEC` to `0x802AC730`) and
349 MusyX functions.

What makes this shape hard to build on:

1. **No shared definitions.** Each decomp unit declares its own partial structs and its
   own prototypes for what it calls. The same actor, task or battle record is described
   hundreds of times, and nothing makes the descriptions agree. Most of the port's bugs
   so far (byte order, pointer width, a prototype with the wrong width) come from two
   units disagreeing.
2. **Names carry no meaning.** `fn_8000A118` is the battle mode state machine; you learn
   that from `docs/functions/`, not the code.
3. **Three ways to build one function** (decomp, transform, override), with five
   generated files keeping them consistent (`units.json`, `transforms.json`,
   `layout_edits.json`, `retail_data.json`, `bridge_generated.c`). A fix means first
   working out which of the three applies.
4. **`src/platform/` mixes five jobs**: the console runtime, the disc format
   converters, the player features, the debug tools and the graphics add-ons.
5. **Add-ons reach the game by address.** Cheats, easy battles, save-anywhere and the
   autopilot read and write `lbl_8…` globals directly, and some overrides call a
   feature by name (`skies_easy_battles_battle_set_up`, `skies_title_logo_bind`). It
   works, but each new feature adds another direct wire.

The pipeline was the right tool while the decomp was still moving. The decomp is now
complete apart from seven audited non-matching functions, which the port already
compiles from `port/nonmatching/`, so there is little left for the pipeline to absorb.

## Target layout

```
src/
  app/        entry point, the options table, the frame loop
  host/       console runtime on the host: OS, interrupts and alarms, VI frame boundary,
              logging, traps, C library, restart
  sdk/        SDK calls forwarded to aurora: GX, DVD, PAD, CARD, DSP, ARAM
              (today's src/bridge plus bridge_generated.c)
  formats/    one file per disc format: reads retail big-endian data into host layout
              (models, textures, scripts, sprites, archives, battle files, fonts, sound
              banks, the save image, the DOL data loader)
  engine/     the game's own engine layer
    memory/   game heaps
    task/     the task scheduler and the actor record
    render/   the Ninja-style renderer and maths (the decomp's "engine" region)
    draw2d/   sprites, windows, quads, fades: everything drawn in 640x480 screen space
    text/     fonts, message text, dialogue boxes
    resource/ file loading, archives, the texture cache, motion sampling
    sound/    the game's sound manager (on top of MusyX)
  musyx/      MusyX, imported as a vendored library and left in its own shape
  game/
    battle/     command wheel, turn logic, cameras, effects, HUD, enemy AI
    field/      on-foot scenes: actors, collision, cameras, placed objects, the script
                interpreter, events
    worldmap/   sailing, discoveries, cloud walls, routes
    shipbattle/ ship combat
    menus/      field menu, shops, title, the memory card screens
    system/     boot, mode switching, game flags and party state
  features/   port additions, each one folder, each behind an option
    graphics/   bloom, cel shading, bump mapping, god rays, texture packs
    logo/       the Eternal title and intro logos
    cheats/     cheats menu, cheat files, easy battles, invincible, sparring
    saves/      save-anywhere (later: save files instead of card slots)
    music/      Dreamcast soundtrack
  devtools/   autopilot, navigation, pad scripts and replays, captures, traces,
              coverage, the converter check, the sound test
tools/        build and analysis tools (as now)
```

Rules for the layering, so that it stays a structure and not just folders:

- `game/` may call `engine/`; `engine/` may call `sdk/` and `host/`; nothing below
  calls upward except through a hook.
- Only `formats/` reads retail byte order. Everything above it sees host values. The
  retail-layout decisions (0008 to 0012, 0016) stay as they are until a module's data
  is fully host-owned; this plan does not reopen them.
- `features/` and `devtools/` never name a retail address. They use the game-state
  interface and the hooks (below).
- The code stays C11. The add-ons that talk to aurora's C++ stay C++.

### Where the game functions go (provisional)

The retail image is in link order, so the original game's source files are contiguous
runs of addresses, and its subsystems are contiguous runs of files. This table is a
first cut from two things the port already has: the 424 functions documented in
`docs/functions/` and the change notes of the 2,675 overrides. The generated, cited map
that replaces it is `config/modules.json` (`tools/port/modules.py`, curated through
`config/module_ranges.json`; `summary` prints the current counts).

| Addresses | Functions | Module (provisional) | Evidence |
| --- | --- | --- | --- |
| `80005600`–`80008530` | 47 | engine: heaps, 2D primitives, motion sampling, texture cache | function docs |
| `80008530`–`80098000` | 1,543 | game/battle, with its effects and cameras | function docs, override notes |
| `80098000`–`80120000` | 890 | game/field and game/worldmap, interleaved; some engine graphics | function docs |
| `80120000`–`80170000` | 855 | game/shipbattle; world map pieces near `8016B000` | function docs |
| `80170000`–`801C6000` | 707 | game/menus (field menu, shops, card screens) | function docs, override notes |
| `801C6000`–`801F0000` | 548 | engine: loading, draw2d, text, effects, system | function docs |
| `801F0000`–`80215000` | 367 | game/field task handlers (placed objects, events): least certain | override notes only |
| `80215000`–`8021A000` | 61 | engine/sound | function docs |
| `8021A000`–`80231900` | 302 | engine/task, windows, system | function docs |
| `802668E0`–`80286EC0` | 349 | musyx | region |
| `80286FEC`–`802AC730` | 436 | engine/render | region |

A notable find while preparing this: the original source file boundaries look
recoverable. The compiler pooled each source file's float constants together, so two
functions that name the same constant label came from the same file. Of the 2,782
constant labels the game functions name, 982 are shared by more than one function, and
half of those are shared by functions less than `0xCE8` bytes (about 3 KB of code)
apart. Shared statics behave the same way. So the map tool can propose files that
match the files Overworks actually wrote, and the port's module files can follow them.

## The three seams for add-ons

These are small, and they are built on the port's own code before any game code moves.

1. **Options table.** `main.c` parses about 45 flags in one long chain. Each feature
   registers its options (name, type, default, help) in a table instead. The command
   line, `docs/flags.md`, a future settings file and a future in-game settings menu all
   read the one table.
2. **Named hooks.** A short list of named points in the game (`frame_begin`,
   `frame_end`, `before_present`, `battle_set_up`, `ship_battle_set_up`,
   `field_menu_can_open`, `title_logo_draw`, `pad_read`, and so on) that features
   subscribe to. The game code calls the hook; it no longer knows which features exist.
3. **Game-state interface.** Typed accessors for what features and tools need: party
   members and their HP, gold, the encounter counters, story flags, the current mode
   and map, the player's position. Today each tool finds these by `lbl_8…` address;
   afterwards one header in `game/system/` owns them.

Where each existing add-on lands:

| Add-on | Today | After |
| --- | --- | --- |
| Bloom, cel shading, bump mapping, god rays | `src/platform/*.cpp`, called from the frame boundary and GX adapters | `features/graphics/`, on `before_present` and the render hooks |
| Texture packs | `texture_pack.cpp` over aurora | `features/graphics/`, option only |
| Eternal title and intro logos | `title_logo.cpp`, `intro_logo.cpp`, called by name from overrides | `features/logo/`, on `title_logo_draw` and the intro hooks |
| Cheats menu, cheat files, easy battles, invincible, sparring | `cheat_menu.cpp`, `cheats.c`, `easy_battles.c`, writing `lbl_8…` | `features/cheats/`, on the game-state interface; cheat files keep accepting retail addresses |
| Save-anywhere | `save_anywhere.c`, reading 45 retail labels | `features/saves/`, on `field_menu_can_open` and the game-state interface |
| Dreamcast music | `dc_music.c` | `features/music/`, on the sound manager's song hooks |
| Autopilot, navigation, sky navigation | `src/bridge/` | `devtools/`, on `pad_read` and the game-state interface |
| Pad record and replay, captures, traces, coverage | `src/bridge/pad.c`, `src/platform/` | `devtools/` |

This is not a plugin system yet. It is the set of interfaces a plugin system would
later expose, kept honest by the port's own features using them first.

## Deep features

Each of these cuts through game code, so it should wait for the modules it touches.

| Feature | Needs first | Why |
| --- | --- | --- |
| Widescreen | engine/render, engine/draw2d, game/menus, the battle HUD | The projection and the edge-pinning of 2D elements (`docs/widescreen.md`) belong in one 2D layer with anchors, not in hundreds of draw calls |
| 120 fps | engine/task, engine/render, the cameras | The task scheduler steps the game once per frame; higher rates need the simulation step separated from drawing, with transforms interpolated between steps |
| Lip sync | engine/text, game/field dialogue and actor animation | The dialogue box has to tell the speaking actor what it is showing |
| Base building, the rest of the story | nothing | Uncovered by playing on, as now; fixes land in whichever shape the module is in |
| Save files, in-game settings | options table, game/menus | The menu code and the options table are where these plug in |
| Modding (new maps, data edits, asset tools) | formats/, named data tables, hooks | Round-trip converters and overridable tables are the mod surface |

### The queue (Endymion, 2026-11-14)

Widescreen, 120 fps and lip sync are queued to start as soon as the modules each one
needs are consolidated, not at the end of the whole restructure. The restructure thread
says so in its update when a feature's modules are done, and that feature's thread
starts then.

| Feature | Starts when these are consolidated | State |
| --- | --- | --- |
| Widescreen | engine/render, engine/draw2d, game/menus (the battle HUD with game/battle) | ready: consolidated on main 2026-11-15 |
| 120 fps | engine/task, engine/render | ready: consolidated on main 2026-11-15 |
| Lip sync | engine/text, game/field (dialogue and actor animation) | ready: consolidated on main 2026-11-15 |

## Order of work

Each step ends with the game playable and the checks passing. Steps 0 and 1 change no
game code.

### Step 0: groundwork (safe alongside milestone 4)

- **Module map.** `tools/port/modules.py` generates `config/modules.json`: for every
  function, its module, its file and its name if it has one. Inputs: address order,
  shared constants and statics (the original file boundaries), the call graph, and
  `docs/functions/`. Hand-curated entries cite their evidence, as
  `platform_symbols.json` entries do. It derives only from decomp source and config, so
  it reproduces without a disc.
- **The same-code check.** `tools/port/samecode.py` hashes every function's optimised
  IR, with inlining off so that merging files does not hide a difference, and compares
  two snapshots by function name. A step declared as a pure move must pass with zero
  differences. (The whole tree takes under a minute.)
- **The replay suite.** One command on the Mac that runs a fixed set of recorded
  sessions under `--fast` with `--trace-rng` and captures, and compares against the
  stored results from the previous commit: boot to title, New Game through the Antonio
  fight, a random battle, a boss, a ship battle, a shop, a save and load, the world
  map. It builds on `tools/run/run.py`, the routes and the soak tooling. Dolphin stays
  the oracle for correctness; this suite only answers "did anything change?".
  Built as `tools/regress/regress.py` ([regress.md](regress.md)).
- **Split the host code** into `app/`, `host/`, `sdk/`, `formats/`, `features/` and
  `devtools/`, and add the options table and the hooks. These are moves of the port's
  own files, checked by the replay suite.

### Step 1: the import (one quiet afternoon)

One commit copies every built unit into the repository as the build compiles it today:
the override where one exists, otherwise the decomp unit with its transforms applied.
Still one function per file, still named by address. (As done, the files went
straight into their modules' folders from the module map, with no holding folder.) The same-code
check must show zero differences, which makes this the safest step in the plan despite
its size.

After it: `overrides/`, `tools/port/xform.py`, `transforms.py`, `units.py`,
`layouts.py`, `units.json`, `transforms.json` and `layout_edits.json` retire.
`linkgen.py`, `bridge.py`, `datalayout.py`, `prototypes.py` and `layoutcheck.py` stay,
pointed at the imported sources. `extern/skiesrebuilt-direct` stays pinned as the
reference for decompiled source and A fix is from then on an ordinary edit
to an ordinary file.

It needs a moment when no other thread has unpushed override work, because every
override file moves.

### Step 2: consolidate, one module at a time

The recipe is the same for every module, and each numbered part is its own commit:

1. Merge the function files into source files following the module map. Pure move:
   same-code check, zero differences.
2. Write the module's header: one definition of each struct, one prototype per
   function. Where two units disagreed, the compiler now says so; each disagreement is
   settled from retail evidence and written down. Mostly pure; any real change is a
   found bug and gets its own commit and its own run.
3. Name what is understood (functions, globals, fields), with the retail address kept
   in a comment above each definition and in `modules.json`, so decompiled source,
   Dolphin symbol names, cheat files and old docs still find it. Nothing is named on a
   guess; an unexplained function keeps its address name.
4. Move the function docs from `docs/functions/` into comments above the code.
5. Run the replay suite, then a soak of that module's part of the game.

Proposed order, lowest layer first and then by what the planned features need:

| # | Module | Functions (approx.) | Unlocks |
| --- | --- | --- | --- |
| 1 | engine/memory, engine/task (scheduler, actors) | 350 | everything; 120 fps groundwork |
| 2 | engine/render | 436 | widescreen projection, 120 fps, graphics add-ons |
| 3 | engine/draw2d, engine/text | 300 | widescreen UI, lip sync |
| 4 | engine/resource with `formats/` | 250 | asset tools, modding |
| 5 | game/menus, game/system | 750 | settings menu, save files, widescreen UI |
| 6 | game/battle | 1,550 | battle speed options, real-time battle experiments |
| 7 | game/field | 900 | lip sync, quick ladders and doors, the town builder |
| 8 | game/worldmap | 350 | world map additions |
| 9 | game/shipbattle | 850 | faster ship combat |
| 10 | engine/sound | 60 | music options |

MusyX is imported in step 1 and then left alone: it is a self-contained library that
works, and nothing planned needs its insides.

Modules 1 to 3 are the ones the playthrough touches least and the deep features need
most, so they go first and widescreen can start after them. The game modules can then
be done in whatever order the playthrough makes convenient.

### Step 3: redesign at the seams

Only after a module is consolidated: separate simulation from drawing (120 fps), the
2D anchor layer (widescreen), named and overridable data tables in place of raw DOL
labels (modding), host-owned layouts replacing guest addresses where a module no longer
shares memory with retail-layout data. Each of these is its own decision record,
because each changes behaviour or data on purpose and so is checked against Dolphin
rather than against the previous commit.

## Rules while this is under way

- **A commit either moves code or changes behaviour, never both.**
- **The decomp is never edited.** After the import it is a reference only. If the pin
  ever moves, a small tool lists the units that changed upstream and where each lives
  in the port, and the changes are carried over by hand.
- **Generated files stay identical on every machine.** `retail_data.json` keeps coming
  from the `units-only` build, which must keep working in cloud sessions. It stays
  keyed by retail address, so renames do not disturb it.
- **No retail data in git**, as now. Imported C code is the same kind of content the
  overrides already are.
- **One thread restructures a module at a time**, in a short announced burst, and
  other threads' fixes to that module wait or land first.

## Risks

| Risk | How the plan handles it |
| --- | --- |
| A restructure silently changes behaviour | Pure moves must compile to identical per-function code; the replay suite compares RNG traces and frames; behaviour changes are separate commits |
| Half the game has never run in the port, so a run cannot vouch for it | The same-code check needs no run. `--trace-coverage` marks which functions have executed; functions that never have get mechanical moves only until the playthrough reaches them |
| Merging files changes how the compiler optimises (inlining across what were separate files), which can expose retail undefined behaviour the port has not yet defined | Compare with inlining off; keep inlining off in a consolidated module until its soak passes; ASan runs as now |
| Units disagree on a prototype or a struct, and unifying them picks the wrong one | The disagreement becomes a compile error instead of a runtime bug; each is settled from retail evidence (porting rules, decompiled source, Dolphin) and recorded |
| Everything is keyed by address: 1,265 retail names in host code, cheat files, the oracle's watches, the function docs, lessons and blog posts | `modules.json` maps address to name both ways; addresses stay in comments; cheat files and watches keep accepting addresses |
| The milestone 4 thread and others edit overrides while files move | Step 0 touches none of them; the import is scheduled for a quiet moment; modules are done in announced bursts |
| Checks that need the Mac and the disc (replays, Dolphin) cannot run in cloud sessions | The same-code check and all configuration checks run in the cloud; replays run on the Mac in their own worktree; CI builds stay Endymion's to start |
| The import bakes in the transforms, so a later mechanical fix cannot be made in one rule | The layout checks (`layoutcheck.py`) keep running on the imported code and still find the whole class; fixes become ordinary edits |
| It is large: about 6,100 functions | The import is one mechanical commit; consolidation is per module and can pause between modules with the game fully working; nothing forces finishing all ten |

## What needs a decision

1. **Import everything at once** (recommended), or keep the pipeline and import module
   by module. All at once is one verifiable commit and retires five generated files;
   module by module keeps two build systems alive for months.
2. **When.** Recommended: step 0 now, alongside the playthrough; the import at the next
   quiet point; engine modules 1 to 3 next; widescreen after them. The alternative is
   to finish the playthrough first, at the cost of every fix until then adding to the
   override pile.
3. **The module names and the order above**, especially whether anything on the
   wishlist should pull a game module earlier.

## Progress

| Step | State |
| --- | --- |
| 0: groundwork | started 2026-11-14. Done: the module map (`tools/port/modules.py`; ranges marked weak in `config/module_ranges.json` are still to settle) and the same-code check (`tools/port/samecode.py`), the replay suite (`tools/regress/regress.py`, [regress.md](regress.md): the opening, a shop, session 35 whole with a boss, two ship battles and four saves, and a random battle with spells). The host code is split by job (`src/app`, `src/host`, `src/sdk`, `src/formats`, `src/features/*`, `src/devtools`): file moves only, with `platform.h` and `pad.c` left whole for now. To do: the options table and hooks, the game-state interface |
| 1: import | done 2026-11-14: 6,115 sources and 89 headers copied into `src/game`, `src/engine` and `src/musyx`, straight into their modules' folders; all 9,000 functions and 146 globals compile to the same code; the retail data layouts are unchanged (three symbols whose sources disagree were pinned in `config/data_layouts.json`). Retired: `overrides/`, the transforms, `units.json`, `transforms.json`, `layout_edits.json`, `irmatch.py`, `layouts.py`, `flow.py`. On the Mac the full build of the import matched main on two replays (35,000 and 18,700 frames: byte-identical RNG traces, 21 pixel-identical captures) and generated byte-identical link stubs. On main as 92c1c9b |
| 2: consolidation | started 2026-11-15 with a pilot: the ten heap functions (0x80005600 to 0x80005CEC) are one source, `src/engine/memory/heap.c`, with their prototypes in `heap.h`; the same-code check reports all 8,710 functions and 175 globals identical. The check now compares the code as the compiler front end emits it, before optimisation, because optimisation passes look across a file and made merged functions differ from their parts in ways that were not changes. `tools/port/consolidate.py` does the mechanical part of a merge. engine/task: the 26 scheduler functions (0x80226060 to 0x80226AE8) are `src/engine/task/task.c`, the same code; the range from 801C5758 that the map had placed there on a weak hint turned out to be route motion (now `game/field`) and the stepped file loaders (now `engine/resource`). engine/text: the 33 text-queue and font functions (0x801E1F3C to 0x801E3718) are `src/engine/text/text.c` with one set of types (`TextStyle`, `TextPen`, `TextRecord`, `FontFile` and its tables) in place of the 30 private copies, checked with `samecode.py --asm` (unoptimised machine code, which does not care what a type is called). The message window (0x8010B258 to 0x8010D4F4, 26 functions) is `src/engine/text/message_window.c`: one `MessageWindow` and one `MessageNode` in place of 30 partial views, its task as `SkiesTask`, the records it queues as `TextRecord` (`src/game/include/text.h`). Still to do: the same unification in heap.c and task.c, three functions after the message window, the two message-window functions that reach the window through offset views (fn_8010B68C, fn_8010B88C), names. engine/render (the Ninja library, 436 functions whose original files held about one function each) is being merged by subject: the matrix stack and vector helpers (0x80291B3C to 0x80292C28, 43 functions) are `src/engine/render/matrix.c` with one `Matrix34` and one declaration of the current matrix (`--asm`; fn_80291F84 differs only in where its local matrix sits and the order its arguments load); the texture cache and its images (0x80297558 to 0x80299040 and 0x802994B0 to 0x8029976C, 47 functions) are `texture.c`, with `TextureName`, `TextureList`, `TextureRecord`, `TextureSlot` and `TextureImage` in place of about sixty partial views (`--asm`; fn_802995CC differs only in how it widens an 8-bit argument). The intersection tests and distances (0x8028BC64 to 0x80290918, 23 functions) are `geometry.c` with one `Vec3`, `Sphere`, `Capsule`, `Line` and `Plane` (`--asm`, no differences; the check now also counts the multiply-adds each function may fuse, so a function that left its `FP_CONTRACT` pragma in a merge would show). The lines, strips and sprite rectangle that menus, the message window and the HUD draw with (0x80289B70 to 0x8028A8C0 and 0x80290ED4 to 0x802911CC, 21 functions) are `primitives.c` (`--asm`, no differences). The curves and scalar maths wrappers (0x80291458 to 0x80291A5C, 11 functions) are `curve.c` (no differences). The 33 drawers of a chunk model's indexed strips, one per vertex layout (0x8029DCD0 to 0x802A0FD4), are `strips_indexed.c` (`--asm`; seven functions differ only in the names of two colour helpers that each had under one name for two record sizes). Their 29 direct counterparts (0x802A2394 to 0x802A58DC) are `strips_direct.c` (no differences). The projection and the loaders that put it and the current matrix into the hardware before a draw (0x80299188 to 0x802993C8 and 0x8029C8A0 to 0x8029CB74, 10 functions) are `view.c`, with the projection's two records as `ProjectionState` and `ClipState`; three more texture functions joined `texture.c` (no differences). The TEV setups, vertex-descriptor setters and the render preset (0x80299BD8 to 0x8029B248 and 0x8029CBD0, 20 functions) are `state.c` (`--asm`; fn_8029AA14 differs only in how it widens two 8-bit arguments). The records these sources share (the texture state, the projection and the frustum) are declared once in `src/game/include/render_state.h`. The renderer's start-up (`fn_802970A0`, which sizes the projection and the 2D screen from the video mode), its per-frame bookkeeping and the render state's setters (0x8029681C to 0x80297504, 24 functions) are `setup.c`; the render state `lbl_803457A8`, which eleven files had each declared a part of, is one `RenderState` in `render_state.h` (no differences). `motion.c` holds the 47 functions that play a motion on an object tree (0x80292C74 to 0x80296680): the tree walks, the dispatch record's set-up and readers, the key finders and interpolators, and the vertex stream that blends a model's vertices as it is drawn, with one `NjObject` node and one key type per channel. `camera.c` holds the five functions that look through a Ninja camera (0x8028B880 to 0x8028BB90), and the box overlap test at 0x8028BBCC joined `geometry.c`. `light.c` holds the 16 light functions (0x80286EE8 to 0x802872C4 and 0x8028B498 to 0x8028B870): two banks of eight lights with the same setters twice, under one `LightBank` record; fn_80286EE8, the first bank's update, had been filed under musyx by its address. `chunk_cpu.c` holds the 22 functions that draw chunk models through a CPU vertex transform (0x802872D4 to 0x80289390 and 0x8028AA60 to 0x8028AD9C): four drawers, their strip walkers, the static tree walk and the cull test; `NjObject` and `NjChunkModel` are in `njobject.h`, the light banks in `render_light.h`. `material.c` holds the 14 functions a model's blend, material and texture chunks call (0x8029CE6C to 0x8029DA24); the texture cache's records moved from `texture.c` to `render_texture.h` for it. `debug_text.c` holds the renderer's text printing (0x80290A60 to 0x80290EA8), and the four sprite rectangle setters at 0x802913D4 to 0x80291428 joined `primitives.c`. `vertex_transform.c` holds the seven CPU vertex transforms (0x802A21C4 and 0x802A5A58 to 0x802A5F2C). `chunk_gpu.c` holds the 16 functions that draw chunk models with the hardware transform (0x802A1160 to 0x802A210C and 0x802A6184 to 0x802A88C0): four drawers, their strip walkers and their light set-ups; a drawer's own record is `DrawerState` in `render_drawer.h`. `display_list.c` holds the six functions that record a model's draw into a display list and play it back (0x802A8ADC to 0x802A8F40), with the recording's header and list block as `DisplayListFile` and `DisplayListBlock` (no differences). `shape.c` holds the 16 shape motion functions (0x802A8F48 to 0x802AA110), which morph a model's vertex list between keys before it is drawn: the walks use `NjObject` and `NjChunkModel`, the records are `SkiesNjShapeDispatch`, and the drawer record the walks call through (`RenderDispatch`) moved to `njmotion.h` for `motion.c` and `shape.c` both (`--asm`, no differences). The last 18 functions are five small sources: `line_mesh.c` (0x802AA2F0 and 0x802AAE5C, the effects' line strips and loops), `chunk_scan.c` (0x802AB23C to 0x802AB340, which notes once whether a tree's models have weighted vertices), `screen_filter.c` (0x802AB460 to 0x802AC2EC, the full-screen tint drawn from a copy of the frame), `shadow_volume.c` (0x802AC2F4 to 0x802AC5E8) and `block_copy.c` (0x802AC694 to 0x802AC730) (`--asm`, no differences). engine/render is consolidated: 436 functions in 25 sources, none left one to a file. engine/draw2d: the range from 0x8021A000 that the map had placed there on a weak hint was four things, and its files moved to where they belong: the sound manager's two allocation hooks (`engine/sound`), the player's ship (0x8021A094 to 0x8021BED0: stats from equipment and crew, presets; `game/shipbattle`), the status window of the battle and ship battle (0x8021BF80 to 0x802205C8, which stays in `engine/draw2d`) and the collision volumes (0x802205E0 to 0x80222B30; `game/field`). The status window (0x8021BF80 to 0x802205C8, 21 functions) is `src/engine/draw2d/status_window.c`: one `StatusWindow` with its `WindowBox` and `WindowItem` in `window_effect.h` in place of the drawer's, the gauge's and the effects' views, one `DrawContext`, and each drawer declared once with its definition's parameters (`--asm`; fn_8021C62C and fn_8021F330 differ only in the order and route by which they load arguments for those drawers). The sprite quad and the 2D polygon (0x80005D98, 0x8000610C) are `sprite.c` (no differences), which leaves no function of engine/draw2d one to a file. The sprite group layer moved from engine/graphics to engine/draw2d (0x801D4954 to 0x801D6B58, 37 functions) and is two sources: `sprite_group.c` (the quad drawers, the emitters into the sprite ring, their wrappers with a fixed texture list, the frame table builders) and `sprite_store.c` (the ring, the sprite models, the sprite file indexers), with the render context as `DrawContext` in `draw_context.h` and the sprite models as `SpriteModel` in `sprite.h` (`--asm`; the three file indexers differ only in the name of the helper each had under one name). The pad rumble (0x801D6C3C to 0x801D6E38) moved to engine/platform. engine/graphics has begun with `draw_command.c` (0x801CED24 to 0x801D0B48: the 24 draw-command stagers, the scene pass fn_801CF248 that draws a command at once or records it in the deferred arena, the dispatcher and the render-flag accessors), the first source merged with `tools/port/unify.py`, which does the declaration settling the earlier merges did with one-off scripts. `deferred.c` (0x801D0B50 to 0x801D1434, 0x801D1714, 0x801D184C: the deferred display-list arena, its depth-sorted category lists and the field's recorded model lists) shares `deferred_draw.h` (the arena's state, SortNode, RouteName) with draw_command.c; the disc-error screen (0x801D14F8 to 0x801D168C) is `engine/platform/disc_error.c`. `video.c` (0x801D1AE8 to 0x801D2414: the render mode, the frame's start and its end on the draw-sync token, the graphics-hang watchdog); deferred.c gained the two resets of the recorded model lists (0x801D1A40, 0x801D1A94). `model_probe.c` (0x801D24D0 to 0x801D48BC: a node tree's matrices, point-in-triangle tests, the collision and ground-grid probes, the wall-slide edge finders; the node, mesh and hit records still have one copy per family of functions that names the fields differently) and `effect_geometry.c` (0x801CC6BC to 0x801CE6D0: the seven effect strip, line and polygon drawers that draw now or record into the deferred arena; `fn_801CD_family_common.h` is folded into it). unify.py now also keeps a function's macro apart from a shared one of the same name and moves a data definition below the last function; both had changed code in the plain merge and samecode caught them. engine/draw2d gained `sprite_draw.c` (0x801D7868 to 0x801D8AB4, moved from engine/graphics: the flat line and box records, the plain sprite, the textured quad, sprite groups through the sprite ring or a texture list, and the stepped values and interpolations the menus fade and slide with). The stretch 0x801D8B2C to 0x801DAE58 that the map called graphics was three things: `game/menus/title_menu.c` (the start-up sequence and the title screen's menu, two tasks whose state is SkiesTask's first slot), `engine/graphics/scene_light.c` (the twelve light records at lbl_8030E830, their setters, the stack of saved sets, and fn_801D9D2C that gives one to the renderer) and `engine/resource/model_file.c` (a model file's tagged chunks and their relocators). engine/graphics also has `keyframe.c` (0x801DD7D8, 0x801DD8EC), `texture_slot.c` (0x801DD95C to 0x801DE5F8: the texture-scroll slot manager and the two model draws through a slot), `route_path.c` (0x801DE6F0 to 0x801DF450: paths built from curve records) and `vertex_set.c` (0x801DF500 to 0x801E0CB8: a model's vertices as a set, the wave movers and the two projection effects). Then `model_anim.c` (0x801E3874 to 0x801E46FC: an actor model drawn through its animation tracks, with the linear and Catmull-Rom key interpolators), `model_draw.c` (0x801E4C2C to 0x801E4FBC: the plain model draw and coloured screen rectangles), `actor_draw.c` (0x801E4FD4 to 0x801E7600: drawing actors and route objects, their motions and frame-table animation), `motion_sample.c` (0x801E7654 to 0x801E7C6C: a motion's first node sampled for cameras and paths) and `texcoord.c` (0x801E7DF0 to 0x801E89D0: scrolling the texture coordinates of an object tree, and the table that remembers the originals). Then `capture.c` (0x80226BD0 to 0x80227068: the capture texture, a copy of the frame kept as a texture), `texture_cache.c` (0x80227268 to 0x802281DC: registering texture lists and archives with the texture cache, on render_texture.h's records) and `interp.c` (0x8022823C to 0x802287F4: the spring value and the interpolation sets); the mixed range after them went to its modules by address (play time, the title front end, the ARAM cache, the storage screen). Then `camera.c` (0x8022B960 to 0x8022DCC4: camera requests, the placement functions, the per-frame mode dispatcher, the billboard rotations; the camera lbl_80311970, its requests, the view record lbl_803119E0 and the projection lbl_803118AC each have one type), `oscillation.c` (0x8022DFFC to 0x8022E18C: a damped oscillation stepped numerically), `chunk_edit.c` (0x8022E258 to 0x80230E48: editing a Ninja model's material, texture, strip and vertex chunks in place) and `chunk_draw.c` (0x80230F24 to 0x8023182C: drawing a chunk model through the render buffer), which ends engine/graphics. engine/resource: the mixed range was sorted by address into its modules, and the rest merged: `texture_load.c` (0x80007514 to 0x800079AC), `stream.c` (0x80007BFC to 0x80008258: the sector-cached stream reader), `loader.c` (0x801C621C to 0x801C6C7C: stepped and synchronous file loaders), `aklz.c` (0x801C6E14 to 0x801C74D0), `model_chunk.c` (0x801C87C8 to 0x801C8B18), `file_request.c` (0x801CBD48 to 0x801CC69C: the file request queue), `words.c` (0x801E0D0C to 0x801E1098: block and string helpers), `arena.c` (0x801E1138 to 0x801E1F08: the tracked arena and its three lists), `archive.c` (0x801E48A8 to 0x801E49D8: .mll archives) and `aram_cache.c` (0x8022A7F4 to 0x8022AE88), which ends engine/resource. The sources that were left between other modules' ranges followed: engine/graphics gained `motion_keys.c` (the motion sampler, 80006618 to 800071D8), `command_helpers.c`, `frame_callbacks.c`, `draw_context.c` (the draw context stack and the near and far plane stack) and `ninja_stream.c`; engine/draw2d gained `fade.c` (the fade overlay and the idle dimmer); engine/platform is `pad.c`, `rumble.c`, `tpl.c` and `stdlib.c`, and has no address-named file left. fn_80266878 moved to musyx: it is MusyX's seqGetPrivateId. engine/sound is four sources: `audio_stream.c` (disc streams, 802159E0 to 80216EFC), `playback.c` (handles, volumes, the effect slots and the per-frame update, 80216F48 to 80218D80), `track.c` (the track table, 80218D84 to 80219B7C) and `audio_system.c` (start and shutdown). Their records (the stream pool lbl_80314B80, the playback slots lbl_80315030, the track table lbl_80315120, the music requests lbl_80315484) are shared by all four and still declared by each function behind a cast; a shared `sound_state.h` is the follow-up. engine/text's last three files were world-map actor tasks and moved to game/field. game/system was sorted first: the controller (801D6E58 to 801D7810) went to engine/platform as `controller.c`, model file loading (801DAEB8 to 801DBA0C) to engine/resource as `model_load.c`, and the vector and angle helpers with the matrix stack (801DCDC0 to 801DD7CC) to engine/graphics as `angles.c`. What stayed is `boot.c` (game boot, the main-mode dispatcher, the frame's end, 801DBA58 to 801DC62C), `flags.c` (the game flag bitmap), `inventory.c` (item lists, equipment values, a member's derived numbers, Vyse's title), `date_stamp.c` and `play_time.c`; the module has no address-named file left. These sources and engine/sound's were merged, described and proven but keep the casts `unify.py` listed. game/menus began with its three small ranges: `ending.c` (the ending sequence and the credits, 801C8BC0 to 801CA66C), `title_front.c` (the title front end, main mode 3, 80228A20 to 8022A728) and `storage_screen.c` (the memory card screen of a new game, 8022AE94 to 8022B8BC). The field menu, save and shop range (8016E220 to 801C5670, about 700 files) was cut along the decomp's original source files (functions sharing a constants file, `config/modules.json`) into 39 sources; the first 28 are in: the field menu's screens (`character_screen.c`, `card_screen.c`, `settings_screen.c`, `equipment_page.c`, `item_use_screen.c`, `party_status_screen.c`, `formation_screen.c`, `mural_screen.c` and the selection screens between them), its node drawers (`node_label.c`, `node_party_panel.c`, `node_command_list.c`, `node_status_panel.c`, `node_ship_status.c`), `field_menu.c` (the root task, the screen task and the opener), `save_menu_display.c`, `shop_transaction.c`, `shop_exchange.c` and `panel_records.c`. A marker with no description (`/* --- 0x8019282C --- */`) is a function nobody has worked out yet. The field actors at 8019BED8 to 8019DF70 moved to game/field. The other eleven followed once `unify.py` learned what they needed (several externs on a line, several prototypes behind one type, a record that points to one laid out below it, a macro written in terms of another function's macro or named like another function's field, a caller that reads a field straight off a call): `save_menu.c`, `memory_card.c`, `list_windows.c`, `shop_panels.c`, `shop_screen.c`, `moonberry_screen.c`, `field_menu_nodes.c`, `menu_sprites.c`, `node_item_panel.c`, `node_command_row.c` and `node_sequence_panel.c`. game/menus has no address-named file left, which completes the modules widescreen waits for (engine/render, engine/draw2d, game/menus). game/field (1,595 functions) is cut the same way, along the decomp's original files. The first 33 sources cover 8009009C to 80120A90: the effect actors (`effect_quad.c`, `effect_lighting.c`, `light_projection.c`, `effect_object.c`, `owner_particles.c`, `lens_fx.c`), the map (`field_archives.c`, `map_cells.c`, `map_object_anim.c`, `map_trail.c`, `camera_kinds.c`), the things on it (`doors.c`, `spawner.c`, `fish_point.c`, `path_followers.c`, `scripted_actors.c`, `storm.c`, `world_actors.c`, `player_ship.c`, `player_change.c`, `collision_push.c`), routes (`route_loader.c`, `route_markers.c`, `route_object_tasks.c`, `route_actor_path.c`, `route_actor_moves.c`), scripts (`field_scripts.c`, `script_handlers.c`) and screen layers (`fog_fade.c`, `fade_wipe.c`, `screen_overlay.c`, `ship_menu.c`, `level_up_panels.c`). Ten more followed once `unify.py` learned what they needed (a record that points to itself, a function's own table of function pointers, C++ guards, a constant that sizes a record, a table one function's file defines and reads, a macro that names a record two functions lay out differently, a helper that returns a function pointer, a result's sign): `field_camera.c`, `particles.c`, `effect_children.c`, `fish.c`, `sonar_map.c`, `world_map_screen.c`, `ship_routes.c`, `field_runtime.c`, `route_tasks.c` and `field_data.c`. A merged source keeps one declaration of each data symbol, and the data layout reads only that one: where the functions' views differed in a way the loader cares about, the kept one is the pointer, then the scalars, then bytes, and what that still loses is pinned in `config/data_layouts.json` (three symbols here). `effect_mesh.c` (the radial meshes, screen transitions and trails) came last: two of its functions, fn_800B2DC0 and fn_800B2E84, had a description and no body, and were written first, in a commit of their own. That is all 44 sources of 8009009C to 80120A90. The rest of game/field went the same way, in 25 sources: the script's target, animation, turn and motion commands (`script_targets.c`, `script_animation.c`, `script_turns.c`, `script_motion.c`), the script itself (`script_flow.c`, `script_transitions.c`, `script_commands.c` with 148 commands, `script_messages.c`, `script_requests.c`, `script_tasks.c`, `script_runtime.c`, `script_easing.c`, `script_decoder.c`), sound (`sound_emitters.c`), panels and sprites (`resource_sprites.c`, `altitude_panel.c`, `wake_ripples.c`, `ground_triggers.c`), records and routes (`record_queries.c`, `route_motion_record.c`), collision (`collision_build.c`, `triangle_height.c`, `collision_volumes.c`, `collision_tests.c`) and the field puzzle (`puzzle.c`). The party's data at 801F0020 to 801F53A4 turned out to be game/system's (`party_data.c`). game/field has no address-named file left, which completes the modules lip sync waits for (engine/text, game/field). game/worldmap is three sources: `altitude_panel.c`, `camera_angle_panel.c` and `sailing_panel.c` (the panels shown while sailing, and the explored flags). game/battle (1,443 functions) is 28 sources, again the decomp's original files: the characters (`character_draw.c`, `character_state.c`, `party_character.c`, `member_textures.c`, `action_ids.c`), the stage (`stage_effects.c`, `stage_objects.c`), the camera (`battle_camera.c`), the HUD (`party_hud.c`, `status_window.c`, `game_over.c`), the command table and its tasks (`command_entries.c`, `commands.c`, `command_lights.c`, `command_camera.c`, `command_fades.c`, `command_screen.c`, `command_actions.c`, `crew_special.c`), effects (`effect_render.c`, `overlays_trails.c`, `glow_headings.c`), state (`slot_state.c`, `status_rolls.c`, `mld_references.c`, `pieces.c`) and the AI (`board_ai.c`, `ai_predicates.c`). These names are a first reading of each file's notes; rename them as the functions are worked out. game/shipbattle (703 functions) is 20 sources: the shots and their effects (`shot_effects.c`), the round's selectors and records (`gate_selector.c`, `selector_record.c`, `aim_records.c`), the HUD (`gauge_sprites.c`, `status_gauge.c`, `fade_overlay.c`, `command_wheel.c`, `battle_list.c`, `rank_panel.c`, `grid_panel.c`, `status_panels.c`), the turns (`ship_turns.c`), the ships (`ship_actors.c`, `smoke.c`, `animation_config.c`), the crew (`party_members.c`, `party_positions.c`) and the two sides' numbers (`sides.c`, `ship_stats.c`). `shot_effects.c` includes `msl_sqrtf.h` between its own FP_CONTRACT lines, because the square root there is an inline function that was fused in the files it came from. That is every game and engine module: no one-function file is left outside `src/musyx`, which stays in its own shape (see "MusyX is imported in step 1 and then left alone"). On main since 2026-11-15 (87cdb60), verified on the Mac with the replay suite, ASan runs and call counts. The first attempt at the menus and field batch failed the suite: a call through a cast to a function in the same source is rewritten by the optimiser (lessons-learned, "Working at scale"); `tools/port/callcheck.py` now checks for it. Not reached by any recorded session, so still unseen in a run: fn_800B2DC0 and fn_800B2E84 (the storm's radial mesh), and the fixed calls from fn_80037AF0 and effect_mesh.c's `blend` |
| Names (decision 0022) | 2026-11-16: 3,874 of the 5,772 game and engine functions have a name, from `config/names.json` (`tools/port/names.py`): all of the engine but 71 of engine/render, 887 of game/battle's 1,443, 903 of game/field's 1,550, 541 of game/menus' 754, 338 of game/shipbattle's 703, 68 of game/system's 107 and 25 of game/worldmap's 32. Each name comes from the description on the function's marker, and every commit is a rename only (`samecode.py --asm`: the same code). Still `fn_<address>`: the 1,413 functions whose marker has no description, and 485 whose note records a detail of the match ("retail reloads y after each store") or is one of several identical ones (sixteen camera request setters, the script decoders) and does not say what the function does. Naming one of those is the same step: work out what it does, title its marker, add its row. Source files were not renamed: the battle's phase handlers are still in `mld_references.c`, as its first reading called it. Globals (`lbl_`) and record types (`Fn800E88FCState`) keep their names for now. |
