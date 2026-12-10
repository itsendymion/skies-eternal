# Modding tools, starting with a map editor (design)

Status: **proposed** (2026-11-21). Nothing here is built. Endymion decided on 2026-11-21
that the editor is **its own program**, not an overlay in the game, and that it is
mouse and keyboard only; the plan below follows that. The questions left at the end are
his to answer; each has a recommendation, and the phases are written as if the
recommendations stand.

Asked for on 2026-11-21: "we need to start planning the modding tools, e.g. a map
editor". The long-term goal is a game people can expand: new towns, expansion-pack
content, fan sequels (Endymion, 2026-10-18 and 2026-10-19, who also named a "town builder"
and easy additions to the world map).

Where the facts come from: the formats and hooks are the ones on main, described in
[map-objects.md](../map-objects.md), [modding/](../modding/), [launcher.md](../launcher.md)
and decisions 0023 to 0030. What is marked **to measure** has not been read from code or
seen in a run. Every example in this file is made up.

## The short version

- **The formats are open; the tools are missing.** Every format a mod needs is editable
  as text or glTF and proven by round trip: enemy AI and stats, field scripts, data
  tables, map object lists, effect scripts (converter only so far), models, whole files.
  Today a modder edits a number in a Lua file, restarts the game, walks back to the room
  and looks. The tools are what turn that into placing a thing and seeing it.
- **The editor is its own program, built from the game's code** (Endymion, 2026-11-21).
  `skies-editor` is a second executable in this repository. It links the same game and
  renderer libraries the game does, so the map in its viewport is loaded by the game's
  own loader and drawn by the game's own drawing code through aurora: its lighting, fog,
  draw flags, reveal lists and cameras. There is no second renderer to keep in step.
  What is its own is everything around the viewport: the window, the panels, the mod
  browser, and opening without playing.
- **Files stay the source of truth.** The editor reads and writes the same Lua files a
  person edits by hand. Nothing is stored that a text editor could not have written, so
  hand editing, version control and threads working on a mod all keep working.
- **Live reload comes first and serves everything.** Watching the mod folder and
  applying a changed file to the running game helps every format, including people who
  never open the editor (a script edited in a text editor, a model saved from Blender).
- **Four foundations before the first gizmo:** one mod folder for every format, map
  edits as patches rather than copies of the disc's lists, the game's code as a library
  a second program can drive, and a way to open any map directly with a free camera.

## What exists, and the gaps a tool hits

| Format | On main | Loads from a mod folder | Gap for tools |
| --- | --- | --- | --- |
| Enemy AI, stats, formations, ship AI (0023) | On by default | Yes, with `patch.*` calls | None |
| Field scripts (0024) | `--scripts` | Whole files | Steps 5 to 7 open (the `lua()` command, real names) |
| Data tables (0025) | `--tables <dir>` | No, its own folder | Text fields are addresses, not text |
| Map objects (0026) | `--map-objects <dir>` | No, its own folder | Whole-file copies of the disc's lists; an added object needs `reveals`; only chunks the file already has |
| Effect scripts and stages (0028) | Converter and compiler | No | Load hook (step 2) not built |
| Models, motions, cameras (0027) | `tools/models` (Python) | As whole files (0029) | Output starts from the disc's file, so it is retail data; changes the map fingerprint |
| Whole files (0029) | `--files`, `mods/<mod>/files/` | Yes | Can add a new path, but nothing names it yet |

What no format covers yet, and a map editor will want:

- **Floor collision.** The `ground` chunks are named by each record and
  `tools/models/ninja.py` reads where they are. Whether the glTF export carries them as
  editable meshes is **to measure**.
- **What a chest holds.** Not in the object list; most likely the field's event script.
- **The list of maps.** Which route number loads which files, and how a door names the
  map it leads to, is **to measure**. A new map needs a row there.
- **A map's event script and camera set**, as things made new rather than edited.
- **Reloading.** No format reloads in a running game; every edit is a restart.

## The toolset

Seven tools, in the order they are worth building. The first three are the map editor.

