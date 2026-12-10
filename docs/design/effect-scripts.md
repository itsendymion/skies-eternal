# Effect scripts in Lua (design)

Status: **Lua tables, chosen by Endymion on 2026-11-18** (over plain data files; decision
[0028](../decisions/0028-effect-scripts-as-lua-tables.md)). Step 1 is done: the converter
and compiler are on main, and every .std and .sst on Endymion's disc converts and builds
back to the bytes the game reads (574 files, 484 distinct, no failures; 2026-11-18). The
load hook (step 2) is next. The format reference is
[docs/effect-scripts.md](../effect-scripts.md).

Asked for on 2026-11-18: Endymion wants every game data format opened up for modding
("let's do all of them"). This file covers the battle **effect scripts** (`.std`) and
the **stage files** (`.sst`): what is in them, what form a modder would edit, how the
port gets that form from the player's own disc, and how it is proven to play exactly
as the disc does. It follows the enemy-scripts design
([enemy-scripts.md](enemy-scripts.md), decision
[0023](../decisions/0023-scripting-language.md)) wherever the two meet: Lua 5.4, named
constants and never quoted strings, conversion on the player's machine, no retail bytes
in git.

Where the facts come from: the formats and counts are in
[docs/effect-scripts.md](../effect-scripts.md), read from the port's converter
(`src/formats/battle_files.c`) and measured on the Mac with `tools/effects/effects.py
survey`. **Every script in this file is made up.**

## The short version

- **These are data, not programs.** An effect script is a list of commands, each with
  its own start and end frame, all started together when a character enters an action.
  There are no jumps, no conditions, no variables. So the Lua form is a table, not a
  function, and the port turns it back into the retail bytes the battle code already
  reads. The interpreter does not change.
- **Exactness is byte identity**, which is the strongest proof there is: a converted
  file is accepted only if it compiles back to the disc's file in every byte the game
  reads. The reader already does this for every one of the 484 distinct command tables,
  action record tables and stage archives (the survey of 2026-11-18: no failures).
- **Names come from one table.** `config/effect_commands.json` names the 121 command
  types and their 2,244 fields, and is checked against the converter's layout table in
  `tools/checks.sh`. The converter, the compiler and the reference for modders are all
  driven by it.
- **What it opens up:** retiming and restyling any spell, S-move, enemy special, hit
  reaction or system effect; new scenes for new moves once a move can be added; the
  battlefields (objects, lights, scrolling textures) and their 9 by 9 boards; and, read
  from the same tables, when each move's hit lands, for
  [live battles](realtime-combat.md).
- **What it does not:** ship battles. None of their code reads a `.std` (`src/game/shipbattle`
  has no reader); their animations belong to the field scripts and the ship code, a
  separate design.

## What a scene is

A command table (`ma0010.std`, `common.std`, `damage.std`) is a list of commands in
runs. Each run, a **scene**, belongs to one action of one character: a key `(kind,
sub)`, the sub counting for moves (0x18), enemy specials (0x1D) and system effects
(0x1E). When a character enters an action, the battle starts every command of the
matching scenes at once, in file order, as separate tasks. A command's frames count from
that moment. So a made-up scene, as the bytes hold it:

```
kind 0x18 sub 4   (a spell)
  SE REQUEST      start 0   sound 40
  MOTION CAMERA   start 0   end 70
  PUTMODEL        start 12  end 30  model 1002001  base (0, 11, 15)
  UPCIRCLEEX      start 18  end 60  model 1002005  points 6
  ALLHIT          start 30  rate 1.5
```

reads as: at frame 0 a sound and a camera move; at 12 a model appears, gone by 30; at 18
a ring of sprites; at 30 the ring that decides who flinches. The scene is a timeline.

Two things make the order of the list matter even though the commands overlap in time:
tasks run in the order they were made, and many effects draw random numbers (particle
spread, flicker). Reordering commands changes the battle's random sequence, so the Lua
keeps the list order, and the replay suite would notice if it did not.

## The Lua form

One Lua file per disc file, at `effects/<disc folder>/<name>_<extension>.lua`
(`bchara/MA0010.STD` is `effects/bchara/ma0010_std.lua`), returning a table:

