# Field scripts in Lua (design)

Status: **accepted** (2026-11-18): Endymion chose A, compiling to the game's bytecode
(decision [0024](../decisions/0024-field-scripts-compile-to-bytecode.md)). Steps 0 to 4 are
built (2026-11-18): the API table, the decompiler, compiler and normal-form check, the
extraction (all 258 scripts on the USA disc compile back to equal normal forms) and the
hook under `--scripts`. In the game (macOS release build, 2026-11-18): `--extract-scripts` and
`--verify-scripts` pass for all 258 scripts; the replay suite with `--scripts` compares PASS
against main 7e27658 (every session's scripts loaded from `events/*.lua`); and an edited
line in a text table showed in the opening's message box. The language as built is in
[docs/modding/field-scripts.md](../modding/field-scripts.md); where it differs from the
sketches below, that page is right. Steps 5 to 7 are not started.

Endymion asked on 2026-11-18 to open up every game data format for modding, field scripts
first ("let's do all of them"). The enemy AI went first and set the rules this design
keeps ([enemy-scripts.md](enemy-scripts.md), decision
[0023](../decisions/0023-scripting-language.md)): Lua 5.4, named constants and never
quoted-string references, scripts extracted from the player's own disc, no retail byte in
git, and automated proof that the converted form plays exactly as the original.

**Every script in this file is made up.**

## The short version

- **The field scripts are a real programming language**: 258 files, 469,517
  instructions, 219 opcodes in use, expressions over flags and variables, calls, jumps,
  waits, commands that run in parallel, and 25,347 lines of text. The port already
  decodes all of it, and the static check finds nothing wrong beyond the two retail
  jumps it already knew.
- **Recommendation: Lua as the scripts' source, compiled to the game's own bytecode at
  load.** A converted script is readable Lua (functions, `if`, `while`, named
  constants), in a subset the port compiles back to the instruction words the retail
  interpreter runs. The game keeps running the interpreter it has, so timing, waits and
  saves stay exactly as they are, and the conversion is proven per file at extraction by
  compiling the Lua back and comparing with the disc.
- **Full Lua for mods comes through one door**: a port-added command that calls a Lua
  function in the enemy scripts' sandbox, for logic the bytecode cannot express.
- **Text lives apart from code**, one text table per script and language, keyed by the
  message's name: the base for translation tools, a dialogue log and name tags.
- **One hook**: `field_script_load`, where a disc script is replaced by the compiled Lua
  before the byte-order conversion. Nothing else in the field code changes.

## What has to be kept

How the game runs a script ([docs/field-scripts.md](../field-scripts.md) has the
format):

- **One cursor, one command a tick.** `field_script_runtime_tick` parses the next command
  when nothing blocking is running. A command that finishes at once ends that tick's
  parsing unless it is chained; one that has to wait becomes a task that is ticked
  until it is done.
- **Chaining.** The 0xD marker (87,634 instructions) or a descriptor flag lets the next
  command start on the same tick: the camera, a walk and a line start together.
- **Delayed commands.** `register_payload` queues one instruction to run a number of
  ticks later (9,701 uses), mostly to change a face partway through a line.
- **Entries started from outside**: `init`, `loop`, the talk scripts `M03000` to
  `M06999` (with their condition frame), and the event cuts' messages and entries,
  found by name.
- **Floats.** Every value is an `f32`; comparisons on variable 0xF use 16 bits; `&`,
  `|` and `%` convert to `u32`. The bottom of the expression stack is the result.

A cutscene that is one tick late is a visible bug (a line before its camera, a face
after its line), and the replay suite would catch it, but only on the routes it records.
That decides the recommendation below.

## Two ways to run Lua

| | A. Compile to bytecode (recommended) | B. Run Lua live |
| --- | --- | --- |
| What runs | The retail interpreter, on bytecode compiled from the Lua at load | A coroutine per script; each command is an API call that drives the retail handler |
| Timing, chaining, delays, waits | Unchanged by construction | Re-implemented by a scheduler that must match the tick rules above for all 219 opcodes |
| Proof for the disc's scripts | Compile the converted Lua and compare with the disc's instructions, for every file, at extraction; no run needed | Record the commands each tick in both and compare over replays: only the paths a replay takes |
| What a mod can write | The subset: entries, calls, `if`/`while`/`goto`, flags and variables, every command; full Lua only through the escape command | Any Lua |
| Errors | At load, with file and line | At load, and at run time inside a cutscene |
| Saves | Unchanged (flags and variables are the game's) | Unchanged, but a script suspended mid-coroutine cannot be saved where the game saves mid-script |

A is a compiler and a decompiler, both small and both testable without a disc. B is a
second interpreter for a language whose rules took the port a long time to get right.
A gives up "any Lua inside a cutscene", which the escape command gives back where it is
needed.

## What a converted script looks like

`events/me013a.lua`, made up (the folder is `events/`, since `field/` holds the enemy
scripts of the field's `.enp` files):

```lua
-- Converted from field/me013a.sct by skies-eternal 0.1 (do not commit: retail data)
local text = require "text/me013a"

function init()
  set(flags.f043F)
  if flag(flags.f0509) == 0 then
    set(flags.f0509)
  end
  sound_setup()
end

-- Object 3026's talk script (Gordo), available while flag 0x400 is set.
function M03026()
  available(flag(flags.f0400) == 1)
  face(obj.o3026, 2)
  say(text.Ms001, none)
  later(70, function() face(party.vyse, 1) end)  -- register_payload: 70 ticks on
  go.route_command_kind1(0, 120, 0, -40, 0)       -- chained: the next command starts this tick
  say(text.Ms002, 1)
  var.v55 = var.v14
end

function sound_setup()
  sound_effect_priority(1, 6, 0, 1)
end
```

`text/me013a.lua`, made up:

```lua
return lines {
  Ms001 = { speaker = "Gordo", "Hmm." },
  Ms002 = { speaker = "Vyse", "Hi." },
}
```

- **Entries are functions** named as on the disc; a call to one is a `call`. An entry's
  condition frame is `available(...)` as its first statement.
- **Commands are API calls**, named in a table like the enemy API (below). `go.` marks a
  chained command; commands chained by their descriptor need no mark.
- **Control flow is structured** where the jumps form `if`/`else`/`while`, and Lua
  `goto` with labels where they do not, so every script converts.
- **Values**: `flag(flags.f0509)` reads a flag, `var.v55` and `var.answer` the variables,
  `tbl.t3` and `byte.b4` the other tables. Assignment to a variable is the game's
  `=` expression.
- **No quoted references**: flags, variables, objects, files, songs, sounds and messages
  are constants (`flags.f0509`, `obj.o3026`, `files.a013a01`, `songs.m0234`,
  `text.Ms001`), numbers underneath, generated per disc, with a load-time error for a
  name that does not exist. They start mechanical and get real names as they are worked
  out (`flags.met_gordo`, `obj.gordo`), as the enemy API did. The text itself is the
  one place strings belong.

### Text

Each script's messages go to a text table, keyed by the message's name, with the
speaker taken out of `\h(...)` and the box's codes kept as they are (`\n`, `\e`):

- **Translation**: a language is a folder of text tables; the compiler takes the
  player's language and falls back to the disc's.
- **Dialogue log and name tags**: the speaker of every line is known at load
  (`speakers` already finds them for all 26,043 named lines), and the object that speaks
  it for the party and the talk scripts (docs/field-scripts.md, "Who says what").
- Edited text changes only the text table; the compiler lays the strings out.

## Where scripts live, and how they get there

As for the enemy scripts:

| In git | On the player's machine only |
| --- | --- |
| The compiler, decompiler and normal-form checker (`src/formats/`) | `<scripts>/retail/events/*.lua`, `<scripts>/retail/text/*.lua`, `<scripts>/retail/names/files.lua`: the player's disc, converted |
| `config/field_script_api.json` and what it generates | `<scripts>/mods/<name>/...` |
| Made-up scripts for tests, and a made-up example mod | |
| `docs/modding/field-api.md` | |

**Extraction**: `--extract-scripts` gains the field scripts. For each `.sct`: decode
(the port's own decoder), decompile to Lua and a text table, compile the Lua back, and
check (next section). The constants files come from the same pass: object ids from the
scripts, files, songs and sounds from their strings, flags and variables from the
expressions.

**Loading**: with `--scripts`, `field_script_load` looks for the script's Lua (mods in
order, then retail), compiles it to big-endian bytecode with the disc's layout, and hands
that to the unchanged load path. A file that fails to compile is reported with its line
and the disc's script runs.

## Proving the scripts play as the disc does

1. **Compile-back at extraction, for every file.** The decompiled Lua is compiled and the
   result compared with the disc's script in a normal form: the instructions every entry
   reaches, in flow order, with operands, expression tokens, jump targets as
   instruction numbers and messages by name. Equal normal forms mean the interpreter
   does the same thing on every path, so this is a proof for all 258 files with no run.
   Byte equality is reported too; it differs only where dead code was dropped or text was
   laid out again. `--verify-scripts` repeats it.
2. **Unit tests in `tools/checks.sh`** on made-up scripts: every control-flow shape the
   original compiler emits, chains, payloads, broadcasts, switch tables, the `@`
   layouts, the little-endian words, and Lua that must be refused.
3. **The replay suite** with `--scripts` on, against main with it off: identical traces,
   captures and cards. With A this holds by construction; the suite checks the hook.
4. **Dolphin stays the oracle** for whether the port's reading of the bytecode is right,
   as for everything else.

## The escape command

One opcode slot the disc never uses gets a port-only handler, `lua(fn, ...)`. It runs
`fn` as a coroutine in the enemy scripts' sandbox, with read access to flags, variables
and party state, and blocks until it returns, so the cutscene waits for it like any
other command. A mod uses it for what the bytecode cannot say (a loop over a Lua table,
a computed line). It is the only place a field script runs live Lua, so a bug there
stays in the mod that wrote it.

## The API table

`config/field_script_api.json` names every handler: its Lua name, each operand's name
and type (number, flag, object, entry, file, sound, message, count, jump), and whether
its descriptor chains it. `tools/scripting/field_api.py` generates the header the
compiler and decompiler read and `docs/modding/field-api.md`. A handler starts with its
port name as its Lua name; the 30 most used make up 82% of the instructions (from
`opcodes.txt`), so naming starts there. The Python dumper reads the same table, so the
dump and the Lua use the same names.

## Step plan

| Step | What | Done when |
| --- | --- | --- |
| 0 | The dumper, the static check, the speaker map and the format doc (done 2026-11-18) | All 258 scripts decode; only the two known jumps fail the check |
| 1 | `config/field_script_api.json` and its generator; the dumper uses its names (done 2026-11-18) | Every handler has an entry; the check passes in `tools/checks.sh` |
| 2 | Decompiler, compiler and normal-form checker in C (`units-only`), with unit tests (done 2026-11-18) | Made-up scripts round-trip in CI |
| 3 | `--extract-scripts` for field scripts, with text tables and constants (done 2026-11-18) | All 258 compile back to equal normal forms on the Mac |
| 4 | The hook in `field_script_load` under `--scripts` (done 2026-11-18) | The replay suite matches main; a made-up mod changes one line of text in a run |
| 5 | Text tables per language; a dialogue log and name tags from the speaker map | A translated test table shows in the game |
| 6 | The escape command, and an example mod (a new conversation for an existing NPC) | Endymion plays the example mod |
| 7 | Names: flags, variables, objects (joined with the map object lists in `.mld`), commands, from traces | The mechanical names in a fresh extraction are the exception |

Steps 1 and 2 run in a cloud session; steps 3 and 4 need the Mac for the disc.

## Open questions

| Question | Recommendation |
| --- | --- |
| Compile to bytecode (A) or run Lua live (B)? | Decided: A (Endymion, 2026-11-18), with the escape command (above). B can come later on the same API if mods need it, and A's checker would then be its reference |
| One Lua file per `.sct`, or per entry? | Per `.sct`, as the game loads them; entries are functions inside |
| Keep dead code? | Drop it, and say so in the file's header comment; it never runs |
| Can a mod add entries and objects? | Entries yes (a new talk script for a new id). New objects need the map object lists, the next format to open |
| Where do ship-battle turns fit? | They are field-script commands (`ship_*`), so they convert with everything else; a friendlier ship-battle table can sit on top later |
