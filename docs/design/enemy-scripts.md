# Enemy scripts in Lua (design)

Status: **steps 0 to 6 built, step 7 mostly** (2026-11-18; step 6: scripts on by default,
converted on the first run, after every recorded session held under `--check-scripts`;
step 7: the +0x10 word's questions named, old names kept as aliases; the enemy ships and
the move table became tables in decision 0025; the event rows' `event_04` and `event_05`
are still unnamed): the runtime, both converters, their checks,
`--extract-scripts`, `--verify-scripts`, `--scripts` and `--check-scripts`, on foot and in
ship battles, each enemy's stats and drops, the formations, encounter rates and event
battles, and the mods folder with load order, patches and a made-up example mod
([modding/enemy-scripts.md](../modding/enemy-scripts.md)), are on main (decision [0023](../decisions/0023-scripting-language.md); how
to use them in [docs/enemy-scripts.md](../enemy-scripts.md)). Endymion chose Lua 5.4 and
asked for no string references on 2026-11-17. The departures from this design that
building it settled are listed in decision 0023; the examples below show the converters'
actual output for the on-foot program (the ship form is in docs/enemy-scripts.md).
Asked for by Endymion on 2026-11-17, after the
ship-battle rule files turned out to have been read byte-swapped
([lessons-learned.md](../lessons-learned.md), "Disc data"): "I'd love to see the script
format for enemies. As part of this we should be converting all of that stuff to Lua or
some other friendly format." It is the first concrete piece of the moddable platform he wants the
port to become ([architecture-plan.md](../architecture-plan.md) lists modding among the
deep features: "round-trip converters and overridable tables are the mod surface").

Nothing here changes game code. This file is the survey of how enemies are scripted
today, the choice of language, how scripts reach a player's machine without any retail
byte in this repository, how the converted scripts are proven to play exactly as the
disc's, and a step plan. The implementation is a separate thread's work.

Where the facts come from: the formats are read from the port's sources
(`src/formats/battle_data.c`, `src/game/battle/board_ai.c`,
`src/game/battle/ai_predicates.c`, `src/game/shipbattle/ship_turns.c`) and the decomp's
notes. The counts were measured on the Mac on 2026-11-17/18 by a throwaway decoder run
over the extracted disc; only counts are written here. **Every script in this file is
made up** to show the shape. A script decoded from the disc is retail data and never goes
in git.

## The short version

- **Enemies are scripted in two small formats, and both convert completely.** On foot,
  each enemy record ends in a decision program of up to 64 six-byte steps. In ship
  battles, each route has a rule file with one rule per round. A prototype decoder
  turned every one of the disc's 736 on-foot records and 63 rule files into structured
  text with nothing left unrecognised.
- **Lua 5.4, embedded, sandboxed.** The scripts are ordinary Lua functions that call a
  small API (`chance(51)`, `self.hp_at_most(1/4)`, `attack(target.random_party())`).
  The API functions are the game's own test and target functions, so a converted script
  asks the same questions in the same order and draws the same random numbers.
- **No retail bytes in git.** The port converts the player's own disc into Lua on their
  machine (`--extract-scripts`). The repository holds the converter, the API and
  made-up test scripts.
- **Exactness is proven three ways**: by enumerating every path through each converted
  script against the disc's program at extraction time, by running the retail
  interpreter in the shadow of the Lua one during soak tests, and by the replay suite,
  whose random-number traces must not move.
- **The same converter gives the data around the scripts** (stats, drops, formations,
  encounter rates) as Lua tables that round-trip to the disc's bytes, which is what the
  first mods will actually edit.
- Field and event scripts (`.sct`, which also set up each ship-battle turn) and the
  battle effect scripts (`.std`) are bigger languages. They are surveyed here and left
  to their own designs.

## How enemies are scripted today

