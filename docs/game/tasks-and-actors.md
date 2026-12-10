# Tasks and actors

## Everything is a task

Nearly everything that happens in a frame of Skies of Arcadia Legends runs as a
**task**: the field, the battle and its pieces, menus, effects, particles, the music
director of a boss fight. A task is a small record with a function to call, and the
scheduler calls every task's function once a frame, in the order of a linked list hung
off one global, `lbl_80311A78` (the anchor, the current task and a sentinel).

A task's header is 0x40 bytes on the console:

| Offset | What it holds |
| --- | --- |
| +0x00 | the function the scheduler calls, with the task as its argument |
| +0x04 | the next task in the scheduler's list |
| +0x08 | the parent task (a menu's screen, an effect's owner) |
| +0x0C | the first child, or the previous sibling |
| +0x10, +0x14 | the payload size and an index copied from the parent |
| +0x18 | flags: 0x40 asks for the task to be removed, 0x10 marks it released |
| +0x19 | the state byte the task's function switches on |
| +0x1B | the depth below the root |
| +0x20 | a float priority |
| +0x24 to +0x3B | six slots for whatever the task needs (its payload, other tasks) |

Five functions make tasks (decomp source): `fn_802268E8` (the game's `tasSetTask`, by
its error message) and `fn_802267AC` make a bare header under a parent, `fn_80226670`
makes one at the head of the list, and `fn_80226704` and `fn_80226848` make a header
with a payload of a given size right after it, at +0x40.

A task's function is usually a state machine on the byte at +0x19, and a task changes
what it is by changing its function: the battle grid's pieces live in
`lbl_80309700[k]`, and their code installs a new function in the piece's task to move it
from waiting, to choosing a move, to moving (`fn_8008C7B0`, `fn_8008BFDC`). Releasing a
task (`fn_80226060`) calls its function once more with the state set to 0xFF when flag
0x08 asks for a teardown, then sets the release flag.

Following where function addresses go in the decomp's code (the analysis in
`tools/port/flow.py`), 316 functions are installed in a task by name. Another 525 are
never named anywhere in the code: they are reached through tables of function addresses
in the game's data, such as `lbl_802DF6C8`, from which `fn_8006BDB4` picks a new
task's function by descriptor type.

## Actors

The things that stand, walk and animate in the field (characters, doors, effects and
particles, the ships on a route) are **actors**: tasks whose payload, right after the
header, is a 0x270-byte actor record. Four functions spawn them, each with
`fn_80226704(owner, function, 0x270)`: `fn_8009D760` (effects and particles, as children
of an owner), `fn_800A3ED4` (an effect task from an input record), `fn_8014996C` (the
eff_smoke3 emitter, one per particle) and `fn_801C6180` (route tasks). The map's
cells hold arrays of them too, 0x2C0 bytes apiece (0x40 header, 0x270 actor, 0x10 more;
`fn_800C81F0`). The task's first slot points at its own payload.

The actor record holds its links to the rest of the game as addresses in 4-byte slots.
What each slot holds, as the milestone 2 overrides read them (the names are the ones
those overrides gave the slots most often):

| Offset | Holds |
| --- | --- |
| +0xE4 | the model |
| +0xE8 | the current animation |
| +0xEC, +0xF0, +0xF4 | the selected, previous and saved animations and resources |
| +0x100 | a resource (often a texture list) |
| +0x1AC, +0x1B0 | animation state and its allocation |
| +0x1B4 | an attached record |
| +0x1B8 | the collision state |
| +0x1BC, +0x1C0 | resources and descriptors (render records) |
| +0x1C8 | the controller: the group or container the actor belongs to (the slot most code reads) |
| +0x1D0 | the next actor in a chain |
| +0x1D8 | the script state |
| +0x23C | a work record |
| +0x25C, +0x260, +0x264 | node lists, gates and children |

Some of these slots point at records laid out as the console lays them out, and some at
tasks and other records the port keeps in its own layout (`config/object_layouts.json`
says which, slot by slot).

## The script state

An actor driven by the field's event scripts has a 0x320-byte script state at +0x1D8.
Its +0x08 points back at the actor, +0x84 to +0x8C at child records, and +0x260 and
+0x31C hold the functions the script calls when a step updates and when it finishes.

## Sources

- The task header, the creators and the release: the decomp's units named above, and
  `src/game/include/task.h` (decision 0009).
- The counts of functions installed by name and through tables: `tools/port/flow.py`
  over every unit the port compiles (decision 0014).
- The actor slots: the HOST() casts and member names of 623 milestone 2 overrides that
  view the actor record, gathered for decision 0014's object table.
