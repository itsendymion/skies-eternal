# 0023: Script enemies in embedded Lua 5.4, converted from the player's own disc

Status: accepted (2026-11-18)

Endymion asked on 2026-11-17 to see how enemies are scripted and to convert "all of that
stuff to Lua or some other friendly format", the first piece of the moddable platform the
port is to become. [docs/design/enemy-scripts.md](../design/enemy-scripts.md) surveys
the formats and weighs the languages. On 2026-11-17 he chose Lua 5.4, and asked that
scripts never name things by quoted strings (`"Thunder of Fury"`).

**Decision:**

1. **Lua 5.4, the reference implementation, built in.** It is pinned as the submodule
   `extern/lua` (github.com/lua/lua, tag v5.4.9), bumped in its own commit like the
   other pins. `cmake/SkiesScripting.cmake` builds the core and the base, string,
   table, math and utf8 libraries as `skies_lua`. It builds without aurora, so the
   `units-only` preset compiles it and runs its tests.
2. **Sandboxed** (`src/features/scripting/scripting.c`). A script reaches no io, os,
   debug, package or coroutine library, no `load`, `loadfile`, `dofile`,
   `collectgarbage`, `string.dump`, `math.random` or `math.randomseed`. `require` reads
   only Lua source from the scripts folder, and precompiled chunks are refused. Each
   file runs in its own environment. Each call runs under an instruction limit (ten
   million), and the state under a memory limit (64 MB). Randomness reaches a script
   only through the game's own tests (`chance(51)`), which draw from the game's
   generator, so replays stay replays.
3. **Named constants, never strings.** Moves and spells are named through strict
   tables (`moves.rock_toss`, `spells.sacri`), each constant the record's number.
   `--extract-scripts` generates them from the player's executable. Reading a name that
   does not exist is an error when the file loads, giving the file, the line and the
   closest names. The converted scripts contain no strings at all: a record is
   identified by its id and the fingerprint of its disc program.
4. **One table defines the API.** `config/script_api.json` maps every Lua question,
   picker and action to the retail table entry it stands for (`lbl_802DFB10`,
   `lbl_802DFC28`, the command numbers). `tools/scripting/script_api.py` generates the
   header that the converter, the runtime binding and the checker read
   (`src/features/scripting/script_api_generated.h`), and the reference
   [docs/modding/enemy-api.md](../modding/enemy-api.md). `check` runs in
   `tools/checks.sh`. `--extract-scripts` compares every entry with the loaded tables
   before it converts anything.
5. **No retail bytes in git.** The repository holds the converter, the API, and made-up
   programs and scripts for the tests. Each player converts their own disc
   (`--extract-scripts <dir>` writes `<dir>/retail`).
6. **Exactness is proven, not assumed.** The converted Lua must ask the same
   questions in the same order and choose the same action as the disc's program on
   every path. The path checker (`program_check.c`) proves this for each program at
   extraction and again with `--verify-scripts`. The unit tests in `tools/checks.sh` run
   it on made-up programs, including deliberately wrong scripts it must catch.
   `--check-scripts` runs the real retail loop beside the Lua during play and stops at
   the first difference in the choice, the random-number state, or the member's flag
   word.
7. **Hooks at the retail interpreters, behind options.** `battle_ai_assign_enemy_command`
   and `ship_enemy_fill_play_record` ask the script first when `--scripts` is given, and
   the rest of each function stays the game's. The retail interpreters stay in the
   source for good: they play everything without a script, and they are
   `--check-scripts`' reference.

**Departures from the design**, settled while building it:

- A script is found by the **fingerprint of its record's program** (FNV-1a 64 of the
  program's bytes as on the disc), not by the record's address. The game copies an
  `.enp` block to `lbl_803036E8` when the field releases it, and the copy's records keep
  their fingerprint but not their address. A file-and-id key for mods that change one
  container's enemy comes with the mods folder (design step 5).
- The `source` table holds `id` and `program`, not the disc file's path. The output file
  mirrors the disc path, so the path never has to be a string in a script.
- Flag questions take bit numbers for both forms: `self.flag(15)` and
  `self.take_flag(8)` (bit 8, 0x100).