| # | What | Where it lives | Shape | In this design |
| --- | --- | --- | --- | --- |
| 1 | On-foot AI program | The last 0x180 bytes of each 0x20C-byte enemy record | 64 steps of `{kind, index, next}` | Converted to Lua functions |
| 2 | Ship-battle AI rules | `field/rNNNa.tec`, one file per ship-battle route | Rows of four 0x14-byte rules, one per round | Converted to Lua functions |
| 3 | Enemy stats and drops | The first 0x8A bytes of the same enemy record | Fixed fields | Lua table, byte round trip |
| 4 | Formations | A field map's `.enp`, +0x2A0 | 10-byte rows `{id, group, enemies[8]}` | Lua table, byte round trip |
| 5 | Encounter rates | A field map's `.ect` | Eight 0x84-byte route records | Lua table, byte round trip |
| 6 | Event battle rows | `battle/epevent.evp`, +0x640 | 0x25-byte rows: a group and twelve `{kind, s8, s8}` | Lua table, byte round trip; meaning still to trace |
| 7 | The tests and target pickers the programs call | Code: 70 tests (`lbl_802DFB10`), 25 pickers (`lbl_802DFC28`) | C functions | Stay C; become the Lua API |
| 8 | Enemy moves and their names | The executable: `lbl_802AD440`, 0x24-byte records | 36 spells, then the enemy specials | Read at extraction, so scripts name moves |
| 9 | Enemy ships and their weapons | The executable (`lbl_802D6934`) | Fixed records | Later step; not decoded here |
| 10 | Ship-battle turn setup | The route's field script (`.sct`) | Script commands (`ship_script_place_enemy_action`, `ship_script_publish_parameter_record`) | Part of the field script language; own design |
| 11 | How a move looks | Effect scripts (`.std`), 438 files | Named commands (`MOT PLAY(FP)`, `SE REQUEST`) | Own design: [effect-scripts.md](effect-scripts.md) |

Rows 1 and 2 are the decisions an enemy makes, and they are the subject of this file.

### 1. The on-foot program

Each enemy record (`SkiesEnemyConfig` in `src/game/include/battle_data.h`) holds, from
+0x8A, 64 steps of three s16: `{kind, index, next}`. `battle_ai_assign_enemy_command`
(0x8008A424) runs it for each enemy once the party's commands are locked in
([battles.md](../game/battles.md)):

- **kind 0, a test.** Call test number `index` from `lbl_802DFB10`. If it passes, go to
  step `next` (steps are numbered from 1); otherwise go to the following step.
- **kind 1, a choice.** Take command `index` with target picker `next` from
  `lbl_802DFC28` (-1 is the enemy itself). The program ends.
- Anything else is the retail error loop. Unused steps are `{-1, -1, -1}`.