| # | Tool | What it is |
| --- | --- | --- |
| 1 | **Mod workspace** | One folder per mod holding every format, a manifest, patches instead of copies, a check and a pack command |
| 2 | **Live reload** | The running game applies a changed mod file without a restart |
| 3 | **Map editor** | `skies-editor`, its own program: open any map, free camera, pick, move, add and remove objects, then try it in the game |
| 4 | **Table editor** | A grid over the 25 data tables and the enemy records, generated from `config/game_tables.json` |
| 5 | **Event and dialogue editor** | Browse a map's scripts by the object that runs them; edit lines of dialogue in place |
| 6 | **Model bench** | View a model with its motions in the game's renderer; bring a glTF in as a new prop |
| 7 | **Effect timeline** | The commands of a spell or move on a frame ruler, scrubbed in a test battle |

Tools 4 to 7 are sketched under "Later tools" and live in the same editor program; each
gets its own design when its turn comes.

## 1. The mod workspace

One mod is one folder, and everything it changes is inside it.

    mods/
      load_order.txt
      sailors_rest/                  (made up)
        mod.lua                      name, author, version, what it needs
        patches.lua                  enemy and table patches, as today
        maps/field/a005ba.lua        a patch to that map's objects
        events/a005ba.lua            a field script
        effects/...                  when the effect hook exists
        assets/barrel.glb            new models, the modder's own work
        files/...                    whole files (decision 0029)

What has to change to get there:

1. **Tables and map objects load from mod folders**, in load order, as enemy scripts do.
   `--tables` and `--map-objects` stay for trying a folder alone.
2. **Map edits become patches.** Today a map file is a copy of the disc's whole list,
   so it is retail data and two mods cannot touch one map. A patch names the map and
   says only what changed:

   ```lua
   -- (made up)
   patch.map(files.field.a005ba, {
     move   = { [3999] = { at = { 1.0, 0.0, -2.5 }, turn = { 0.0, 90.0, 0.0 } } },
     set    = { [4012] = { params = { draw = 0x1009 } } },
     add    = { { kind = kinds.man, key = 3998, like = 3999, at = { 4.0, 0.0, 1.0 } } },
     remove = { 1050 },
   })
   ```

   Objects are named by `key`, which the field scripts also use. `like` copies an
   object the map already has, which is the only kind of addition the loader allows
   today. The patch is applied to the disc's list in memory, then goes through the same
   publish hook and the same edit check as now. A patch holds no disc data, so a mod
   can be shared, and two mods' patches to one map merge unless they touch the same key.
3. **A map is named by its file as well as its fingerprint.** The fingerprint (decision
   0026) stops a file being applied to the wrong map, but a model edit of the same file
   changes it, so the two cannot be combined today. Patches name the map by path
   (`files.field.a005ba`, a strict constant) and the loader checks the fingerprint only
   when the mod did not also replace the file. This is a change to decision 0026 and
   gets a decision of its own.
4. **Reveals are worked out, not written.** An added object is drawn only when the
   ground the player stands on lists it. The patch loader adds a new object to the
   reveal lists of the object it was copied from (`like`), across files where the list
   sits in the parent map. A modder can still write `reveals` by hand to override.
5. **`mod.lua`** carries a name, an author, a version, the converter versions it was
   made with and the mods it needs. The launcher's Mods section shows the name and a
   line of description in place of the folder name.
6. **`--check-mod <mod>`** loads one mod against the disc without starting the game and
   reports every refusal with file and line, every conflict with another loaded mod,
   and any file under `files/` that started from the disc (so it must not be shared).
   **`--pack-mod`** writes the zip, leaving those files out with a warning.

## 2. Live reload

The game watches the mod folders (a check of modification times once a second on a
host thread; no new dependency) and applies a changed file at the next frame boundary.
What "apply" means differs by format:

| Format | When a change takes effect | How |
| --- | --- | --- |
| Enemy AI and ship AI | The enemy's next decision | Swap the Lua chunk; keep the state table |
| Enemy stats, tables | The next battle or menu that reads them | Apply the patch to the loaded copy again |
| Field scripts | The next time the entry starts | Compile again at once; a running entry finishes on the old code |
| Map objects: move, turn, scale, hide | At once | Write the spawned object's own transform |
| Map objects: add, remove, parameters, kind | After the room is entered again | Publish again; the editor offers **Reload room** |
| Models, textures, whole files | After the room is entered again | The DVD overlay re-reads the file; **Reload room** |
| Effect scripts | The next use of the move | Compile into the battle's buffer again |

