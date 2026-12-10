# Battle functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_80010CF4: roll the battle start mode (first strike or ambush)

Unit: `src/game/battle/fn_80010CF4.c`

Game: decides who moves first when a battle begins: the party strikes first (mode 2), the
enemies strike first (mode 0) or a normal start (mode 1). In the first round only the favoured
side acts and the other has its back turned.
In: none; the event battle number lbl_803097F0[0] (anything but -1 forces mode 1), the lead
party member's level (lbl_8030B7F4, the member at +0x328, its record's +0x0B), the formation's
level byte (the battle setup lbl_80347390 +0x00), and the two debug chances at lbl_8030B4D4
+0x2D5 and +0x2D6 (-1 for none).
Out: nothing.
Side effects: sets lbl_80347344; draws one or two random numbers. Party first has the chance
level * 4 + 30 - formation level, kept within 0..30 percent; if that fails, enemies first has
formation level - level * 4, within 0..70 percent.
Confirmed: read from code, with its readers: fn_80070C18 builds the round's turn order from one
side only, fn_80071990 skips the command phase in mode 0, fn_80084570 turns the slots,
fn_80010340 returns 1 for the party in mode 2, and fn_8006FD6C sets the mode back to 1 when
the round ends. Watched in runs on 2026-11-15: +0x2D5 = 0x64 gave mode 2 and +0x2D5 = 0 with
+0x2D6 = 0x64 gave mode 0 in every battle, in the port and in Dolphin, with the facings and the
first round as described (mode 0: the phase goes from 0 to 2, no command menu); a rolled mode 0
was seen too, and the mode went back to 1 at the round's end. The game sets both debug bytes
back to -1 at the end of each battle (docs/game/random-encounters.md, "First strikes and
ambushes"; docs/design/roaming-enemies.md, "Step 0 results").

## fn_80015580: camera mode 11 request

Unit: `src/matching/fn_80015580.c` (decomp+transform: widen)

Game: asks the battle camera for its mode-11 cut when an actor has just reacted: if any of
the 12 battle actors has flag 0x100000 or flag 8 set in its state flags (+0xEC; fn_8002EB4C
sets flag 8 when it picks a reaction), it starts the camera task fn_80015640.
In: none. Reads fn_80015728() (must be non-zero), the actor table lbl_80309E24 (entry +0x24
-> +0x4C -> flags +0xEC).
Out: nothing.
Side effects: spawns a task (fn_802268E8 with fn_80015640 under lbl_803475A8), sets its payload
up (fn_80061F58, 0x10), sets flag 0x10000000 in the camera globals' flags word
(lbl_80309EC8 +0x48).
Confirmed: Dolphin vs port RNG logs of the random battle on Alfonso's ship: in Dolphin enemy 3's
counter (flag 8) led here and mode 11 ran; in the port it did not, and the overview camera made
an extra random roll (docs/lessons/battle-rng-divergence.md). Read from code for the details.

## fn_800608C8: random camera angle

Unit: `src/matching/fn_800608C8.c` (decomp)

Game: the battle cameras' random choice of view: one of six steps of lbl_803488A8, replaced by
lbl_803488B0 when it equals lbl_803488AC. The overview camera (fn_80014474) uses it for its
height value, the target camera (fn_800125A8) for its orbit yaw.
In: value, the float to fill.
Out: nothing (writes *value).
Side effects: one call of the battle RNG (fn_8025ECC4), so each call moves every later roll.
Confirmed: Dolphin vs port RNG logs on Alfonso's ship: the first differing call (#163) was this
roll from fn_80014474, which Dolphin skipped (docs/lessons/battle-rng-divergence.md); the
arithmetic from the decompiled source.

## fn_80078478: battle slot presentation-code lookup

Unit: `src/matching/fn_80078478.c` (decomp)

Game: gives the battle UI the presentation code for what a battle slot is doing (its current
action kind); the decompiled source, not a run, says so.
In: the slot index; the slot's kind word at `lbl_80309174[index]` and its resource.
Out: a `u8` code (0 for most kinds; kind 3 gives 3 or 1 by the slot's rank byte; kinds 5, 8
and 12 read the code from their record tables).
Side effects: none.
Confirmed: read from code. Eight callers declared its `u8` result as `s32`, which x86-64 leaves
unextended (Apple arm64 extends it, so the Mac never showed it); found by a libclang pass over
result types and fixed at the declarations (PR #70; docs/lessons-learned.md "A narrow result is
extended by the PowerPC callee and by nobody on x86-64").

## fn_8007BC6C: battle S-move list

Unit: `src/matching/fn_8007BC6C.c` (decomp)

Game: fills the S-move submenu for the member whose turn it is: every super move (ids
0x24 to 0x3B) the member has learned, its cost, level requirement and help text, active
when the battle's spirit budget (`lbl_80347390[5]`) covers it.
In: the member slot, the member's party record (`lbl_8030B7F4` + member * 0x5C, learned
bits at +0x2C, tested through fn_801F3F88), the record to fill; reads `lbl_802C4BF0`
(stride 0x30: kind, cost, level) and `lbl_802F6918` (help texts).
Out: nothing; the record's count and entries.
Side effects: writes up to one entry per learned S-move into the record's 8-entry array,
with no bound and no check of the move's owner (`lbl_802C4BF0` +0x17). Retail never
lets a member learn more than five, so it never overflows; a cheat that sets all 24
S-move bits makes it write 24 entries into the 0x88-byte record and corrupts the game
heap (the next allocation, fn_80005B9C, faults on a freed cell's link).
Confirmed: port runs, 2026-11-14 (docs/spell-tests.md): all 24 bits on every member
crashed at the first S-move list; spells only ran clean; each member's own bits ran
clean; the owners come from `lbl_802C4BF0` +0x17, read with cheat watches.

## fn_8008BFDC: battle piece task: wait, reselect the idle state and rebuild the work list

Unit: `src/matching/fn_8008BFDC.c` (decomp+transform: widen)

Game: one of the functions a battle piece's task (`lbl_80309700[k]`) switches to as the piece
goes from waiting to choosing a move to moving; installed by fn_8008C21C and fn_8008C7B0 as
their fallback.
In: object (the piece's task; its index and data); the slot table `lbl_80309730[index]`.
Out: nothing.
Side effects: saves and restores the slot's state word (fn_800811E4), rebuilds the slot's work
list (fn_80083BAC, stored at slot +0x0D) and asks for a release (fn_80080438), retrying each
frame while refused; state 20, entered from outside, returns to state 1.
Confirmed: read from code; docs/game/tasks-and-actors.md "Everything is a task" (the battle
pieces change function to change state).

## fn_8008C7B0: battle piece task: two-stage callback state machine

Unit: `src/matching/fn_8008C7B0.c` (decomp+transform: widen, layout)

Game: a battle piece's task in one of its phases (see fn_8008BFDC); when the secondary path is
unavailable it installs fn_8008BFDC in the piece's task (`lbl_80309700[index]`).
In: the piece's task (index, two signed-byte parameters at +0x17/+0x18 of its data; state byte
+0x19).
Out: nothing.
Side effects: applies the parameters and advances the data step, or sets the piece's task
callback to fn_8008BFDC with state 0.
Confirmed: read from code; docs/game/tasks-and-actors.md. Its override only moved the state byte
back to +0x19 after the 8-byte callback (`pad_04[0x15]` to `pad_08[0x11]`); the generated task
views do that now, and it was retired in PR #54 (docs/lessons/layout-transforms-task-views.md).
