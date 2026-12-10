# 0004: Mechanical build-time transforms alongside hand overrides

Status: accepted (2026-10-02)

Some host incompatibilities are mechanical and spread over too many units to override
by hand. The build mirrors the decomp's sources into `build/<preset>/xform/` and
applies deterministic text rewrites there (`tools/port/transforms.py`). The decomp
checkout is never written to.

- Each rule rewrites code only, never comments or string literals.
- `config/units.json` lists the rules applied to each unit, and
  `config/transforms.json` records how many files each rule touches. The build fails
  when the decomp stops matching either, so a pin bump cannot change what a rule does
  without a reviewed regeneration (`python3 tools/port/units.py generate`).
- Everything that is not mechanical is a hand-written override, `overrides/<unit>.c`,
  that cites the porting rules or behaviour-note entry it follows.

The rules at the time of writing:

| Rule | Rewrite |
| --- | --- |
| `long` | plain `long` becomes `int`, which stays 32 bits on LP64 hosts; applies to headers too |
| `wgpipe` | stores to the `GXWGFifo` write-gather pipe become `skies_fifo_*()` calls into aurora's command stream |
| `busclock` | `__OSBusClock` at `0x800000F8` reads aurora's emulated low memory |
| `size_t` | a unit's own 32-bit `typedef ... size_t` and its uses become `skies_size_t`, since clang predeclares a 64-bit `size_t` for Windows |
| `inline` | a plain `inline` definition becomes `static inline`: C99 makes it a local alternative to another unit's external definition, but clang emits it as a COMDAT definition for Windows, which collides with that one |
| `redeclaration` | an unprototyped `extern T fn();` after a prototype is dropped, which CodeWarrior allowed and clang rejects |
| `main` | the game's `main` becomes `skies_game_main`, called by the host entry point |
| `selection`, `musyx-state` | emulate the decomp's function selection for the MusyX units that include a whole MusyX source file (see below) |

CodeWarrior's `__declspec(section ...)` placement and its PowerPC intrinsics need no
rewrite: the force-included prelude (`src/prelude/skies_prelude.h`) defines them.

**Function selection.** 26 MusyX units include a whole MusyX source file
(`#include "synth.c"`), and the matching build keeps one function from each
(`config/GEAE8P/function_select_overrides.json`). Linked together on the host they
would define the same functions and variables many times. `selection` renames every
other function the included file defines to a name private to the unit, and binds
names the decomp maps to retail symbols the same way it does. `musyx-state` turns the
included files' file-scope variables into tentative definitions, which the selection
units compile with `-fcommon` so all copies merge into one variable. Private function
copies are the same code over the same shared state. Initialized tables stay private
per unit; they are constant.