The command number then becomes the slot's action: 550 a weapon attack, 551 guard, 552
run, 500 and up a spell (500 + the spell's number), and anything below 500 an enemy
special (move record `index + 36` of `lbl_802AD440`, whose first 36 records are the
spells; `battle_move_targeting_code`, 0x80078478). An enemy with status flag 0x800 skips
its program and attacks a target picked from either side.

A made-up program, as the bytes hold it:

```
 1 (0, 11, 4)     round is 1?            yes: step 4
 2 (0,  2, 6)     HP at most a quarter?  yes: step 6
 3 (0, 30, 4)     always                      step 4
 4 (0, 25, 7)     51 in 100?             yes: step 7
 5 (1, 12, 2)     special 12 on a random party member
 6 (1, 551, -1)   guard
 7 (1, 550, 4)    attack the party member with the least HP
```

**The 70 tests** sit in `lbl_802DFB10` in the reverse of their address order (the
decomp's notes give 43 of the numbers; the rest were confirmed against the table in the
executable):

| Numbers | What they test |
| --- | --- |
| 0 to 3 | The enemy's own HP: full, at most a half, a quarter, a tenth |
| 6 to 10 | Distance to the party: everyone farther than 30 or 45, someone at least 30 or 45 away |
| 11 to 15, 37 | The round is 1, 2, 3, 4 or 8, or at least 5 |
| 16 | The enemy has status bit 0x200 |
| 17, 54, 66 | The enemy is the last one; at most three enemies; exactly three |
| 18 to 20 | The party's Spirit is full, at most half, at most a quarter |
| 21 to 29 | A random chance: 11, 21, ... 91 in 100 |
| 30 | Always |
| 38, 39 | Some enemy is at or below half, or a quarter, of its HP |
| 44, 45 | Vyse's level is at least 4, or 8, above the enemy's |
| 56 to 58 | Everyone, or someone, in the party has a status bit |
| 62 to 65 | One, two, three or four party members are present |
| 69 | There is room to summon another enemy |
| 4, 5, 31 to 36, 42, 43, 46, 47, 49, 50 | A bit of the enemy's +0x10 word is set (what sets them is not known yet) |
| 40, 41, 48, 51 to 53, 55, 67, 68 | The same word's bit 0x100, 0x2000 or 0x20000 is set, and clear it |
| 59 to 61 | Three tests of halfwords in the party's and the enemy's records, not yet understood |

Tests 40, 41, 51, 52, 55 and 67 are six copies of one function, and 48 and 53 two copies
of another.

**The 25 target pickers** are in `lbl_802DFC28`, also in reverse address order: the
default pick, any party member, a random one, the one with the most or least HP, the one
with the best attack or magic, a random one without a given status (seven of these),
Aika if she can be picked, a forced target; and on the enemy's side a random enemy, the
one with the most or least HP, the best magic, magic defence or Quick.

**Where the records are.** The same 0x20C-byte record appears in four containers:
`battle/ecinitNNN.dat` and `ebinitNNN.dat` (one record each, 245 files),
`battle/epevent.evp` (a table of up to 0xC8), each field map's `.enp` (a table of up to
0x54) and the world map's `a099a_ep.enp` (an archive of `.enp` blocks).

| Measured on the disc | |
| --- | --- |
| Enemy records, all containers | 736 |
| Different programs among them | 183 |
| Records whose program has a loop (a jump back to a step it can reach again) | 58, most in `epevent.evp` |
| Records with steps no path reaches | 2 |
| Tests in use | 65 of 70 (3, 6, 7, 8 and 10 are never used) |
| Target pickers in use | 23 of 25 |
| Enemy numbers whose copies differ between containers | 11 |

The last row matters for naming: a record is identified by its container and its number,
not by its number alone.

### 2. The ship-battle rules

`ship_route_file_load` (0x8015C644) loads `field/r%03d%c.tec` for a ship-battle route.
The file is rows of four 0x14-byte rules, one row per turn and one rule per round, all
s16, ending in `{-2, -2}`:

```
+0x00 test      +0x02 value      +0x04 play if it passes      +0x0C play if it fails
```

A play is `{kind, weapon unit, skill, rounds ahead}`: kind 0 a cannon from that weapon
unit of the enemy ship, 1 magic, 2 focus, 3 guard, and anything else no card at all.
`ship_ai_evaluate_rule` (0x80145844) picks the play and `ship_enemy_fill_play_record`
(0x80143734) turns it into the enemy's card for the round.

| Test | Passes when | Uses on the disc |
| --- | --- | --- |
| -1 | always | 758 |
| 0 | the first side's hull is at most `value` per cent | 66 |
| 1 | the second side's hull is at most `value` per cent | 75 |
| 2 | the party's level is at most `value` | 1 |
| 3 | a random number from 0 to 99 is at most `value` | 545 |
| 4 | the round before this one holds a special entry of the kind `value` names | 29 |
| 5 | this round's card is of the kind `value` names (cannon, magic, focus, guard) | 8 |
| 6 | some round's card carries effect code 0x68 | 2 |
| 7 | some round's card is in state 3 | 4 |
| 8 | at least three cannon shots land on this round | 0 |
| 9 | this round's card is in state 3, or at least two cannon shots land on it | 15 |

Tests 0 and 1 read the two side records of the battle table (+0x20 and +0x24); the
enemy's own record is the second. Tests 4 to 9 are read from the code and have not been
watched in a run. One rule on the disc has test number 30, which no case handles, so it
always takes its fail play.

The 63 files hold from one turn to nineteen. What the game does on a turn past the last
row is not traced yet, and the converter does not need to know: it keeps the rows.