```lua
-- (made up) Converted from bchara/ma9990.std. Edit a copy in a mod folder, not this file.
return effects {
  source = { file = files.bchara.ma9990_std, fingerprint = 0x83C71CFB4D143BCD },

  scene(move(40)) {
    se_request    { start = 0, sound = 40, priority = 2 },
    motion_camera { start = 0, finish = 70, flags = 0x8000000 },
    putmodel      { start = 12, finish = 30, model = 1002001, slot = 2,
                    base = { 0.0, 11.0, 15.0 }, frame_table = { {0, 1}, {3, 2} } },
    upcircleex    { start_frame = 18, end_frame = 60, model = 1002005, point_count = 6 },
    allhit        { start = 30, rate = 1.5 },
  },

  scene(action(0x05)) {
    set_command { options = 0x20000000, countdown = 9, value = 1 },
  },
}
```

The rules, which are also what makes the output checkable:

- **A scene per run, in file order**, keyed by `move(n)` for kind 0x18, `enemy_move(n)`
  for 0x1D, `system(n)` for 0x1E (the kinds whose sub picks the scene) and `action(k)`
  for the rest. The subs stay numbers for now: they are not plain move numbers
  (`battle_action_collect_candidates` looks a 0x1D sub up again at sub + 300, and the
  common tables at sub + 100), so `moves.x` constants wait for step 4's trace, as do
  names for the actions (`action.idle`), with the number kept as an alias (decision
  0022's rule). A command of a plain action keeps its own `sub` when it is not zero (93
  scenes on the disc mix subs).
- **`source`** names the file (`files.bchara.ma9990_std`, a constant, so a mod can name
  another file without a string) and the fingerprint of the disc file it came from (an
  FNV-1a hash of the file as the game reads it), so `--verify-scripts` can tell a file
  from this disc from one of another release.
- **A command is its schema name** (`lua` in `config/effect_commands.json`: `PUTMODEL-`
  is `putmodel_minus`, `MOT PLAY(FP)` is `mot_play_fp`) **with named fields**. A field
  left out is zero, and the converter leaves zero fields out, so a command shows only
  what it sets. A field name the schema does not have is an error when the file loads,
  with the file, the line and the closest names (as the enemy constants are strict).
  No field is named after a Lua keyword (`end` is `finish`), and the schema check
  enforces it.
- **Numbers keep their exact value.** An integer field is checked against its width
  (`s16` from -32768 to 32767) at load. A float field takes any Lua number and is
  rounded to the nearest 32-bit float, the way the converter's text was chosen: the
  converter writes the shortest decimal that rounds back to the same bits (`0.99999994`,
  not `1.0`), and `bits(0x7FC00000)` for the 67 words on the disc that are not ordinary
  floats. Arrays are Lua lists, keyframe tables lists of `{value, frames}` pairs.
- **Flags stay numbers** until their bits are named. Where the readers name a bit
  (`0x2000` in `control`: stop when effects are aborted), the schema gains a constant
  table (`control.abortable`), and the converter writes `control.abortable | 0x40`.
- **Model ids stay numbers.** A command's `model` is the seven-digit id of an effect
  model (`battle_resource_id_format_name`), a key into the effect archives, not a name.
  When the model pipeline ([world-map-scale.md](world-map-scale.md)) can export and add
  models, a mod's new model gets a new id the same way.
- **Sounds stay numbers** until the sound tables are opened (a later format), then
  `sounds.x` constants.
- **No strings anywhere.** `files.bchara.ma9990_std` is a generated constant like
  `moves.x`; the converted files contain no quoted text, as the enemy scripts do not.

Every constructor checks its fields when it runs, so a misspelt field or a value out of
range is an error at its line (`ma0010_std.lua:12: upsmoke has no field 'strat_frame'
(closest: start_frame)`); compiling checks them again, so a table changed after it was
made cannot slip a wrong value through.

A mod is free to compute its tables: Lua runs once, at load, and what it returns is
compiled. The library offers the edits a modder reaches for first, all of them plain
functions over the tables:

```lua
-- (made up) A mod that makes one spell's effect play in half the time.
local base = retail(files.bchara.common_std)  -- the player's converted file
local bolt = base:scene(move(40))
bolt:retime(0.5)                              -- every start, end, fade and duration
bolt:add(se_request { start = 6, sound = 41 })
return base
```

`retime` scales every field the schema marks as a frame count (`"frames": true`: 213
fields so far, the starts, ends, fades, delays, durations and the frame half of every
keyframe table, marked by name in step 1 and to be checked against their readers in
step 3). How fast the character itself moves is
the action record's speed (below), which the same mod can change. A faster S-move is both.

### Action records and stages

The other two formats are flat tables with every field named:

