# Generating the task header views: a points-to solve that joined everything, and IR as the test

**Rules:**

- A unit's typedef does not say which object it views; the program's pointer flow
  does. Ask the flow the narrow question (is this value a task, at which offset), not
  "what can this pointer point to".
- An override retires on identical IR, not on identical instructions for this host.
- The overrides' README rows are labels written while fixing a crash, not a census of
  what each file changes. Size a class from the diffs.

## What was asked

Decision 0014's first migration: replace the hand-written task header views of
milestone 2 (decision 0009, `src/game/include/task.h`) with a generated transform, retire the
overrides it covers, and keep every route matching.

## Sizing the class

The README rows put "task header at host layout" on 480 of the 2,828 overrides, 411 of
them together with "actor and script state at retail layout with guest-address slots".
The rows overstate what the files do: `fn_8008C7B0`'s row names both, but its diff from
the decomp is one line, `char pad_04[0x15]` to `char pad_08[0x11]`, which puts the state
byte back at +0x19 after the 8-byte callback. Its actor view needed nothing. Diffing
every override against its decomp unit (comments and static assertions stripped) gave
136 overrides of 4 changed lines or fewer, 795 of 10 or fewer, 1,222 of 30 or fewer and
675 longer.

## Shape does not identify a task view

A struct with a pointer before +0x18 and a named member at +0x18 to +0x23 compiles to
the wrong host offsets if it views a task. 606 records in overrides' decomp units have
that shape, but so do 66 in units compiled as they are, and those are host-layout records
(`Fn800AF780State`, `Transition`: a mode word, an entries pointer, halfword counts) that
must not move. Every record whose first member is a function pointer and that names a
member at +0x18 or later was already overridden (45 records), so milestone 2 had found
those by crash and by the two-width layout pass ([task-header-views.md](task-header-views.md)).

## The points-to solve that joined everything

`tools/port/flow.py` turns each function into inclusion constraints over retail offsets:
282,000 of them (110,000 loads, 62,000 copies, 49,000 addresses, 38,000 calls, 23,000
stores, 197 calls through pointers). A field-sensitive Andersen solve did not finish in
15 minutes. After 200,000 steps one task object was in the points-to set of 25,000
variables, as were 200 callbacks and six allocation sites of `fn_80202DEC`. The joins
came from cells at unknown offsets: a payload array read with a variable index reads
every cell of the object, 14,202 variables read some task's unknown-offset cell, and a
store through any of them writes back into every object they hold. Generic routines
(`fn_801E0E4C`, `skies_memset`) then carried everything to everyone. Not following stack
objects, untracked allocations and label addresses across calls cut the sets but not the
joins.

The transforms only need one fact per view: is the value a task, and at which offset.
The kind solve answers that. A task creator's allocation is `K:task`; a load from a task
yields only what the header layout says the field holds (+0x00 a function, +0x04 and
+0x08 tasks); labels keep their cells; a call through a function pointer binds every
function in the pointer's set. It runs in 2 seconds, reaches 316 callbacks from the five
creators (`fn_802268E8`, `fn_80226670`, `fn_80226704`, `fn_80226848`, `fn_802267AC`), and
finds a task view in 393 of the 803 overrides whose rows mention the task header or its slots. The rest
view something they reach through a task (an actor, a menu payload), the next class.

## What the generated views changed

`tools/port/layouts.py` resizes or inserts pads in 104 views of 99 units and refuses 128
(52 views that also see a value at another offset, 26 that name the scheduler's next
link at +0x04, 20 slots declared as 4-byte integers, the rest other members the host
header moves). 32 overrides now compile to the same `-O2` IR as their decomp unit through
the transforms, and 4 more already did (`fn_800C1A50`, `fn_8019BB54`, `fn_80156588`,
`fn_8017E260`): 36 retired.

Ten units compiled as they are changed too, and each was reading the wrong slot. All are
menu tasks that read slot 1 or later: `pad[0x28]` then a pointer lands slot 0 at host
+0x28 by alignment, but `pad[0x2C]` or `pad[0x30]` leaves slots 2 and 3 at their retail
offsets. `fn_801B94F0` and `fn_801B952C` read the shop screen's item lists (slot 3,
`lbl_803471B8`) at host +0x30, where `fn_801B914C`'s override already reads them at
+0x40; `fn_801AC678`, `fn_801B58E0`, `fn_801BD748` and `fn_801BDAC8` read slot 2 at
+0x2C, where `fn_801AC87C`'s override reads the discovery root's slot 2 at +0x38;
`fn_801B1EA0`, `fn_801B5D68`, `fn_801B6E5C` and `fn_801B737C` read slots 1, 3 and 5.
No route reaches them yet.

## Same instructions, not the same code

The first comparison also accepted identical arm64 assembly, which retired 22 more.
`fn_80008530`'s override takes and passes `void *third` where the decomp takes and passes
`int third`: on arm64 both forward x3 untouched, so the instructions agree, but on x64 an
`int` is not guaranteed its upper half. Only identical IR retires an override now;
identical arm64 code is reported as `same-arm64-code`. The override side is compared with
the `widen` and `prototype` rules applied to its declarations: an override declaring a
callee's parameter `s16` where the callee takes the widened `int` passes `i16 signext`
instead of `i32`, which every callee narrows on entry anyway.

## Evidence

- `tools/port/irmatch.py compare`: 36 `match`, 22 `same-arm64-code`, 2,722 differ, 48 do
  not compile as C (whole-function asm).
- `opening-pirate-isle.txt` with the Antonio cheat, `--fast`, to frame 34,600, on main's
  build and this one: the RNG state (`--trace-rng`) is identical at all 34,600 frames
  (9,255 distinct states); of 69 captures every 500 frames, 67 are byte-identical and
  two (12,000 and 21,500) differ in one pixel by one level. Repeat runs show that is the
  GPU, not the code: two runs of main's build differ from each other at 12,000, and two
  runs of this build differ from each other at 21,500.
- `layouts.py check`, `units.py check`, `datalayout.py check`, `prototypes.py check`,
  `layoutcheck.py check` and the tool tests pass.