**Reload room** is the shared piece: tear the field down and load it again with the
player at the same spot and the same event flags, without a save. The game does a
version of this when a room loads through a door; what a reload from inside the room
needs (which state the door path resets, whether the player's position can be handed
in) is **to measure**, and is the first technical risk in this plan. The fallback is
the existing one: `--save-anywhere`, save, load.

A file that fails to load on reload does not stop the game, unlike at start-up: the
error shows on screen with file and line, and the last good version keeps playing.

Reload is off unless asked for (`--mod-dev`), so a normal run and every replay behave
as today. It is also how the editor and a running game work together: the editor saves
a patch, and a game started with `--mod-dev` beside it shows the change.

## 3. The map editor

### Its own program, sharing the game's code

Endymion chose a separate program over an overlay in the game (2026-11-21). The first
draft of this plan recommended the overlay, because a separate editor seemed to need a
second renderer. It does not, if the editor is built from the game:

| | `skies-editor` on the game's libraries (**the plan**) | A separate editor with its own renderer | Blender add-on |
| --- | --- | --- | --- |
| Draws the map as it plays | Yes: the game's loader and drawing code, in a viewport | Only as well as a second renderer does (`tools/models/render` shows how far that goes) | No |
| Knows what the game does with an object | Reads the spawned object, its task and its flags | Reimplemented | No |
| Opens without playing to the map | Yes: pick a map from a list | Yes | Yes |
| Its own window, menus, layout, several panels and monitors | Yes | Yes | Blender's |
| A crash in the editor loses game progress | No, the game is another process | No | No |
| Cost to start | The library split and a direct map load (below) | A renderer, a loader and a collision reader first | Smallest, but it edits models, not maps |
| Works without a disc | No (the maps are on the disc) | No | No |

How it is put together:

- **One repository, two programs.** The build already compiles the game as object
  libraries (`skies_game`, `skies_runtime` in `cmake/SkiesLink.cmake`) that
  `skies-eternal` links with `src/app/main.c`. `skies-editor` links the same libraries
  with its own `src/editor/` front end. A fix to the game's drawing is in both the next
  build; the editor can never draw an older game than the one that ships beside it.
- **The game runs inside the editor as a map host.** The editor boots the game code far
  enough to have its heaps, tables and renderer, then asks it for a map directly, with
  no title screen, save or walk. The field is loaded and its objects spawn as in play.
  The editor holds the frame step (stopped, one frame, or running) and supplies the
  camera, the way the high-frame-rate work already draws under a supplied camera.
- **The game's picture goes into a panel.** aurora presents the GX framebuffer to the
  window today. The editor needs it as a texture ImGui can show in a docked viewport,
  with ImGui owning the window. That is a small addition to the aurora fork (decision
  0019) and is **to measure** in phase 0.
- **The game's state is global, so one map at a time.** The game code has one set of
  globals. One editor window shows one loaded place (a map and whatever it streams).
  Opening another map tears the field down and loads the next, as a door does.
- **Trying it is the real game.** **Play here** starts `skies-eternal` as its own
  process with the mod, `--mod-dev`, and a start position (map, spot, a chosen save for
  the event flags). Live reload keeps it in step while both are open. The editor never
  simulates play itself beyond letting the room's objects run, so what you test is what
  players get.

**What stays in the game.** Endymion is open to trying an in-game piece but finds it
limiting as the editor (2026-11-21), so the game keeps only what belongs beside play:
live reload under `--mod-dev`, load errors on screen, and one small overlay line naming
the map files loaded and the object under the crosshair (key and kind), so a player in
a room can tell the editor what to open. No editing happens in the game.

The costs of this choice, compared with the overlay:

