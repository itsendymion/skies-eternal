# Spell tests

Every spell and S-move cast in one battle in the port, then the same battle replayed in
Dolphin, compared frame by frame. A boss fight shows only what the bosses and the party
happen to do; this shows every effect the party has.

## The unlock cheat

Each party member's record is `lbl_8030B7F4` + member * 0x5C (Vyse 0, Aika 1, Fina 2,
Drachma 3, Enrique 4, Gilder 5):

| Offset | Field | Unlock value |
| --- | --- | --- |
| +0x0D, +0x0E | MP, maximum MP (bytes) | 0x63 |
| +0x2C | learned bits, 8 bytes; bit n is byte n/8, bit n%8 | see below |
| +0x34 | magic grade per element, 6 signed bytes | 6 |
| +0x44 | magic experience per element, 6 words | 9999 |

Bits 0 to 0x23 are the 36 spells (6 elements by 6 grades) and every member may have them
all. Bits 0x24 to 0x3B are the 24 S-moves, and a member may only have its own: the owner
is `lbl_802C4BF0` + id * 0x30 + 0x17. Vyse owns 0x24 to 0x26 and 0x32, 0x33; Aika 0x27 to
0x29, 0x34, 0x35; Fina 0x2A, 0x2B, 0x36 to 0x38; Drachma 0x2C, 0x2D, 0x39; Enrique 0x2E,
0x2F, 0x3A; Gilder 0x30, 0x31, 0x3B. Giving everyone all 24 overflows the battle S-move
list and crashes ([fn_8007BC6C](functions/battle.md#fn_8007bc6c-battle-s-move-list)).

The battle's spirit is the s16s at `[0x80347390]+0x4` (maximum), `+0x8` and `+0xA`
(current); `0+ 16 [0x80347390]+0x8 0x63` and the like hold them at 99.

## The script

`--sparring-from <frame>` keeps the party at 9999 HP (current and maximum, so no single
hit knocks anyone out; a knocked-out member stops casting) and the enemies at full HP,
so the battle never ends. The autopilot's `queue SLOT KEYS` lines give each party slot
its turns, and `cast N` plays them, the next of a member's queue each time its command
ring opens, and Guard once it is empty ([autopilot.md](autopilot.md)). On the ring,
Attack is where it opens; RIGHT is S-move and RIGHT RIGHT Magic; LEFT is Guard. In the
Magic menu RIGHT moves to the next element (green, red, purple, blue, yellow, silver),
DOWN to the next spell; A picks, and A again (after 40 frames, while the camera moves)
takes the target. A move with no target opens the next member's ring at once; the turn
then ends and its last A is dropped.

The last three silver spells (ids 33 to 35) kill outright, and the battle ends when one
lands, so they go last, one a round (a run that cast the third earlier lost the rest).

The deck battle at frame 12114 of Endymion's session (card35) has Vyse, Aika, Fina and
Enrique: 36 spells and 18 S-moves in 17 rounds.

Drachma's and Gilder's S-moves need them in the party. The lineup is four member ids,
one signed byte per battle slot, at `lbl_8030B7F4 + 0x328` (0x8030BB1C), with the slot
count at `lbl_80306F88 + 0xC`; the battle reads it when it starts. Writing Vyse, Drachma,
Fina, Gilder there from a little before the battle puts them in it:

```
12000+ 8 0x8030BB1C 0x00
12000+ 8 0x8030BB1D 0x03
12000+ 8 0x8030BB1E 0x02
12000+ 8 0x8030BB1F 0x05
```

Drachma's Hand of Fate kills outright and ends the battle like the silver death spells,
so it goes last.

## Vyse's special commands

Blue Rogues (S-move 0x3C) and Prophecy (0x3D) aren't in the S-move list
(fn_8007BC6C stops at 0x3B). fn_8007C9CC offers them when Vyse's command ring opens,
if the story flag `lbl_80310B3C + 0x24` bit 0x10000000 is set (Endymion's card35 has
it) and the battle spirit is full: `[0x80347390]+0x6` equals `+0x8`. Prophecy also
needs all four members able and the counter at `lbl_8030B7F4 + 0x348` at 100 or more.
Blue Rogues needs at least one crew member aboard. Ring slot 6, the leftmost (LEFT six
times from Attack), then becomes the special menu in place of Run. Prophecy is the
menu's first entry, and Blue Rogues the next (DOWN).

Blue Rogues brings in each crew member who is aboard: flag `0x425 + i` for crew
member i (0 to 21), with `0x40F + i` marking that member as recruited. The flags are in
the bitmap `lbl_80310B3C` (word `bit >> 5`, bit `bit & 31`). This writes the whole
crew aboard:

```
12000 32 0x80310BBC |0xFFFF8000
12000 32 0x80310BC0 |0x07FFFFFF
12114+ 16 [0x80347390]+0x6 0x63
```

Each move ends the battle, so each needs a battle of its own. `oracle.py replay` skips
`|VALUE` writes, so the Dolphin replay needs plain writes of the values the port logs
for those words.

## Against several enemies, and who an area reaches

`--trace-area <file>` ([flags.md](flags.md)) writes who each move with an area reaches:
the acting command, everyone's position and cell, the battle grid, the square of
cells, lanes or triangle the effect tested with, who it found, each slot let off
untouched and each HP drop. [game/battles.md](game/battles.md#who-is-inside-an-area)
has what it showed.

The deck battle has one enemy, so every shape finds the same answer there. Against
several (2026-11-16, the random battle the `s35-sail` replay session meets at about
frame 15000, four enemies):

- `--sparring-from` refills an enemy only while it is alive, and a field enemy has
  less HP than one spell does (about 177 on the first hit), so enemies die and the
  battle ends. Write each enemy's HP and maximum HP to 9999 for a few frames just
  after the battle is set up (the s32s at +0x14 and +0x18 of the member, through its
  pointer `lbl_80309DE4[slot]` with the `[POINTER]+OFFSET` form of
  [cheats.md](cheats.md)), and sparring keeps them full from there.
- Writing the HP every frame hides every HP drop from the trace: the cheat's write
  lands before the hook that reads the HP.
- The command lines in the trace name the move only for the slot the game calls
  acting. A `?` watch on each command record's kind and move (`lbl_80309174` + slot *
  0x20, the kind a word at +0 and the move a halfword at +6) names every turn's move;
  the autopilot file's labels are menu positions, not move ids.

**The battle froze after an enemy called an ally: a port bug, fixed (2026-11-16).** In
that battle enemy slot 4 used "Call Allies" (kind 12, move 0x1D) at the end of round 1
in three runs of three that reached it, and the battle then sat in phase 4 for good.
The HP cheat only made the call likely: without it a Tsurak (177 HP) dies on its own
first attack, so it calls only if Call Allies is its first move. Writing slot 4's
command record (`15368-16100 32 0x803091F4 0x0000000C` and `15368-16100 16 0x803091FA
0x001D` in the cheat file, no HP writes and no `--sparring-from`) reproduced it. The
cause was fn_8008210C, a `void` function whose result retail's callers use: the port
compiled it to a bare `ret`, so the called enemy's new slot never reached its caller's
slot record and the called enemy's character was attached to slot 0
([lessons-learned.md](lessons-learned.md), "A void function's r3"). With the fix the
called enemy (slot 8) takes its turns and the battle goes on round after round. In
Dolphin (its own random battle, met 414 frames before the port's, a plant's command
written to Call Allies) retail holds the new slot, 8, in the caller's slot record
(`lbl_80309730[4] +4`) after the summon, as the fixed port does; that battle then sat in
phase 4 with the caller never ready, most likely because a plant has no Call Allies
motion, so it shows nothing about the round after a call.

The replay of `pad35.txt` also went wrong once in seven runs that day: the title
screen's presses started a new game (route 0xC9 at frame 546, no card access) where
the others loaded the card. That run's card folder was empty (the copy of `card35`
hadn't happened), so Continue wasn't offered: the test's setup, not the game.

## Dolphin

Run the port with `--record-pad`, `--trace-seeds`, `--trace-pos` and the sync watches in
its cheat file, then replay the recording in Dolphin with `oracle.py replay --sync
--follow --seeds --cheat <the same cheat file> --sparring-from <frame> --cast <the
autopilot file>` ([soak-tests.md](soak-tests.md) has the rest of the recipe). The
recording brings Dolphin to the battle; from the autopilot file's `at` frame, `--cast`
plays its queues as the port's `cast` does, reading the ring task and the turn's slot
from Dolphin's memory. Replaying the recording's battle presses doesn't work: Dolphin's
battle drifts from the port's within the first round (the actions play in another
order, so the next menus open at other frames), and the presses then land mid-action
(2026-11-14).

The two battles then reach each cast at different frames, so compare them cast by cast:
both logs name each turn's queue line and frame.

`--cast` drives the buttons only in battle; outside it the recording plays on (the
sailing to the battle, the results screen after it), and in it the recording's sticks
and triggers are held neutral. A battle on the way to the one under test (the s35
deck battle at 12114) needs it too: start the cast file's `at` before that battle and
add `attack-until <port frame>`, so a member with an empty queue attacks before that
frame instead of guarding (the port's `cast` reads the same line). An empty-queue turn (attack
or guard) presses by the ring's state and cursor (the ring task's menu record at +0x24,
its cursor an s8 at +5) rather than at fixed frames: Attack is A on the ring, then A on
the target menu (ring state 4) until it closes; Guard is LEFT once the cursor rests,
then A once it has moved. In Dolphin a press in the frame a ring opens is dropped, and
an Attack left at its target menu holds the round for good (two stalled replays,
2026-11-16). The sync waits up to 6000
frames for a battle's end (the main mode back to 6), since a cast battle plays at its
own pace; without that the replay gave up after 240 frames, and the results screen's
presses landed in Dolphin's battle, which ran about 450 frames longer than the port's
(2026-11-16).