```lua
-- (made up) bchara/ma999.std, the action records
return actions {
  source = { file = files.bchara.ma999_std, fingerprint = 0x7EBD5CA22A76A07A },
  record { action = 0x2, type = 1, motion = 0, speed = 1.0, blend = 0.0 },
  record { action = 0x18, type = 1, motion = 16, value = 40, speed = 1.0 },
}

-- (made up) battle/s999.sst
return stage {
  source = { file = files.battle.s999_sst, fingerprint = 0xE85F8D17F30A4F10 },
  entry(0) {
    model_record { record_type = 1, scale_x = 1.0, scale_y = 1.0, scale_z = 1.0 },
    light_list   { kind = 4, callback_type = 2, red = 0.3, green = 0.3, blue = 0.3,
                   ambient_red = 0.2, ambient_green = 0.2, ambient_blue = 0.2 },
    board = {                                  -- the 9 by 9 cells, one row per line
      { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
      { 0, 0, 1, 0, 0, 0, 1, 0, 0 },           -- 1: blocked (cell.blocked once named)
      -- ... seven more rows
    },
  },
  entry(1) { uv_scroll { index = 2, key = 2, dv = 4 } },
}
```

What the bytes hold that is not a field keeps a name of its own in an entry: `tail` for
the bytes after the board (six unread ones in three files) or after the last payload
(the 0x10 bytes s021's last MOVE_TO is read past), and `trim = 2` for the 41 entries that
end two (zero, unread) bytes into their last UV_FLIPBOOK. Everything else in the three
layouts is derived when the table is built: headers, entries, offsets, sizes, the end
markers, and each stage entry placed at the next multiple of 32 (the disc's own placing
varies, with leftovers between entries; the loaders relocate every offset). The words
the loaders overwrite (a record table's +0x04 and +0x0C, a stage record's last word) are
built as zero.

## Where it lives, and how it gets there

The same split as the enemy scripts, on the same pipeline:

| In git | On the player's machine only |
| --- | --- |
| `config/effect_commands.json` (the schema), its check and the reader (`tools/effects/`) | `<scripts dir>/retail/effects/bchara/*.lua`, `field/*.lua`, `battle/*.lua`: the player's disc, converted |
| The reader and builder in C (`src/formats/effect_script.c`, beside `battle_files.c`), the header generated from the schema (`effect_schema_generated.h`), the writer and compiler (`src/features/effects/`) | `<scripts dir>/mods/<name>/effects/` |
| The Lua library (`effects`, `scene`, `retime`, the constructors), generated from the schema | |
| Made-up tables for tests | |
| `docs/modding/effect-api.md`, generated from the schema | |

**Extraction.** `--extract-scripts` (the enemy scripts' option) also converts every
`.std` and `.sst` in the disc's `bchara/`, `field/` and `battle/` folders
(`src/features/effects/effect_extract.c`), checks each file (below) and writes only one
that passes; `--verify-scripts` runs the written files against the disc again. The file
constants come from the files themselves: the loader adds `files.<folder>.<name>` for
every file under `effects/`. `tests/effects/effect_disc_check` runs the same conversion
and checks on an extracted disc without the game.

**Loading.** Every `.std` the battle loads already passes through one function,
`skies_battle_std_to_host` (and `skies_battle_entries_to_host` for the read-ahead
tables), and every `.sst` buffer through `skies_battle_stage_commands_to_host`. With
`--scripts`, when a file of these kinds arrives, the port looks for its Lua (each enabled
mod in order, then `scripts/retail/`), runs it in the sandbox, compiles the returned
table to the retail layout in host byte order, and hands the battle that buffer in place
of the disc's. Everything after that is the retail code reading the retail layout.

One thing the compiler must handle that the bytes hide: a table's size is fixed by the
disc file, and the loaders allocate the size the header declares (`battle_resource_load_table_file`,
`battle_command_allocate_payload`). A mod that adds commands makes a bigger table; the
compiler writes the header for the new size, and step 2 checks that every loader takes
the size from the header and none from a constant.

**Errors.** A file that fails to load or compile is reported with its path and line, and
the disc's file is used, as for the enemy scripts. A mod can break its own effect, not
the battle.

## Proving it plays as the disc does

The claim: with the converted files, the battle reads exactly the bytes it would have
read from the disc.

1. **Byte identity at extraction.** Each disc file is built back from what was read and
   compared with the disc's in every byte the game reads (`skies_effect_same_reads`):
   the header, the entries and every payload. Not compared: the alignment pads after
   payloads (unread; on the disc they hold leftovers of the original tool, non-zero in
   157 of 158 tables), the 48 bytes two tables carry past their declared size, the words
   the loaders overwrite, and the gaps between stage entries. Then the Lua is written, run
   and built, and that build must equal the first, byte for byte, with the same
   fingerprint. On Endymion's disc (2026-11-18): 574 files, 484 distinct, all pass, as the
   Python reader's survey found before.
2. **The schema check in CI.** `effects.py check` keeps every field's offset and width
   equal to the converter's layout table, so the names cannot drift from what the game
   reads. The compiler's header is generated from the schema, so it cannot either.
3. **Made-up tables in CI.** `tests/effects/effects_tests.c` (in `tools/checks.sh`) builds
   tables with every command, record and stage type and any values their fields hold
   (floats of every bit pattern, NaN and denormals included), round-trips them through
   Lua and back twenty times, checks that garbage where the game does not read is
   ignored and a changed byte where it does is not, and checks the error cases (an
   unknown field, an out-of-range integer, a fraction, a float that is not finite, a kind
   given in a scene, a sub that is not the scene's, a misspelt constant, a board that is
   not nine by nine, a trim over bytes that are not zero).
4. **In the game** (`--check-scripts`, as for the enemy scripts): when a file is
   replaced, the port also converts the disc's file and compares the two buffers after
   byte-order conversion, stopping the run on a difference.
5. **The replay suite** ([regress.md](../regress.md)) with `--scripts` on against main:
   every capture and random-number trace must match. The effects draw random numbers,
   so a difference in order would show here even if a buffer check were wrong.
6. **Dolphin stays the oracle** for whether retail is right, as always.

## Step plan

Steps 1 to 3 build and test in a cloud session on made-up tables; their disc checks
run on the Mac.

| Step | What | Done when |
| --- | --- | --- |
| 0 | This design; the reader, the schema and its check; `docs/effect-scripts.md` | Done 2026-11-18: every file reads and round-trips on the Mac |
| 1 | Schema finishing: mark the frame fields, name the `control` bit. The C converter (disc to Lua) and compiler (Lua to bytes), generated header, `--extract-scripts` for `.std` and `.sst` | Done 2026-11-18: all 574 files (484 distinct) convert and pass byte identity on Endymion's disc (`effect_disc_check`, run in the Mac's Linux shell); the made-up tables pass in `tools/checks.sh`. The game's own `--extract-scripts` run waits for step 2's Mac build |
| 2 | The load hook for the three kinds, `--check-scripts` for them, and a check that the loaders take a table's size from its header | The replay suite matches main with `--scripts`; a soak with battles and `--check-scripts` reports no difference |
| 3 | The library (`retime`, `add`, `remove`, `scene:find`), the mods folder (shared with the enemy scripts), `docs/modding/effect-api.md` | A made-up mod that halves one spell's effect plays in a battle and is captured beside Dolphin's original |
| 4 | Names: trace the plain actions (`--trace-fn` on the dispatch with the actor's key), the `(FP)` group and the unnamed fields of the common commands; name the action constants | No `action(0x..)` left for the actions a party member uses |
| 5 | Hit frames: for each move, the frame its hit is decided (the hit-picking command's start, or the route the other 463 move scenes take, once traced), exported as a table for [live battles](realtime-combat.md) | Live battles read hit frames from it instead of guesses |
| Later | New moves (a new action-table record, a new scene, models from the model pipeline); stage boards as a battlefield editor | |

## Open questions

| Question | Recommendation |
| --- | --- |
| Should these load through Lua by default, like the enemy scripts will? | Yes, after step 2's soak: one path for retail and mods |
| FLAIREWING (no file on the disc uses it) swaps as 93 words in `battle_files.c`, so a mod that adds one would have its kind and slot halfwords exchanged on the host | Give it the common header's layout in step 2, before the hook can load one |
| How is a board written? Nine strings of `.` and `#` would read best, but scripts use no strings | Nine lists of nine numbers, with a constant per cell kind (`cell.open`, `cell.blocked`) once kinds 2 to 4 are traced; the converter lines them up so they still look like the board |
| One Lua file per disc file, even for the 59 command tables and 31 record tables that are byte copies of another? | Yes: the game loads them by name, and a mod may want one copy changed. The converter notes the copy in a comment |
| Where do the 463 move scenes without a hit-picking command decide their hit? | Trace it in step 5 (a single-target hit at the swing, or the battle code's own timer); live battles need it |
| `retime` for a whole move: does the character's motion speed (the record's `speed`) scale cleanly? | Measure in step 3 on the Mac against Dolphin's timing before offering it |