- `spells.x` and `moves.x` come from one table, the battle's action records
  `lbl_802AD440`, whose first 36 records are the spells. That is the table the command
  number indexes (`battle_move_targeting_code`).
- Ship battles (step 3, 2026-11-18): the hook is in `ship_enemy_fill_play_record`, the
  rule's one caller, rather than in `ship_ai_evaluate_rule`, so that a question can call
  `ship_ai_evaluate_rule` itself on a one-rule list of the hook's own and get exactly the
  disc's answer, with no copy of its tests. A rule file is found by the fingerprint of
  its rules, as an enemy program is. Ship scripts live in `ships/` and in a Lua state of
  their own (`guard()` and `magic()` mean other things on foot). The ship check is the
  design's round trip: the script is turned back into rules and compared with the file.
- Enemy stats (step 4, 2026-11-18) are a `stats = { ... }` table inside the enemy's
  `enemy { ... }` call, not fields beside `ai`, so that the stats are one table the
  shared tables codec (decision 0025, the `enemy` layout in `config/game_tables.json`)
  reads and writes, and a field name can never clash with the API. They are found by a
  second fingerprint, `source.record`, of the whole 0x20C-byte record: two records that
  share a program can differ in their stats. They are written over the record when it
  is loaded, before it is put into host order (`config_to_host`), so no reader of the
  record changes. A field the table leaves out keeps the disc's value. The proof is a
  byte round trip: every byte the table says is scrambled in a copy of the record, the
  table written back over it, and the copy compared with the disc's.
- Formations, encounter rates and event battles (step 4) are one call per block
  (`formations`, `encounter_rates`, `event_battles`), found by the fingerprint of the
  bytes they sit in, and written over the block before its byte swap, the same way.
- Mods (step 5, 2026-11-18) live in `<dir>/mods/<name>/` beside `<dir>/retail/`, in the
  order of `mods/load_order.txt` or by name. A mod file at a retail file's path replaces
  it (the last mod's); any other mod file loads after the retail files and replaces what
  they defined for the same fingerprint. Patches (`patch.enemy`, `patch.formations`,
  `patch.encounter_rates`, `patch.event_battles`) name their target by file and number
  through `files.<folder>.<name>` constants, not by fingerprint or quoted string, so a
  shared mod carries nothing from a disc. They resolve after every file has loaded and
  are written after the base table, in load order. A patch's `ai` replaces its program's
  ai: the game finds ai by program, and a per-record ai would need another lookup in the
  battle code for a case no mod has asked for yet.
- On by default (step 6, 2026-11-18), after sessions 21 to 37 replayed and soaked under
  `--check-scripts` with no difference. The folder is the port's own (SDL's preferences
  folder plus `scripts`), filled by an extraction on the first run, which takes about six
  seconds, instead of an offer to extract: there is nothing for the player to decide, and
  a failed extraction leaves the disc's programs playing. The extraction is checked as
  `--extract-scripts` is, and is redone when the converter version changes. The field
  scripts (decision 0024) stay behind `--scripts` until their own soaks. `--no-scripts`
  turns the default off.
- The path checker covers loops completely instead of to a fixed depth. It stops a path
  where the disc program and the Lua meet again at a pair of steps they met on another
  path, so it walks the finite product of the two instead of the endless paths.

**Consequences:** with `--scripts`, the enemy decisions on foot and in ship battles, the
enemies' stats and the tables around them run through Lua, and mods change them
(design steps 0 to 5), by default since step 6.
The questions about the actor's +0x10 word were named in step 7 (2026-11-18) from their
setters (`battle_action_object_advance`, `battle_command_magic_and_smove`,
`battle_effect_damage_member`, the round reset `battle_round_begin`) and watches of the word
on the Mac: `self.flag(0)` is `self.hurt_this_round()`, `self.take_flag(8)` is
`self.take_charged()`, and so on ([modding/enemy-api.md](../modding/enemy-api.md)). The old
names stay working as aliases (`aliases` in `config/script_api.json`), as decision 0022 keeps
old function names findable.