- **A direct map load has to exist.** The overlay would have used whatever map the
  player walked into. The editor needs "load route N, room R, with these event flags"
  from a cold start. Rooms change with story flags (who is in town, which doors are
  open), so the editor also needs a way to pick the story state: a save file to take
  the flags from, at first.
- **More code that is not the game.** Window, docking, file dialogs, a map browser,
  recent mods, settings. ImGui with docking covers it; it is still a real front end.
- **A second program to build, test and ship** on each desktop platform. Not on
  Android, which mouse and keyboard only already rules out.

### What it looks like

`skies-editor` opens on a **mod browser**: the mods in the scripts folder, a button to
make a new one, and the disc to work from (shared with the launcher's settings). With a
mod open, a **map browser** lists every field by its disc path, with the names worked
out so far, a search box and a thumbnail once the map has been opened.

With a map open, the window is a docking layout the user can rearrange:

- **Viewport** (centre): the game's picture of the map. Free camera (right mouse to
  look, WASD to fly, wheel for speed), click to pick, a move/turn/scale gizmo on the
  selection. Toggles draw what the game does not show: trigger volumes and invisible
  objects as wire boxes, the floor collision as a tinted mesh, the reveal links from
  the ground under the cursor, NPC wander ranges and routes, and the room's fixed
  camera positions (with "look through this camera").
- **Outline** (left): the objects of every map file loaded, grouped by file and then
  by kind family (People, Doors, Treasure, Effects, Triggers, Scenery), each with its
  key and kind. A search box. Objects the mod added or changed are marked.
- **Inspector** (right): the selected object's kind, key, position, turn, scale, and its
  parameters by name with the reference's sentence for each as help text
  (`config/map_objects.json` already holds them). Unnamed parameters show as `p<N>`
  with their raw word. Links, reveals, models, ground and textures below.
- **Palette** (bottom): what can be placed here. At first, the objects this map already
  has ("another of these"). Later, kit pieces from mods' `assets/`.
- **Toolbar and menus** (top): select, move, turn, scale; snap to floor; grid; undo and
  redo; run or stop the room's objects; the story state the room is shown in; **Play
  here**; save.

The look is plain, compact tool panels. Mouse and keyboard only (Endymion, 2026-11-21).

### What it edits, by stage

| Stage | Edits | Needs |
| --- | --- | --- |
| A. Look | Nothing. Map browser, free camera, outline, inspector, the debug drawing | The library split, the direct map load, the viewport texture, picking |
| B. Move | `at`, `turn`, `scale`, `draw`, named parameters of objects that exist | Patches (workspace item 2), undo, save |
| C. Add and remove | Copies of the map's own objects; hiding and removing; keys handed out; reveals worked out | Workspace items 3 and 4; loading the map again in the editor |
| D. New pieces | Props from a mod's own glTF, with their floor collision | Chunks appended to a loaded map (below) |
| E. New rooms | A new map file, its doors both ways, an empty event script, a camera | The map list (to measure) |
| F. The world map | Islands, discoveries, ships on routes, in the cell files | The same editor at the sky's scale |

Stage A is useful on its own, to us as much as to modders: it is the map viewer the
port's debugging has not had, it opens any room without a save that reaches it, and it
is how more parameters get names (click the object, watch which words change what).

### How the pieces work

**The game as a library.** `src/app/main.c` does the game's start-up in one program
today (arguments, aurora, the disc, the feature hooks, the main loop). The split moves
that into a small host interface both programs call: start with these options, step one
frame, stop. The game keeps its command line; the editor calls the same interface with
its own options. This moves code without changing behaviour, so the replay suite must
pass unchanged after it.

**Direct map load.** The game enters a field through its route and room numbers and the
event flags. The editor needs the smallest start that reaches "field loaded, objects
spawned": most likely booting to the point a loaded save would resume from, with the
route, room and flags supplied instead of read from a card. Which state that path needs
is **to measure** (phase 0), and is the first technical risk of the standalone design.
The fallback is crude but sure: the editor loads a real save through the game's own
path and jumps from there.

