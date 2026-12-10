# 0028: Battle effect files as Lua tables, built back to the retail bytes

Status: accepted (2026-11-18)

Endymion asked on 2026-11-18 to open up all of the game's data formats for modding ("let's
do all of them"). This one covers the battle's effect files: the command tables
(`bchara/%s0.STD`, `common.std`, `damage.std`) that stage every spell, S-move, enemy
special, hit reaction and system effect, the characters' action record tables
(`bchara/%s.STD`, `field/mb*.std`) and the battlefield stage archives (`battle/sNNN.sst`).
The design is [docs/design/effect-scripts.md](../design/effect-scripts.md), the format
reference [docs/effect-scripts.md](../effect-scripts.md). It follows decision 0023's
conventions: Lua 5.4 in the same sandbox, named constants instead of quoted strings, data
extracted from the player's own disc, no retail bytes in git.

**Decision:**

1. **Tables, not programs.** An effect file is data: lists of commands with start and end
   frames, no control flow. Its Lua form is a table built with constructors
   (`effects { scene(move(40)) { putmodel { start = 12, ... } } }`), and the port builds
   it back into the retail big-endian bytes the battle code already reads. The
   interpreter does not change. Endymion chose this on 2026-11-18 over plain data files
   (JSON or TOML): Lua lets a mod compute its tables and share helpers (`retime`), and
   uses the sandbox, constants and error reporting the enemy scripts already have.
2. **One schema names every field.** `config/effect_commands.json` gives each of the 110
   command types, 11 stage types and the action record its fields' names, offsets and
   types; `tools/effects/effects.py check` holds it to `src/formats/battle_files.c`'s
   layout table, and `generate` writes the header the C reader and compiler use
   (`src/formats/effect_schema_generated.h`). A field nobody has traced keeps a
   mechanical name (`field_3c`), as unknown functions keep their address.
3. **Only payloads are data; layout is derived.** The reader keeps each payload as its
   retail bytes; headers, entries, offsets, sizes and end markers are rebuilt the way
   every file on the disc lays them out. What the bytes hold that no field covers keeps a
   name in the Lua (`board`, `tail`, `trim`), so nothing the game reads is lost.
4. **Exactness is byte identity over what the game reads.** A converted file is written
   only when the disc's file builds back to the same bytes in everything the game reads
   (not the alignment pads, the words the loaders overwrite, or the gaps between stage
   entries) and its Lua builds to that same build. On Endymion's disc every file passes
   (574 files, 484 distinct, 2026-11-18).
5. **Numbers stay numbers until traced.** Scene keys (`move(n)`, `enemy_move(n)`,
   `system(n)`, `action(k)`), model ids and sound numbers are written as numbers; named
   constants come when a trace shows what a number means (decision 0022's rule). The one
   named bit so far is `control.abortable` (0x2000).

**Consequences:** the converted files live under `<scripts dir>/retail/effects/`, made by
`--extract-scripts` and checked by `--verify-scripts`; `tests/effects/effect_disc_check`
runs the same conversion on an extracted disc without the game. The load hook that plays
them (step 2) passes them through the same reader before `skies_battle_std_to_host` and
`skies_battle_stage_commands_to_host`, so a mod changes data, never code.
