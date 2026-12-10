# Ship battle functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_801299B4: battle clock step and the stop at the end of a turn

Unit: `src/game/shipbattle/fn_801299B4.c`

Game: each frame of a ship battle (route id at least 500), advances the battle clock by its rate.
When the clock passes the end of the current round it counts the round, and when the count
reaches a multiple of the rounds per turn it sets the rate to 0 and counts the turn: this is the
battle stopping for the command menu at the end of every turn.
In: none. Reads the route id at lbl_80311AC0 + 4, the clock lbl_803472E0, its rate lbl_803472DC,
the current round's record lbl_803472A4 (start frame +0x08, duration +0x04), the round counter
lbl_803472C0, the rounds per turn lbl_803472D0 and lbl_80347294.
Out: nothing.
Side effects: keeps the previous clock in lbl_80346EE4; adds the rate to lbl_803472E0; calls
fn_80156250; at a round's end calls the empty fn_80144E5C and increments lbl_803472C0; at a
turn's end sets lbl_803472DC to lbl_8034A380 and increments lbl_803472D8; clears lbl_80347290
when lbl_80347294 is 1.
Confirmed: read from code and the decomp's notes, for the ship combat
concepts (docs/design/ship-combat-concepts.md), 2026-11-15; not traced in a run. That
lbl_8034A380 is 0.0 is inferred from fn_80129BD4 storing it to the clock at the wrap and from
fn_80129DD0 testing the rate against 0.0.

## fn_80129BD4: route entry for the clock

Unit: `src/matching/fn_80129BD4.c` (decomp)

Game: in a ship battle, picks the selected route's entry that the battle clock is in: the entries
(0x58 bytes each) last their duration (+0x04) in turn, and the clock wraps at the route's total.
In: none. Reads the selected route lbl_803472A8 {count, total, entries} and the clock
lbl_803472E0.
Out: nothing.
Side effects: wraps lbl_803472E0 to 0 (and lbl_80346EE4 to -1.0) at the total; stores the index
in lbl_803472B4, the entry in lbl_803472A4 and its id (+0x20) in lbl_803472AC.
Confirmed: read from code and the decompiled source; its +0x04 read is part of the evidence that
the route entries are 0x58-byte records of words, which fixed Little Jack's lane (PR #93;
docs/lessons/first-ship-battle.md "Little Jack at twice its place").

## fn_80129D40: crew entry lookup by id

Unit: `src/matching/fn_80129D40.c` (decomp)

Game: in a ship battle, finds a ship's crew entry (the entry whose value is the ship's HP) by the
ship actor's id (0 for Little Jack, 9000 for the Blackbeard); 0xFFFF means the current ship
lbl_803472B0.
In: id. Reads lbl_80308EF8 (entries of {host task pointer, retail words}) and the count
lbl_8034729C; compares the task's actor id (+0x24 -> +0x17A).
Out: the last matching entry, or null (reported through fn_801DBE1C).
Side effects: none beyond the report.
Confirmed: the Blackbeard replay's first turn faulted here at 0x92742508 after fn_8015A780 tore an
entry's task pointer; the fault address minus the field offset gave the torn pointer (PR #91;
docs/lessons/first-ship-battle.md "The first turn").

## fn_80129DD0: route timeline per frame

Unit: `src/matching/fn_80129DD0.c` (decomp)

Game: each frame of a ship battle (route id at lbl_80311AC0 + 4 at least 500), advances the
battle's route timeline: finds the route entry the clock is in, and decides whether this frame
starts a turn (mode 1, or 2 when the turn counter is a multiple of the phase count) or plays
within one; it sets the phase byte (lbl_80310A1C 0x100/0x101) the rest of the battle reads.
In: none. Reads the selected route lbl_803472A8 (0x58-byte entries: duration +0x04, start frame
+0x08, id +0x20), the clock lbl_803472E0, the turn counter lbl_803472C0 and lbl_803472D0.
Out: nothing.
Side effects: writes lbl_803473EC/lbl_803473E8, the selected entry (lbl_803472B4, lbl_803472A4,
lbl_803472AC), lbl_80346EDC, lbl_803473AC, the phase bytes; calls fn_80148640, fn_80156588
and, on a fresh timeline, fn_801447A0.
Confirmed: read from code and the decompiled source; its +0x04/+0x08 reads are the evidence
for the route entry layout used to fix fn_8015635C (PR #93; docs/lessons/first-ship-battle.md
"Little Jack at twice its place"). Turn and phase meanings are inferred from the field names.

## fn_8012A39C: crew entries take the ships' real HP

Unit: `src/matching/fn_8012A39C.c` (decomp+transform: widen, layout)