**Editor camera.** The port already supplies the camera for the high-frame-rate work
(`--fps-lead`, supplied camera). The editor supplies one the same way, at the host
layer, with the game stopped. Whether every field draws correctly from a camera the
room was not built for (culling by reveal list, fixed-camera rooms with missing back
walls) is expected to look odd in places; the editor shows what the game has, and
"show everything" turns reveal culling off.

**Picking.** A ray from the cursor against each spawned object's bounding sphere (every
Ninja model carries a centre and radius), then against its triangles for the nearest
hit. Objects with no model (triggers, effect points) get a small handle.

**Stepping.** The editor owns the frame step: stopped by default, one frame, or running
so that people walk and effects play. The pad the game reads is held released.

**Saving.** Every change goes into an in-memory patch for the map, shown at once in
the viewport. Save writes `maps/<path>.lua` in the mod being worked on, as text a person could have
written, in a stable order so version control shows small differences.

**Undo.** A list of patch operations, per map, for the session.

**New pieces (stage D).** Today the loader accepts only model, ground and motion chunks
the disc's objects already name, because those are registered when the map loads.
Stage D extends the publish step to register chunks that come from a mod's glTF
(converted by a C port of the import path, or by calling the Python tool at pack
time; **to decide** in that stage's design). Textures are the tight part: the texture
memory is retail-sized (see [modding/files.md](../modding/files.md)), so the editor
shows a map's texture budget and what each kit piece costs.

**New rooms (stage E).** A new `.mld` (an object list plus the mod's own models), a new
`.sct` from Lua, and whatever the game needs to know the map exists. This is the "town
builder", and it depends on tracing how routes and doors name maps. It also needs the
first content that is entirely a mod's own, so that a shared mod holds no retail data.

### Proving it

- **The game is untouched.** The library split is a move, proven by the replay suite;
  without `--mod-dev` the reload hooks return at once. The editor's own hooks (supplied
  camera, held frame step, direct load) are reachable only from `skies-editor`.
- **The viewport is the game's picture.** For a set of rooms, the editor's viewport
  through the room's own camera at a save's position must match a frame of the game
  from that save, pixel for pixel apart from the player.
- **Patches against copies.** For each of the 1,480 maps, an empty patch must give the
  disc's bytes, and a patch written from an edited copy must give that copy's bytes
  (`--verify-maps` grows this check).
- **The editor's logic without a window.** Picking, patch building, key allocation,
  reveal inference and undo are plain functions with unit tests in `tools/checks.sh`,
  on made-up maps, as the launcher's model is tested apart from its screen.
- **Pictures from the cloud.** `tools/launcher/preview.py` renders ImGui to PNG without
  a display; the editor's panels get the same, so a thread can show a layout change.
- **A scripted editor.** `skies-editor --run <script>` drives it without a person (open
  this map, select key 3999, move, save, capture the viewport), as `--press` drives the
  game, so a thread can test it on the Mac.
- **On the Mac.** Open the Lower City inn in the editor, move the NPC, add a copy,
  save, capture; then start the game with the mod and compare with a hand-written
  patch that does the same.

## Later tools

- **Table editor (4).** `config/game_tables.json` names every byte of 25 tables with
  types, enums and flags; a grid with the right widget per column is generated from it.
  Edits are written as the patch files `--tables` already reads. Small, and the most
  approachable tool for someone who only wants to rebalance a sword.
- **Event and dialogue editor (5).** From the map editor, "open this person's talk
  script" jumps to entry `M0<key>` in the map's events file. First version: read the
  script beside the object and edit dialogue lines in place with a preview of the text
  box. Editing logic stays in a text editor with live reload. Shares the speaker table
  with lip sync and the dialogue-to-character map on the wishlist.
- **Model bench (6).** A room with one model on a turntable, drawn by the game: pick a
  motion, scrub it, see the texture list and memory cost. "Add to kit" turns a glTF
  into a piece the palette can place.
- **Effect timeline (7).** Waits for the effect load hook (decision 0028, step 2). A
  test battle that replays one move on a loop while its commands are dragged along a
  frame ruler.
- **Encounters.** Formations and rates per map are already Lua; shown as a layer in the
  map editor (which zone, which formations) once the zones are drawable. Roaming
  enemies ([roaming-enemies.md](roaming-enemies.md)) would place their spawns here.

## Phases

Each phase is a thread's worth of implementation (Opus), ends on main behind its option,
and is useful without the next.

| Phase | Builds | Done when |
| --- | --- | --- |
| 0. Measure | The direct map load (what a field needs from a cold start, and how story flags change a room); the game's picture as a texture in an ImGui window (aurora); how routes and doors name maps; whether ground exports as an editable mesh; the texture budget per map | Written into this file, with the risks restated |
| 1. Workspace | Tables and maps from mod folders; `patch.map`; path identity (new decision); reveal inference; `mod.lua`; `--check-mod` | The inn test of 2026-11-18 plays from a 10-line patch in a mod folder; two mods patch one map |
| 2. Reload | Folder watching, per-format apply, **Reload room**, errors on screen, a start position for `--mod-dev` | Editing a patch in a text editor moves the NPC in the running game |
| 3. The game as a library | The host interface split out of `src/app/main.c`; a `skies-editor` target that opens a window and shows one map through the direct load, under a free camera | Replay suite unchanged; the editor's viewport matches the game's frame of the same room |
| 4. Editor stage A | Mod and map browsers, docking layout, pick, outline, inspector, debug drawing, `--run` scripts | Any field can be opened from the list, flown through, and every object identified |
| 5. Editor stages B and C | Gizmo, parameters, add, remove, undo, save, **Play here** | The inn test is done entirely with the mouse and then played |
| 6. Table editor | A grid from the schema, as a panel of the same program | A weapon's attack is changed and seen in the next battle |
| 7. Editor stage D, model bench | Kit pieces from glTF, collision, texture budget | A barrel made in Blender stands in Pirate Isle and blocks the player |
| 8. Editor stage E | New rooms, doors, script stub | A new room behind a new door in an existing town |
| 9. World map, events, effects | Stage F and tools 5 and 7 | Designed when reached |

What the standalone choice changed in the phases: phase 0 gained two measurements (the
direct map load and the viewport texture), a new phase 3 splits the game into a library
and stands the editor up, and the later phases moved down one. **Reload room** in phase
2 stopped being a risk the editor depends on: the editor loads maps itself, and the
running game only needs it for live reload. Phases 1 and 2 are unchanged and still come
first.

Phases 1 and 2 pay off without any editor: they make every existing format nicer to
work with, for threads as much as for people.

## Questions for Endymion

1. **In the game, or a separate program?** **Decided 2026-11-21: its own program.**
2. **Who is it for first?** Recommended: us. Build it as the tool the project uses to
   make its own additions (roaming enemy spawns, sky traffic, the better island
   replicas), which keeps it honest, and polish it for players at release.
3. **How should it look?** Recommended: plain, compact tool panels in the Moons'
   colours; the launcher keeps the whimsy.
4. **Mouse and keyboard only?** **Decided 2026-11-21: yes.**
5. **What should the first real use be?** It sets what stage C and D must do well.
   Options: dressing an existing town (more people, props), a new room off an existing
   town, a new island on the world map. Recommended: dress an existing town first, then
   the room; the island waits for the world map scale work.
6. **Mods must hold no disc data. How strict?** A changed copy of a retail model is
   retail data. Recommended: the pack command leaves such files out and says so; a
   later "model patch" (the modder's changes, applied to the player's own file) covers
   retextures and reshapes. New models are the modder's own and ship freely.
7. **Should the editor ship with the release?** Recommended: yes, as a second program
   in the same download, opened from the launcher's Mods section, because a moddable
   platform is the point.
8. **One editor for everything, or one program per tool?** Recommended: one
   `skies-editor`, with the table editor, model bench and later tools as its panels,
   so there is one thing to learn and one thing to ship.
9. **Order.** Recommended: phases 0 to 2 next, then the library split.

## Related

[map-objects.md](../map-objects.md), [modding/files.md](../modding/files.md),
[modding/models.md](../modding/models.md), [launcher.md](../launcher.md),
[world-map-scale.md](world-map-scale.md), [roaming-enemies.md](roaming-enemies.md);
decisions 0023 to 0030.