A made-up row:

```
(-1, 0,   0, 1, -1, 0,   0, 1, -1, 0)      always: cannon, unit 1
( 3, 50,  0, 2, -1, 2,   2, -1, -1, 0)     50%: cannon unit 2 landing two rounds on; else focus
( 1, 30,  1, -1, 14, 0,  3, -1, -1, 0)     own hull at most 30%: magic 14; else guard
(-1, 0,   0, 0, -1, 0,   0, 0, -1, 0)      always: cannon, unit 0
```

### The other formats, briefly

- **Stats, drops, formations, rates** (rows 3 to 5) are fixed tables whose fields
  `src/formats/battle_data.c` already lists. They need no language, only names.
- **Event rows** (row 6): `battle_setup_members_and_formation` reads a 0x25-byte row
  for an event battle. Which battles have scripted turns, and how the rows connect to
  the "bit" tests above, is the open question in [battles.md](../game/battles.md).
- **Field scripts** (row 10) are the game's general scripting language: 258 `.sct`
  files, 0x10A opcodes, expressions, jumps and message frames
  (`src/formats/script_data.c`). A ship battle's turns (each round's length, damage
  factors and the enemy's telegraphed action) are published by its route's script
  through two of those opcodes. Converting `.sct` is the larger half of "all of that
  stuff", and Lua's coroutines suit a language whose commands wait for ticks. It gets
  its own design once this one has proven the pipeline on the small formats.
- **Effect scripts** (row 11) say how a move looks, not what an enemy decides.

## The language

**Recommendation: Lua 5.4, the reference implementation, built into the port.**

| Option | For | Against |
| --- | --- | --- |
| **Lua 5.4** | About 30,000 lines of portable C under the MIT licence, so it builds on every target (macOS, Windows, Android, Linux) with no dependency. The language most game mods are written in. Tables serve as the data format too, so stats and scripts share one syntax. Integers and floats are separate types. Coroutines fit the field scripts later. Easy to sandbox: a script sees only what the host hands it. | Indices start at 1. No static types. |
| Luau | Lua with optional types and a sandbox by design | A C++ build and its own dialect; less tooling outside its home |
| LuaJIT | Fast | Speed is not needed (an enemy decides once a round); a 5.1 dialect; a JIT is one more thing to differ between machines |
| Data only (JSON, TOML, YAML) | Nothing to execute; simple to validate | A program with loops and shared blocks written as data is the retail format with quotation marks. Fine for stats, wrong for decisions, and then there are two formats |
| A language of our own | Fits exactly | A parser, an editor mode, documentation and error messages to write and keep |
| Wren, Squirrel, AngelScript, JavaScript (QuickJS) | Each is a capable embedded language | Smaller communities or larger runtimes, and nothing these scripts need that Lua lacks |
| Native plug-ins (C) | Full power | One build per platform, and no safety at all |

Rules for the embedded Lua, so that a script cannot make two machines play differently
or reach outside the game:

- Scripts get `string`, `table` and `math` without `math.random` and
  `math.randomseed`. No `io`, `os`, `debug` or `package`; `require` is replaced by a
  loader that reads only from the script folders; precompiled chunks are refused.
- Randomness comes only from the API (`chance`, `roll`), which draws from the game's
  generator (`game_rand`), so a replay stays a replay.
- A script runs on the game thread, inside the call that asks it for a decision. An
  instruction limit per call and a memory limit stop a runaway script; either one is an
  error (below).
- Lua is pinned as a submodule under `extern/`, and bumping it is its own commit like
  the other pins.

## What a script looks like

The made-up on-foot program above, as the converter would write it:

```lua
-- Converted from field/a000a_ep.enp, enemy 12. Edit a copy in a mod folder, not this file.
enemy {
  source = { id = 12, program = 0x6C1F0E5A93B2D407 },

  ai = function(self, battle, party, enemies)
    local step4

    step4 = function()
      if chance(51) then return attack(target.party_least_hp()) end
      return move(moves.rock_toss, target.random_party())
    end

    if battle.round_is(1) then return step4() end
    if self.hp_at_most(1/4) then return guard() end
    return step4()
  end,
}
```