Game: as a ship battle starts (route id at least 500), rebuilds the ships' crew entries and
registers each one (fn_80158708); the entries' values, which started at 1000 (fn_80129814),
take the ships' real HP from the ship records (+0x14/+0x18).
In: none. Reads lbl_80311AC0 + 4, the crew entries lbl_80308EF8 (count lbl_8034729C), the ship
records (fn_8013558C) and state (fn_80135598), lbl_80308EB8.
Out: nothing.
Side effects: clears lbl_80310A1C[0x10B], sets lbl_80347454 and lbl_80347450 (the player),
writes lbl_80305F80 and the entries' index and values, calls fn_80135474, fn_80158B7C and
fn_80158708 per entry.
Confirmed: read from code and the decompiled source; the crew entry value as the HP that sinks a
ship was found with an lldb watchpoint and per-250-frame logs in the Blackbeard replay (PR #91;
docs/game/ship-battles.md "A turn", docs/lessons/first-ship-battle.md "The HP that counts").

## fn_80138E80: ship-battle command menu (skill list)

Unit: `src/matching/fn_80138E80.c` (decomp+transform: widen)

Game: one of the ship battle's command handlers (the decomp's note calls it the battle skill
menu): finds the acting crew member's first page, shows the list, handles cancel, use with a
cost check and the info panel, then target choice, and charges the cost.
In: menu, the menu state (state byte switch 0..6). Reads the battle menu record lbl_80306738
(retail layout; committed spirit at +0x16) and the per-member records (fn_80135598() + 0x1C6).
Out: nothing.
Side effects: shows and hides the list and info panel, applies the chosen command, charges its
cost.
Confirmed: in the Blackbeard replay the command handlers (this one and fn_8013AD9C) read
lbl_80306738 at retail offsets while it had a host layout, so the menu saw 0 spirit and greyed
every cannon; the record now keeps its retail layout (PR #91; docs/lessons/first-ship-battle.md
"No weapons, then greyed-out cannons"). Which crew command this handler serves is not traced.

## fn_8013AD9C: ship-battle command menu (special moves and rounds)

Unit: `src/matching/fn_8013AD9C.c` (decomp+transform: widen)

Game: a ship battle's command menu over the turn's rounds: moves the cursor, checks a command's
usability and cost, shows "no rounds" help when no round is free, picks the target row and slot
on the grid (fn_80131630 with 0x10/0x11/-1), previews round costs and sends the command
(fn_8013A35C).
In: menu, the menu state (16-state switch on +0x01). Reads lbl_80306738 (retail layout, spirit
committed at +0x16) and the round table.
Out: 1 when the menu is cancelled, else 0.
Side effects: marks grid rows, shows help strings, sends the command.
Confirmed: in the Blackbeard replay it read the menu record at retail offsets while the record had
a host layout, so the weapon menu saw 0 spirit and greyed every cannon; fixed by giving the record
its retail layout (PR #91; docs/lessons/first-ship-battle.md "No weapons, then greyed-out
cannons"). That it is the weapon (Attack) list is inferred from that case, not traced.

## fn_80142F18: battle menu record reset

Unit: `src/matching/fn_80142F18.c` (decomp)

Game: clears the ship battle's command menu record lbl_80306738 (0x20 bytes, among it the spirit
committed this turn at +0x16) and two companion flags, as its caller fn_80143158 resets the
menu.
In: none.
Out: nothing.
Side effects: zeroes bytes 0x00..0x0B and 0x10..0x15 and the halfwords 0x16..0x1E of
lbl_80306738 (0x0C..0x0F kept), lbl_80346F61 and lbl_80346F60.
Confirmed: read from code; it had a host-layout override that was deleted when lbl_80306738 went
back to retail layout, since the decomp's byte view is right again (PR #91;
docs/lessons/first-ship-battle.md "No weapons, then greyed-out cannons").

## fn_8014359C: the enemy's cannon shot against the round's bars

Unit: `src/game/shipbattle/fn_8014359C.c`

Game: in a ship battle, records one enemy cannon shot in the score entry of the round it lands in
and decides whether it can land at all. The round's record bars shots by timing: a shot that fires
in its own round (sub-kind 0, by the timing a main cannon) is barred by bit 1, one that keeps
firing over several rounds (sub-kind 1, a secondary cannon) by bit 0; one that lands in a later
round (sub-kind 2, a torpedo) is never barred, and sub-kind 3 (the special attack) always lands. A
barred shot gets state 4 and does nothing. A shot that isn't barred rolls to hit (fn_80145E0C) and
then for a second chance (fn_80145F50). fn_80143FA4 is the same for the party's shots, with the
round's other pair of bars.
In: input, the enemy's card (sub-kind +0x05); outer, the round the shot scores in; inner, the
round the card was played in. Reads the ship-battle table lbl_8034727C (round inner's state at
+0x2C: 2 when the enemy holds the upper hand) and the current round's record lbl_803472A4 (the
bars as floats at +0x3C and +0x40, read as bits).
Out: nothing.
Side effects: fills the 0x10-byte score entry at table + outer * 0x90 + inner * 0x10 + 0x134 and
sets its state (+0x07); the two rolls each draw from the game's random numbers.
Confirmed: read from code and the decomp's note, 2026-11-15, for the ship combat concepts; not
traced in a run. The cannon names are inferred from the timings (fn_8014337C calls it for every
round from the card's to a last one for sub-kind 1, and for one later round for sub-kind 2) and
from what players know of the three kinds of cannon (docs/game/ship-battles.md "Under the grid").

## fn_80145D84: the roll to run from a ship battle

Unit: `src/game/shipbattle/fn_80145D84.c`

Game: decides whether Run succeeds in a ship battle: 80, plus the party ship's manoeuvre value,
minus the enemy's, against a random 0 to 99. fn_80143928 calls it for a card of kind 0; on success
it ends the battle (table +0x04 and lbl_80347278 become 2), and on failure it turns every later
card of the turn into a Guard (kind 3).
In: result, the round's score entry; first, the party ship's record; second, the enemy's (the
halfword at +0x24 of each, the value fn_80147CC8 also compares for the round's upper hand).
Out: 1 when the roll passes, else 0.
Side effects: writes the same value to result +0x07; one draw from the game's random numbers.
Confirmed: read from code and the decomp's note, 2026-11-15, for the ship combat concepts; not
traced in a run. That card kind 0 is Run is inferred from what its caller does with the result.

## fn_80148790: the script places the enemy's action on a round

Unit: `src/game/shipbattle/fn_80148790.c`

Game: while a ship battle's script builds a turn, places the enemy's action on one round of it:
kind 0 an attack, 1 a special, 2 a focus, 3 a guard (stored as the card kinds 4, 5, 6 and 3). An
attack carries a mode and an extent that follow the cannon timings: mode 1 spans `extent` rounds
from its own, cut at the turn's end; mode 2 lands in round `extent`, no earlier than its own and no
later than the turn's last. fn_8015C4D8 later copies the placement into the round's row of the
ship-battle table as the enemy's card.
In: index, the round (its column is index modulo the rounds per turn lbl_803472D0); kind; mode;
value; extent. Reads the pending route lbl_803472C4 and the round limit lbl_80347298.
Out: nothing.
Side effects: writes kind, mode, value and extent to +0x48, +0x4C, +0x50 and +0x54 of the round's
0x58-byte record in lbl_80308F98[lbl_803472C4]; warns (fn_801DBE1C) when no route is pending, the
index is past the limit, the round already has a placement, or an attack's mode is negative.
Confirmed: read from code and the decomp's note, 2026-11-15, for the ship combat concepts; not
traced in a run. Its caller is a script command handler (src/game/field/fn_802150FC.c). The kind
names are inferred from the card kinds fn_80143928 and fn_80143734 handle.

## fn_80148BE8: route entries allocation

Unit: `src/matching/fn_80148BE8.c` (decomp)

Game: finishes one route of a ship battle's route table: allocates its entries (count x 0x58
bytes: the records each ship lane is built from) and warns about unfilled ones.
In: index, the route (entry of lbl_80308F98: {count, total, entries}); reads the pending index
lbl_803472C4.
Out: nothing.
Side effects: reallocates the entries (fn_801E1584), warns (fn_801DBE1C) on an index other than
the pending one and on each entry whose first word is -1, resets lbl_803472C4 to -1.
Confirmed: read from code; its 0x58-byte words are the evidence that the route entries are word
records, which fixed fn_8015635C (PR #93; docs/lessons-learned.md "A `void *` member in a record
the game allocates as words").

## fn_801532F0: smode effect spawn

Unit: `src/matching/fn_801532F0.c` (decomp)

Game: in a ship battle, starts the effect of an "smode" record: passes word 0 of the record that
lbl_802E6A40[index] points at (an effect number) to fn_80153790. Called by fn_8014EF34.
In: index (no range check); context; arg2, passed on unchanged.
Out: nothing.
Side effects: those of fn_80153790.
Confirmed: in a longer Blackbeard battle under --invincible the effect number reached
fn_80153790 byte-swapped (0x5C2B0000 for 11100) through this read, because nothing swapped the 73
records only pointer tables reach; they are now curated in config/data_layouts.json (PR #93;
docs/lessons/first-ship-battle.md "An effect number read in the disc's byte order").

## fn_801575C8: lane sample with facing

Unit: `src/matching/fn_801575C8.c` (decomp)

Game: gives a ship its place on its lane for a frame and faces it along the lane: samples the
lane table (fn_80157684) at the frame and one step later and turns the difference into three
angles (fn_801580A4).
In: arg0, the transform to fill (position and angles); arg1, the lane index; arg2, the frame.
Out: nothing.
Side effects: writes arg0.
Confirmed: read from code and its decompiled source; the ship task reads its place this way
(docs/game/ship-battles.md "The camera and the lanes").

## fn_80157684: lane table sample

Unit: `src/matching/fn_80157684.c` (decomp)

Game: reads a ship's position and three angles for a frame from the baked lane table lbl_80346FD4
(two tracks of four lanes of 0x18-byte samples), offset by the battle clock.
In: out, the six-field sample; index, the lane; value, the frame.
Out: nothing.
Side effects: writes out; zeros when the table or its active word (+0x42348) is absent.
Confirmed: an lldb watchpoint on Little Jack's x in the Blackbeard replay caught this function
copying 300 from the lane table, which led to fn_80157948 and fn_8015635C (PR #93;
docs/lessons/first-ship-battle.md "Little Jack at twice its place").

## fn_80157948: lane samples for a route

Unit: `src/matching/fn_80157948.c` (decomp+transform: layout)

Game: builds one ship lane in the lane table: samples the ship's route motion once per frame of
the entry's duration (fn_80157EA8), pads 120 extrapolated samples before and after, and turns the
direction between samples into rotations (fn_801580A4).
In: table, the lane table; track; lane_index; route, the route actor; unused; count, the frame
count (the route entry's duration).
Out: nothing.
Side effects: writes the lane's samples, count (+0x8458) and the 120-sample margins.
Confirmed: an lldb watchpoint on the table's first sample caught it writing 150 and then 300 in
one call with a count of 0: the lead-in extrapolates from entry 120 toward an unwritten 121, and
the lead-out copies entry 119 over 120. The count came from fn_8015635C, now fixed (PR #93;
docs/lessons/first-ship-battle.md "Little Jack at twice its place").

## fn_80159F28: subtract a hit from a ship's crew entry HP

Unit: `src/matching/fn_80159F28.c` (decomp+transform: widen)

Game: in a ship battle, the HP shown and the one that sinks a ship is its crew entry value
(lbl_80308EF8); this subtracts each hit from it and, at 0, clears the hull word too.
In: mode (0 the enemy ship, lbl_803472AC; else the party's, lbl_803472B0); the side entry
lbl_80306E38 (+0x0C amount).
Out: nothing.
Side effects: lowers the crew entry value (clamped at 0), zeroes the side record's +0x18
when it reaches 0, updates status flags 0x80/0x20 and starts the hit effect.
Confirmed: a watchpoint on the party hull stopped here; logging the crew entries showed
Little Jack's falling 10000, 8280, 7320, 3480, 600, 0 while the hull stayed full. The easy
ship-battle cheat now holds the crew entries (PR #91; docs/lessons/first-ship-battle.md,
"The HP that counts"; docs/game/ship-battles.md; docs/cheats.md).

## fn_8021ADA0: ship maximum HP

Unit: `src/matching/fn_8021ADA0.c` (decomp)

Game: a ship's maximum HP: the preset's base HP plus the level times the HP rate (plus
fn_8021A2B0's bonus), capped at 999999; Little Jack's is 10000 at the start.
In: arg0, {preset 0..4, level}; arg1, the ship state.
Out: the maximum HP, or 0 for invalid input.
Side effects: none.
Confirmed: read from code and its decompiled source; it was the one unit that declared the ship
presets lbl_802D6740 with their real types, the evidence for curating them in
config/data_layouts.json (PR #91; docs/lessons/first-ship-battle.md "No weapons, then
greyed-out cannons", docs/game/ship-battles.md "The ship").

## fn_8021BAEC: ship preset load

Unit: `src/matching/fn_8021BAEC.c` (decomp+transform: widen)

Game: loads one of the five ship presets (lbl_802D6740, 0x64 bytes each) into the ship state:
its name and its weapon ids (+0x30, accepted when 0x190..0x1B7; Little Jack: three Main Cannons
0x190 and a Standard Cannon 0x191) into the weapon slots at lbl_8030B7F4 + 0x1568 + 0x18, and
ids 0x1B8..0x1DF from +0x3A into the same slots from index 0.
In: index, the preset (0..4).
Out: nothing.
Side effects: writes the ship state at lbl_8030B7F4 + 0x1568, announces each id
(fn_801EFF0C), rebuilds the selector list and the stats view (fn_8021B3B4, fn_8021AF94).
Confirmed: the Blackbeard replay: with the presets swapped as bytes the ids read 0x9001, this
function rejected them and Little Jack had no weapons; fixed by curating the presets (PR #91;
docs/lessons/first-ship-battle.md "No weapons, then greyed-out cannons"). The decomp's note
calls the ids party and reserve member ids; the port's docs read them as weapons.