The rules the converter follows, which are also what makes its output checkable:

- A test step becomes `if <test> then <what its jump leads to> end` followed by what
  the next step leads to. A step that is always true disappears into its target.
- A choice becomes `return <action>(<target>)`: `attack`, `guard`, `run`,
  `magic(spells.<name>, <target>)` or `move(moves.<name>, <target>)`.
- A step reached from more than one place becomes a local function named after its
  step number, declared before use so that loops work. Calls to it are tail calls, so a
  program that loops until a roll passes does not grow the stack.
- A test whose meaning is unknown keeps a mechanical name (`self.flag(15)`,
  `self.take_flag(8)`), as the port's own function names do (decision 0022), and
  is renamed, with the old name kept as an alias, when a trace explains it.

**No string references** (Endymion, 2026-11-17). A script never names a move, a spell,
an element, an item or an enemy with a quoted string. It uses a constant from a table
the game provides: `moves.rock_toss`, `spells.sacri`, `element.green`, `items.sacri_crystal`.

- The tables are generated at extraction from the player's own executable (the move
  table `lbl_802AD440`, the spell table `lbl_802C4BF0` and the item tables), one Lua
  file each under `scripts/retail/names/`. Each constant is the record's number, so
  `move(moves.rock_toss, ...)` and `move(48, ...)` are the same call. The names are the
  disc's, so these files are never committed either; the made-up tests carry their own.
- A name is the game's own text in lower case with punctuation dropped and spaces as
  underscores. Where two records share a name (the disc has many "Call Allies", one
  per enemy that is called) or have none, the record's number is appended:
  `moves.call_allies_29`.
- The tables are strict: reading a name that does not exist is an error when the script
  loads, with the file and line and the closest names that do exist. A misspelling can
  never turn into "no move" in the middle of a battle, and an editor can complete the
  names from the generated files.
- A mod that adds a move, once moves can be added, adds its constant to the same table
  under its own prefix, so two mods cannot claim one name.

A mod is free to write anything Lua allows inside `ai`: its own helpers, arithmetic on
HP, a table of phases. Only the converter is held to the plain shape above.

The made-up ship row:

```lua
ship_ai {
  source = { file = "field/r599a.tec" },

  turns = {
    {
      cannon(1),
      function(b) if roll(50) then return cannon(2, { lands_in = 2 }) end return focus() end,
      function(b) if b.enemy_hull_at_most(30) then return magic(spells.sacri) end return guard() end,
      cannon(0),
    },
  },
}
```

A round is either a play or a function that returns one. A rule whose test is "always"
is written as the bare play. `nothing()` is the play with no card, and `raw_rule{...}`
holds any rule the converter has no words for (the test-30 rule), so that no file fails
to convert.

Stats and the other tables are plain fields beside `ai`:

```lua
enemy {
  source = { file = "field/a000a_ep.enp", id = 12 },
  size = { 1, 1 }, element = element.green, rank = 5,
  hp = 180, exp = 22, gold = 40,
  resistances = { 10, 10, 10, 10, 10, 10, ... },
  drops = { { chance = 30, 0x0F2, 1 }, ... },
  ai = function(self, battle, party, enemies) ... end,
}
```

Every field of the record has a place, including the ones nothing reads, so a table
converts back to the record's exact bytes.

### The API is a table in the repository

`config/script_api.json` lists every Lua name with the retail table and index, or the
function, it stands for, citing the function's marker:

```json
{ "lua": "self.hp_at_most(1/4)", "table": "lbl_802DFB10", "index": 2,
  "function": "battle_ai_hp_at_most_quarter", "address": "0x8008B97C" }
```

The converter, the runtime binding and the checker are all generated from or driven by
this one file, so they cannot disagree about what a name means. It also records which
indices are copies of one function (40, 41, 51, 52, 55, 67), which is why those share a
name.

## Where scripts live, and how they get there

Nothing converted from a disc is ever committed. The split:

| In git | On the player's machine only |
| --- | --- |
| The Lua runtime (submodule) and the binding (`src/features/scripting/`) | `<user data>/scripts/retail/`: the player's disc, converted |
| The converter and checker (`src/formats/`, beside the byte-order converters that already walk these files) | `<user data>/mods/<name>/scripts/`: mods the player installed |
| `config/script_api.json` | |
| Made-up scripts for tests, and a made-up example mod | |
| `docs/modding/`: the API reference, written by hand and generated from the table | |

**Extraction.** `skies-eternal --disc <image> --extract-scripts [<dir>]` reads the disc
the way the game does (the loader, the AKLZ decoder and the converters in
`src/formats/battle_data.c` are already in the binary; `--check-converters` is the
precedent), writes one Lua file per disc file, checks each one (next section) and
exits. The output mirrors the disc: `field/a000a_ep.lua` holds that map's enemies,
formations and, from the `.ect`, rates; `battle/ebinit013.lua` one boss; `field/r530a.lua`
one ship battle's rules. A launcher or installer runs it once; the game offers to run
it when it finds no retail scripts or finds them made by an older converter (the folder
records the converter's version and a hash of the disc's executable).

**Loading.** With `--scripts` (and later by default), when a disc file of a converted
format finishes loading, the port looks for its Lua file: first in each enabled mod, in
the order the player set, then in `scripts/retail/`. A mod's file replaces the retail
one for that disc file; within it, each enemy is still keyed by number, and an enemy the
mod leaves out keeps its disc record. A mod may also carry a patch file that changes
single fields (`patch("field/a000a_ep", 12, { hp = 400 })`), so two mods touching
different enemies of one map do not collide.

**In memory nothing changes shape.** The enemy record stays the 0x20C-byte retail
layout the battle code reads. A script's stat fields are written into the loaded record
after the byte-order conversion; its `ai` function is kept in the Lua state and looked
up by the record's address when the battle asks for a decision.

**The two hooks**, both where the retail interpreters start:

- `battle_ai_assign_enemy_command`: if the member's record has a Lua `ai`, call it in
  place of the step loop. It returns a command number and a picker; the rest of the
  function (running the picker, mapping 550 to an attack and so on) is unchanged.
- `ship_ai_evaluate_rule`: if the route has Lua rules, call the round's entry and
  return its play in place of the rule's.

Each hook is a departure from the decomp's behaviour only when a script is present, and
is gated by the option, like the other features under `src/features/`.

**Errors.** A file that fails to load is reported with its path and line, and the disc's
own record is used. An `ai` that raises an error, returns something that is not an
action, or hits the instruction limit is reported once and that enemy falls back to its
disc program for the rest of the battle. A mod can break itself, not the game.

## Proving the scripts play as the disc does

The claim to prove: with the converted scripts, every enemy makes the choice the disc's
program would have made, having called the same tests in the same order. The order
matters as much as the answer, because tests draw random numbers and some clear a bit
as they read it.

**1. Path enumeration, at extraction.** Both the disc's program and the converted
function are decision procedures over the answers of the API calls. The checker runs
each of them against a stub API that answers from a script of yes and no, and walks
every combination depth first, recording the calls made (which test, in which order)
and the final action. The two recordings must be identical for every path. For the
loop-free programs (678 of 736) that is a complete proof. For the 58 with loops the
paths are followed to a fixed depth (256 calls), which covers every loop many times
over. This needs no game state and no disc at test time, so the same checker runs in
CI on the made-up programs, including ones written to be awkward: loops, steps reached
twice, a jump to an unused step.

The ship rules have no control flow beyond one test each, so their check is simpler:
convert the rows to Lua, compile the Lua back to rows, and compare the bytes.

**2. Byte round trip, for everything that is a table.** Stats, drops, formations, rates
and event rows convert to Lua and back to the file's exact bytes. The on-foot programs
are compared in a normal form instead of byte for byte (reachable steps only, numbered
in the order a walk meets them, copies of one test folded together), because the Lua
does not keep which of six identical test functions a step named or where an unreachable
step sat. `--extract-scripts` refuses to install a file that fails either check and
says which.

**3. The retail interpreter in the shadow** (`--check-scripts`, for soaks). Each time
an enemy decides, the port saves the random-number state and the member's bit word,
runs the disc's program, restores them, runs the Lua, and compares the command, the
picker and the random-number state afterwards. A difference stops the run with both
traces. The retail interpreters stay in the source for good: they are the decomp's
functions and this check's reference.

**4. The replay suite** ([regress.md](../regress.md)). A build with the scripts on is
recorded against main with them off; every random-number trace, capture and card file
must match. The sessions with battles and ship battles in them are the ones that
count, and the ship-battle Dolphin comparisons now under way give known-good enemy
moves to compare against.

**5. Dolphin stays the oracle for whether retail is right.** These checks prove the
Lua equals the disc's program as the port reads it. They would not have caught the
byte-swapped rule files; comparing enemy moves with Dolphin over a long fight
([soak-tests.md](../soak-tests.md)) is what catches that kind of mistake.

## Step plan

Each step ends with something that runs and is checked. Steps 1 to 4 need the Mac only
for the checks against the disc; the converter, checker and runtime build under the
`units-only` preset and test on made-up programs in a cloud session.

| Step | What | Done when |
| --- | --- | --- |
| 0 | Decision record (0023: scripting language). Lua 5.4 as a submodule, built into the port. `src/features/scripting/`: the sandboxed state, the loader, the error reporting, `--scripts <dir>`. | A made-up script loads and a syntax error is reported with its line; `tools/checks.sh` passes |
| 1 | `config/script_api.json` for the 70 tests, 25 pickers and the actions. The on-foot converter and the path-enumeration checker. `--extract-scripts` for the enemy records. | All 736 records convert and pass the check on the Mac; the made-up programs pass in CI |
| 2 | The on-foot hook, and `--check-scripts`. | The replay suite matches main with `--scripts` on; a soak with `--check-scripts` reports no difference |
| 3 | The same for the 63 ship rule files (converter, byte round trip, hook, shadow check). | All 63 round-trip; the ship-battle replays match |
| 4 | Stats, drops, formations, rates and event rows as tables, with the byte round trip, and stat fields applied to the loaded record. | Every file round-trips; a made-up mod that doubles one enemy's HP shows it in a battle |
| 5 | The mods folder, load order and patch files; `docs/modding/enemy-scripts.md`; an example mod (a made-up boss pattern on an existing enemy). | Endymion plays the example mod |
| 6 | Scripts on by default once steps 2 and 3 have held through a soak of each recorded session; the offer to extract on first run. | A fresh install plays through Lua with no flag |
| 7 | Names: trace the bit tests (the trace build, `--trace-fn`) and the event rows, and rename them in the API. Enemy ships, weapons and the move table from the executable as tables. | The mechanical names are gone from a fresh extraction |
| Later | Field scripts (`.sct`, [field-scripts.md](field-scripts.md)) and effect scripts (`.std`): their own design docs, on the same pipeline. | |

## Open questions

| Question | Recommendation |
| --- | --- |
| Lua 5.4, or one of the alternatives? | Decided: Lua 5.4 (Endymion, 2026-11-17) |
| Should retail enemies run through Lua by default, or only modded ones? | By default, after step 6's soaks. One path for retail and mods means mods run on the path that is tested every day; the shadow check keeps it honest |
| One Lua file per disc file, or one per enemy shared across maps? | Per disc file to start, because copies of an enemy differ between containers for 11 numbers and the round trip is per file. A mod's patch file gives the "change this enemy everywhere" case |
| How much of a move should a script be able to change? | Only which move and which target, at first. New moves need the effect scripts, which is the later design |
| What does a new enemy (a new number) need? | A model, motions, a move list and a place in a formation. The script side is ready after step 4; the asset side belongs with the model pipeline in [world-map-scale.md](world-map-scale.md) |
| Where does real-time combat ask its questions? | The same `ai` function can be asked "what now" by [live battles](realtime-combat.md) when an enemy is free to act, which is a reason to keep it a function of the battle's state and not of the turn |
