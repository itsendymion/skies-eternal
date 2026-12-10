# Live battles: a real-time battle mode for Skies of Arcadia Eternal

Status: **design, with a first prototype on main** behind `--live-battles`
([live-battles.md](../live-battles.md); 2026-11-16). What the prototype found, and
what it changes in this design, is in
[its own section](#what-the-prototype-found-and-what-changes): read that first if you
know the rest. (Written 2026-11-15; updated 2026-11-16 for the finished
restructure, to spell out free movement, with the answers to most of its open
questions, which are now the battle page [game/battles.md](../game/battles.md), and
with how moves with an area pick who they hit, traced in runs on the Mac).
Asked for by Endymion on 2026-11-15:
real-time action that slows down while the command menu is open, built first as an
optional single-player mod. It follows the entry in the after-parity list
([milestone-3-plan.md](../milestone-3-plan.md), section 5): "Attacks are positional but
the player can't position anyone, so a lot of combat is hoping enemies stand in the cone
in front of Aika for Alpha Storm."

"Live battles" is a working title. The mode is off by default, and with it off the game
plays exactly as it does today.

Where the facts come from: the sections on how the game works today are read from the
port's code (`src/game/battle`) and the decompiled source
(`extern/skiesrebuilt-direct/src/matching/`). Almost none of it has been confirmed in
a run for this purpose, and each table says so. Things every player knows (spells cost
1 MP, the moonstone colours) are stated as that. Everything under "The design" is a
proposal.

## The short version

- **Time flows, and the command ring slows it.** You move one party member freely,
  strike with a button and guard with another. Opening the game's own command ring
  slows battle time to a tenth (or stops it, as an option) while you pick a spell, an
  S-move or an item for anyone in the party.
- **The round becomes a bell.** A classic round is "everyone acts once, then upkeep".
  Live battles keep the upkeep and put it on a clock: every 8 seconds of battle time
  the bell rings and the game's own end-of-round code runs (Spirit recovery,
  regeneration, statuses ageing, the round counter that boss scripts read). Nothing
  that counts in rounds needs new data.
- **Spirit is still the one shared gauge, and only you spend it.** Spells and S-moves
  cost what they cost today. Allies fight on their own but never touch the gauge
  unless you tell them to. Fighting well (the right moonstone colour, a guard timed to
  the hit) feeds the gauge a little on top of the bell.
- **Position is finally yours.** The game already places all twelve combatants on a
  hidden 9 by 9 board and walks them around it. Live battles hand you the piece.
  Enemy attacks show where they will land before they do, so you can step out of them
  and line enemies up for your own.
- **Same numbers.** Hits, damage, elements, statuses and enemy decisions run through
  the game's own functions. Enemy data and boss scripts are not rewritten; a small
  table of live-only values (wind-up times, movement) sits beside them.
- **Movement is free.** The leader moves with the analogue stick anywhere on the
  battlefield, with no grid to see or snap to. The cells stay underneath as the
  stage's map of where nobody can stand and as what the enemies' own movement code
  thinks in.
- **A prototype is playable** (2026-11-16, `--live-battles`). It showed that moving
  feels right, that the classic code runs happily outside its round, and that a
  strike played as a classic attack is far too slow and blocks everyone else. The
  answer is **light hits**: weapon blows of the mode's own that overlap, built the
  same day ([below](#what-the-prototype-found-and-what-changes)). Their swings are
  still long; the second pass cuts them to about a second.

## Goals, and what this is not

1. **Still Skies.** The same party, stats, gear, spells, S-moves, items, enemies and
   rewards. A save works in either mode, and the mode can be switched between battles.
2. **Short fights are short.** A random encounter should take 15 to 30 seconds, not
   the minute or two of menus and animations it takes now. A boss should take 2 to 5
   minutes and feel like a fight with phases.
3. **The Spirit gauge stays the heart of it.** One gauge, shared, visible, and the
   decisions about it are the player's.
4. **Positioning is a skill instead of luck.**
5. **Optional, removable, and proven not to change the classic game** when off.

What it takes from the game that inspired the request is two things only: the action
is real-time, and time slows while the command menu is open. It does not take that
game's gauges, its stagger system or its paired abilities. Everything else here is
built from what Skies already has: the shared Spirit gauge, the round, the moonstone
colours, the board and the enemy scripts.

Out of scope: ship battles (they stay as they are; their own revamp comes after this
one), multiplayer, new animations and new enemy data. The first version uses only the
motions and effects on the disc.

## How battles work today

This is the ground the design stands on, in short. The fuller account, with the
command kinds, the weapon attack's steps and the targeting codes, is the battle page
[game/battles.md](../game/battles.md). The game's own vocabulary is used from here
on: a **slot** is one of twelve combatants (0 to 3 the party, 4 to 11 the enemies).

This document calls functions by address (`fn_8000A118`), as the decomp and the other
documents do. Since 2026-11-16 the ones that are understood have names in the code
(decision [0022](../decisions/0022-function-names.md)), and
`python3 tools/port/names.py find fn_8000A118` gives the name and where it is
(`battle_mode_state_machine`). They live in the consolidated module
(`src/game/battle`, 28 sources since 2026-11-15). The ones this design leans on are in
`game_over.c` (the state machine), `mld_references.c` (the phase handlers, the order
builder, the upkeep, Spirit recovery, the results), `board_ai.c` (the board's set-up,
the start mode, the enemy script and its tests), `pieces.c` (paths, reach, the hit
chain), `command_actions.c` (damage), `slot_state.c` (the command ring and the S-move
list) and `battle_camera.c`. The file names came from a first pass and don't all
describe what is inside.

### The round loop

The battle mode's state machine (`fn_8000A118`) runs a ten-entry phase table
(`lbl_802DAE50`, indexed by `lbl_8034733C`) once the intro is over.

| Phase | What it does | Function | Source |
| --- | --- | --- | --- |
| 0 | Sets the sequence up: twelve command records, the first mode | `fn_80071990` | decompiled source |
| 1 | The party chooses: the command ring opens for each member in turn, and B goes back to the previous member | `fn_800715F0`, `fn_8007181C`, the ring task `fn_8007CAB0` | the decomp; the ring from port runs (the spell tests) |
| 2 | Builds the round's order: each enemy's script picks its command, every combatant gets a priority key, and the sorted list goes to `lbl_803092F4` | `fn_80070C18` | read from code |
| 3 | The next slot in the order starts its action: the party's command task or the enemy's is queued on the slot's board piece | `fn_800708C0` | read from code |
| 4 | Waits for that action to finish | `fn_80070848` | decompiled source |
| 5 | After an action: removes the fallen, ends the battle if a side is gone, else moves to the next slot in the order, or to upkeep when the order is used up | `fn_8007050C` | decompiled source |
| 6 | End-of-round upkeep: regeneration, the per-round cost of a charging member, statuses and countdowns age, resistances return to their saved values, Spirit recovers, then the next round starts | `fn_8006FD6C` | read from code |
| 7 | Victory: the results screens and rewards | `fn_8006F4B0` | read from code |
| 8 | The party lost: fade out, then the game-over prompt | `fn_8006F424` | decompiled source |
| 9 | A side ran: fills the battle result and leaves | `fn_8006F020` | read from code; "ran" is the roaming enemies thread's reading |

The order of the table is the decomp's, read from the retail ELF (its note for
`fn_8000A118`).

Four details matter for the design:

- **The order.** A guarding member gets its guard bit when the order is built and
  isn't in the order at all. Commands the game marks as going first (the classifier
  `fn_8006EE54`: the party's Run, S-moves whose record marks them, six enemy moves and
  Prophecy) take fixed places at the head of the round. Everything else sorts by the
  combatant's Quick (member +0x88) plus a random spread of up to half the average
  Quick. So Quick only decides who goes first; everyone still acts once.
- **The commands.** A command record's kind is the command's place on the ring: 0
  Focus, 1 Magic, 2 S-Move, 3 Attack, 4 Guard, 5 Items, 6 Run, and 8 for Vyse's
  special commands. 11 is "can't act" and 12 an enemy's action. Each has its own
  handler, picked by `fn_80086C68`.
- **Enemies choose late.** The enemy scripts run in phase 2, after the party has
  committed and before anything resolves.
- **One action at a time.** There is one acting slot (`lbl_80347334`), and an action
  owns the camera until it ends.
- **First strikes and ambushes.** A random battle rolls a start mode when its board is
  built (`fn_80010CF4`, into `lbl_80347344`): the party strikes first, the enemies
  strike first, or normal. In the first two, only the favoured side acts in round one
  (the order is built from that side's slots alone, and an ambush skips the command
  phase), the other side starts with its back turned, and the mode returns to normal
  at the end of the round. [game/random-encounters.md](../game/random-encounters.md)
  has the chances and the functions. (Read from code by the roaming enemies thread,
  not yet seen in a run.)

### Spirit

The battle's Spirit is three 16-bit values in the battle set-up record
(`lbl_80347390`): the limit, the current value and the displayed value. At upkeep
`fn_8006EF48` adds, for every party member able to act, that character's Spirit value
from the party table plus the member's bonus, and caps the total at the limit. Focus
(`fn_80085ADC`) adds the 16-bit value at +0x1C of the member's party record, once, when
its motion plays. The S-move list (`fn_8007BC6C`) greys out what the gauge can't pay
for. (Read from code and
the decomp; the addresses were confirmed with cheat watches in the spell tests,
[spell-tests.md](../spell-tests.md).)

### Hits and damage

One chain resolves every weapon hit (`fn_80081B94`, `fn_80010B64`, `fn_80010A40`,
`fn_800108EC`; the decomp):

- **Hit or miss:** a roll out of 100 against (100 - attacker's hit + target's dodge) / 2,
  and only targets able to dodge can be missed. A second roll can make it a critical.
- **Power:** attack times 2, minus defence.
- **Spread and element:** 97.5% to 102.5% of power at random, then scaled by the
  target's value for the attack's element (six values, one per moonstone colour, in
  tenths).
- **Guard:** halved when the target's guard bit is set (bit 0 of the member's flags).
  Choosing Guard sets that bit at the start of the round.
- **Cap:** 9,999.

After a hit the target may pick a reaction (`fn_8002EB4C`): a counterattack is one of
them (seen in runs, [lessons/battle-rng-divergence.md](../lessons/battle-rng-divergence.md)).

### The board

Fans know that characters wander the battlefield between turns and that area attacks
hit whoever happens to be standing in them. Here is how it works underneath. (Read
from the decomp's notes on `fn_800840BC`, `fn_80084570`, `fn_800842A0`, `fn_80083878`,
`fn_80082D8C` and `fn_8008C21C`. Those notes call the pieces "ships"; they are the
twelve battle slots, created by the battle's own set-up. Not yet watched in a run.)

- The battlefield is a **9 by 9 grid of cells** inside a ring of walls (11 by 11 with
  the walls). Each stage supplies its own cell map, so a stage can block cells.
- Every slot is a **piece** with a cell, a previous cell, a path and a footprint. Large
  enemies cover several cells.
- At the start each piece takes its cell from the formation's start table, or a random
  free one when the table gives none: the party in one half of the board (rows 6 and
  up), the enemies in the other (rows 1 to 5).
- A piece moves by a path search across free cells towards another piece, and the game
  measures reach as a cost in cells (the longer of the two distances plus half the
  shorter).
- Two helpers turn a cell into a world position.

So the positions the player can't control today are real, simulated and already used
for reach. Live battles don't have to invent a battlefield. They have to hand over a
piece.

### Enemy decisions

Each enemy kind's config record (0x20C bytes, from the `ecinit`/`ebinit` files or the
encounter and event files) carries a small script of six-byte records
(`fn_8008A424`; decompiled source). A record is either a **condition** (run a numbered test,
then branch) or an **assignment** (use this command, with this numbered target
picker). The tests are a readable list, among them:

- random chances from 11% to 91%;
- the round counter equals 3, 4 or 8, or is at least 5;
- some enemy is at or below a half, or a quarter, of what looks like its HP;
- this enemy is the last one, or at most three enemies remain;
- a party member has a given status;
- the party's Spirit is at or below a quarter or a half of its limit, or full
  (`fn_8008B470`, `fn_8008B4A0`, `fn_8008B4D0` read the battle's Spirit record). Some
  enemies can be written to react to how much Spirit the party is holding.

Target pickers are numbered the same way (one prefers Aika, else a random able member).

### Two ways an action is played

**A weapon attack is a state machine on the attacker's piece** (`fn_80086308`, read
from code 2026-11-16). It plans a path to the target, walks it a cell at a time
(motion 4), and when the attacker touches the target it dispatches the target's
reaction and starts the swing (motion 5, or 6 for a critical). When the swing ends it
queues the damage number, takes a counterattack if one comes (motion 18), waits for
both pieces to settle and reports the turn done. Every piece has the same numbered
motions, so one state machine serves every character and weapon.

**Spells, S-moves, items and enemy specials are scripts.** Their handlers queue an
effect, and what the effect shows (motions, effects, sounds, camera moves, where the
magic appears) is a list of named commands run by a command task: `MOT PLAY(FP)`,
`CAMERA EFFECT`, `SE REQUEST`, `OFFSET MOVE`, `MAGIC HAICHI` and dozens of others,
with their records in the `.std` files (the decomp for `fn_80036A38` and its
neighbours; decision [0010](../decisions/0010-battle-objects-and-data.md)).

That split is good news for this design: the action a live fight needs most often is
the simple one.

### Cameras and music

The battle has a pad-controlled orbit camera already: the target camera
(`fn_800125A8`) keeps the eye on a circle around its target and turns and raises it
from the C stick and the triggers. The overview camera (`fn_80014474`) frames all the
actors from their extents. Both are documented above their definitions.

In boss fights a music task (`fn_8007D42C`) watches everyone's HP every frame and
switches the music between even, danger and winning
([game/audio.md](../game/audio.md)). It reads HP, not turns, so it works unchanged in
a real-time fight.

## The design

### Time: steps, the bell and readiness

**Battle time** is counted in the battle's own simulation steps, never in wall-clock
time, so a recorded session replays exactly as the classic game's do. The game steps
30 times a second ([high-frame-rate.md](high-frame-rate.md)), so the 8-second round
below is 240 steps.

**The bell.** One round lasts `round_seconds` of battle time (8 by default). When it
ends, the bell rings at the next moment no S-move or other scene action is playing, and the
classic phase-6 upkeep runs as it is: Spirit recovery, regeneration, statuses and
countdowns age by one round, resistances return, and the round counter goes up by one.
The Spirit gauge shows the bell as a thin ring filling around it.

Everything in the game that counts rounds keeps its numbers: a status that lasts three
rounds lasts three bells, and a boss script that waits for round 4 waits for the
fourth bell.

**Readiness.** Every combatant has a readiness meter. It fills once per round for a
combatant of average Quick, faster or slower by its Quick relative to the average of
everyone in the fight (held between 0.6 and 1.6 times). A full meter is the turn that
combatant would have had this round.

- For a party member a full meter is one **command charge**. A member holds one charge
  at most. Magic, S-moves, items and Run spend it. Moving, striking, guarding, changing
  moonstone colour and Focus do not.
- For an enemy a full meter means its script runs and it starts its next action.
- Meters start at random levels, using the same random spread the classic order uses,
  so enemies don't all act on the same step.
- **First strikes and ambushes** keep their start mode and their facings, and the free
  round becomes a head start. The favoured side starts with full readiness (for the
  party, a command charge each) and the other side starts empty and fills at half
  speed until the first bell, which returns the mode to normal as the classic upkeep
  does. Strikes on a combatant whose back is still turned can't be guarded. After a
  first strike the escape roll always succeeds, as it does now. The start mode is also
  what [roaming enemies](roaming-enemies.md) sets from how the player touched the
  enemy, through its `battle_start_mode` hook, so the two designs meet here and
  nowhere else in the rules.

So the party as a whole has the four commands a round that it has today, and Quick
does more than it used to: a quick character really does act more often. Spells that
raise or lower Quick become things you can feel.

### Movement is free, and what the cells are still for

The leader's position is a point in the world, moved by the analogue stick at any
angle and any speed up to a run. There is no grid on screen, no snapping and no
cell-by-cell stepping. Allies and enemies move the same way on screen: they walk
smooth lines, not cell to cell.

The 9 by 9 board stays underneath, unseen, for four jobs:

- **Where nobody can stand.** The stage's blocked cells and the outer wall are the
  battlefield's collision. The leader slides along their edges.
- **Enemy and ally navigation.** The path search and the reach measure the game
  already has work in cells. An enemy plans its route in cells and walks it as a
  smooth line; live battles don't write a second navigation system.
- **Who is in the way.** A piece's footprint is the cells it covers. The leader is
  kept out of an occupied footprint by a circle around the piece, sized from it, so
  walking round a large enemy feels like walking round a body, not a block of squares.
- **Handing over to the classic code.** A scene action (an S-move, a super) runs
  through the classic handlers, which expect every piece to have a cell. When one
  starts, each piece takes the free cell nearest to where it stands, and when it ends
  the leader carries on from where the action left the piece.

Areas are the other half of this, and the game turns out to do most of the work
already (traced 2026-11-16; [game/battles.md](../game/battles.md#who-is-inside-an-area)).
Three things are true of the classic game:

- **An area is made of cells, read from where the models really stand.** Every frame
  each character writes its id into the cell under its feet, from its world position,
  into a 9 by 9 grid that is separate from the rules' board. A move's area is a square
  of those cells around the target (3, 5 or 7 on a side), or one, three or five lanes
  running from the caster through the target to the edge of the field, or a cone.
- **It is decided late.** The rules work out a result for everyone on the target
  side; the move's effect picks who it really reaches at the moment its hit command
  runs, part-way through the animation, and the rest are let off.
- **Alpha Storm is three lanes**, from Aika through her target and on.

So free movement needs nothing new here. A leader who has walked somewhere is filed
under the cell they are standing in on the next frame, and every classic move with an
area, the party's and the enemies', finds them there or doesn't. Live battles judge
an area by the cell under your feet, exactly as the game does, and the marker drawn
on the ground is those same cells or lanes, so what you see is what is tested. A cell
is 15 units, about a body's width and a bit; if that much slack feels wrong in play,
the three collectors (`fn_8001D628`, `battle_target_sweep_task`, `fn_80018178`) are
the only places to change, to test distances from the characters' positions.

Because the choice is made when the effect's hit command runs, a live enemy attack
with an area already "lands" at a moment in its animation, and whoever has left the
cells by then is let off by the game's own code. Stepping out of a marked area is the
classic rule, given time to happen in.

### What you do in real time

You lead one party member; the other three fight alongside (see
[Allies](#allies)).

| Action | What it does | Built on |
| --- | --- | --- |
| **Move** | Free movement over the board's area on the stage. Pieces block each other by their footprints, and the stage's blocked cells stay blocked. | The board's cell map and cell-to-world helpers |
| **Strike** | A weapon attack on the locked target when it is in reach, with the weapon's own attack motion. No charge, no Spirit. | The weapon hit chain, unchanged |
| **Guard** | Held. Sets the member's guard bit, so damage is halved by the game's own damage code. Movement slows to a walk. | Member flag bit 0 |
| **Timed guard** | Guard pressed just before a hit lands: the hit is guarded and the member answers with the game's counterattack if the attacker is in reach. | The reaction pick (`fn_8002EB4C`) |
| **Dash** | A short burst of movement to get out of a marked area. It gives no invulnerability by default. | The run motion |
| **Focus** | Held, standing still. Channels Spirit (below). | The classic Focus amount (party record +0x1C) and motion 9 |
| **Moonstone dial** | Changes weapon colour at once, free, as now. | The classic colour change |
| **Lock on** | Chooses the target. Soft by default: it moves to the nearest enemy in front of you when the target falls. | The classic target cursor's order |
| **Switch leader** | Take over another party member at once. | |

**Strike damage.** In the classic game a weapon attack is a whole turn. In live
battles a leader who never stops swinging would do several turns' worth each round, so
one strike does a share of a classic attack:

    strike damage = classic damage x (strike time / round time) x leader bonus

With the leader bonus at 1.5, a leader who strikes without pause does one and a half
classic attacks a round, and an ally on its own does about one. Enemy HP is untouched,
so a fight lasts about as many rounds as it does today, and a round lasts 8 seconds.
The hit and miss roll, the critical roll, the element scaling and the cap all apply to
each strike as they do now.

**Timed guard and the counter stat.** Today a counterattack is a chance (one that
builds with every hit taken since the last counter, as the prototype stage found:
[the battle page](../game/battles.md#when-the-damage-lands)). In live
battles the same stat sets how wide the timed-guard window is: a character built to
counter has a generous window, and gear that raises the chance widens it. A guard held
without timing keeps the classic chance. This keeps counter builds meaningful and makes
them a matter of skill. A hit lands on one of the game's 30 steps a second, which is
coarse for a timing window, so the press is stamped with the picture it was made in
and judged to about 8 ms
([true-high-fps.md](true-high-fps.md#live-battles-and-ship-combat)).

**Missing still exists.** An attack that the dodge roll says misses still misses, for
the party and for enemies, with the dodge motion the game already has. Timing and
position add ways to avoid damage; they don't remove the stats.

### The command ring in slow time

Opening the ring slows battle time to `ring_time_scale` (0.1 by default; 0 is a full
stop). The ring is the game's own wheel with its own help texts, drawn at full speed
while the fight crawls behind it.

- The ring belongs to the leader when it opens. L and R turn it to another
  member, so you command the whole party from one place without changing who
  you lead.
- **Magic**, **S-Move** and **Items** open the menus they open today, with the same
  availability rules (the S-move list greys out what the gauge can't pay for). A
  member without a command charge shows their readiness filling in place of the menu.
- Choosing a target uses the stick to move between targets, as now. For anything with
  an area, the area is drawn on the ground before you confirm, and you can see who is
  standing in it. This is the answer to Alpha Storm: you see its three lanes running
  from Aika through the target, and you could have walked her to where they catch
  three of them.
- **Attack** and **Guard** leave the ring, since they are on buttons. Their places are
  taken by **Orders** (the allies' standing orders) and **Focus** for a member you are
  not leading.
- **Run** stays. The party stops fighting and the classic escape roll is made after a
  two-second channel. A failed roll leaves the enemies that time for free, and, as in
  the classic game (`fn_800858B8`), leaves the whole party guarding: here, until the
  next bell or until you act.
- Closing the ring returns to full speed over a few steps, not at once, so a hit that
  was about to land is not a surprise.

Commands take effect in one of these ways:

| Kind | Classic | Live |
| --- | --- | --- |
| Whatever the game marks as going first | Fixed places at the head of the round | At once, no wind-up |
| Items | In the round's order (`fn_80070C18` applies some before the round starts) | At once, no wind-up: a choice made here, so that a heal arrives when it is asked for |
| Spells | Sorted by Quick | A cast: the caster stands and plays the cast motion, then the spell goes off. A hit doesn't break the cast by default. |
| S-moves | Sorted by Quick | A **scene action**: battle time stops for everyone else and the S-move plays with its own cameras, as it does today |

### The Spirit gauge

Spirit keeps its meaning and its numbers. What changes is when it arrives.

- **The bell** gives exactly what a classic round gives (`fn_8006EF48`, unchanged).
- **Focus** gives what classic Focus gives (the member's own value, which the classic
  handler adds in one go), spread over the time held: hold it for a full round and you
  get the classic amount. Being hit while channelling loses the
  part in progress. It is the same trade as today (give up acting to fill the gauge),
  made a risk you manage by where you stand.
- **Flow** is new: small amounts for fighting well.
  - A strike in a colour the target is weak to.
  - A timed guard.
  - Leaving a marked area before it lands.

  Flow is counted in fractions and capped at half of what the bell gave that round, so
  S-move pacing can't run away. `sp_flow` scales it, down to nothing for anyone who
  wants the classic economy exactly.
- **Only the player spends it.** See [Allies](#allies).
- S-moves that need a full gauge keep that rule. With flow, a full gauge comes from
  playing well, which is the moment those moves should be for.

Costs don't change: a spell is 1 MP from the caster and its Spirit cost from the
gauge, and an S-move is its Spirit cost.

### Moonstones

The six colours (green, red, purple, blue, yellow, silver) keep doing what they do: a
weapon's colour is its attack element, and the target's six element values scale the
damage.

- **The dial.** Holding the moonstone button shows six petals, one per colour the
  party owns; a flick of the stick picks one for the leader. Holding the button a
  moment longer applies it to the whole party. Changing colour is free and instant, as
  it is in the classic game. Battle time does not slow for the dial.
- **Reading the enemy.** The locked target shows its element icon by its name, in
  the game's own element icon colours (`fn_80025518`). A weak hit sparkles in
  the weapon's colour and feeds a little Spirit.
- **Colour is never the only signal.** Each element has its icon as well as its
  colour, and the dial's petals keep fixed positions, so the system reads without
  colour vision.
- **Magic experience** is awarded by the results code as it is now (`fn_8006F4B0`),
  and the rule turns out to suit this mode. At victory, each standing member's weapon
  colour at that moment gives every standing member experience in that colour (double
  for the weapon's owner). Only the colour held at the end counts, so swapping to
  exploit a weakness mid-fight costs nothing, and the classic habit of setting four
  colours before the last blow still works. The dial's whole-party flick is the one
  thing to watch: it puts everyone on one colour, so the HUD shows the colours that
  would be trained if the fight ended now.

### Magic and statuses

All 36 spells work from the ring with their classic costs, targets, effects and
formulas.

- A spell's area is decided when it goes off, from where everyone is standing then.
- Statuses keep their flags and their lengths in rounds. A member who can't act in the
  classic game (the "can't act" flags the order builder skips) can't be led: control
  passes to the next able member until it wears off.
- Effects that last "this round" (a shield S-move, a guard-all) last one full round
  from the step they start, not until the next bell, so using one late in a round is
  not a waste.
- Regeneration and damage over time tick at the bell, as they do at upkeep now.

### Items

Items come from the shared inventory through the ring, cost a command charge and no
Spirit, and take effect at once. Any member with a charge can use one, so a party with
four charges can still heal four times in a round, as it can today.

### S-moves

S-moves stay the spectacle they are. Choosing one spends the member's charge and the
Spirit, battle time stops for everyone else, and the sequence plays with its own
cameras and effects. Its hits resolve against whoever is in its area when it starts.

`cinematics` chooses how much is shown: **full**, **short** (the sequence at double
speed after the first time each S-move is seen in a session) or **first time only**.
This is the same wish as "faster ship combat animations" and can share its switch.

### Allies

Allies fight on their own with strikes, movement and guards. Each has a **standing
order**, set from the ring's Orders page or with the D-pad:

| Order | The ally |
| --- | --- |
| **Fight** | Strikes the leader's target, or the nearest enemy. Steps out of marked areas when it can. |
| **Cover** | Stays near the leader, guards marked attacks, strikes only what comes close. |
| **Focus** | Falls back to the party's rows and channels Spirit. |
| **Hold** | Stays where it is and guards. |

The rule that makes this Skies: **an ally never spends Spirit, MP, an item or its
command charge on its own.** The gauge is shared, so one ally's bright idea would cost
the whole party its S-move. Their charges wait for the player, who spends them through
the ring. One option relaxes this, for players who want less to manage: `ally_heal`
lets an ally use the cheapest healing item or spell when someone drops under 30% HP.

An ally's guard is as good as the classic counter and dodge stats make it; they don't
get the player's timed guard.

If the leader falls or can't act, the lead passes to the next able member without a
pause.

### Enemies

Enemies keep their data and their scripts.

1. **Readiness fills.** The script runs (`fn_8008A424`) and gives a command and a
   target picker, as it does in the classic order builder. It now reads the fight as
   it is at that moment, not as it was at the top of the round.
2. **Wind-up.** The enemy shows what is coming for a time that depends on the kind of
   command: the attack's name on the banner the game already uses for enemy moves, a
   marker on the ground for an area, a line to the target for a single hit, and a
   sound. A melee attacker walks into reach during the wind-up, on the board's own
   path search.
3. **Release.** A single-target attack follows its target until release and can be
   guarded or met with a timed guard. An area attack fixes its place at the start of
   the wind-up and hits whoever is still inside.
4. **Recovery.** A short pause, then readiness starts again.

Between actions enemies reposition on the board with the movement they already have.
Large enemies are obstacles, as their footprints make them.

**Live-only values.** Wind-up length, recovery, movement speed and whether an enemy
moves at all are not in the game's data. They live in a small table of our own, keyed
by enemy kind, with defaults derived from the enemy's stats and command kinds, so an
unlisted enemy works. The table holds only our numbers, so it can be in git, and it is
the first piece of battle data a mod could override.

| Value | Default | For |
| --- | --- | --- |
| Wind-up, basic attack | 0.6 s | time to guard |
| Wind-up, special or spell | 1.2 to 2.0 s by power | time to move |
| Recovery | 0.5 s | an opening to strike |
| Movement | by Quick | how hard it is to keep away from |
| Anchored | no | enemies that should never walk |
| Tempo | 1.0 | readiness multiplier |

### Bosses and scripted battles

- **Round-counted behaviour** works through the bell with no change.
- **Supers** are scene actions, like the party's S-moves: a long wind-up with the
  move's name, then battle time stops and the sequence plays. `cinematics` applies to
  them too.
- **Scripted moments** (a boss that talks mid-fight, a forced first turn, a tutorial
  prompt) stop battle time and play as they do now.
- **A pin list.** Event battles are numbered (the event row in `epevent.evp`). The
  live-only table can pin a battle to the classic system. Tutorials start pinned, and
  any fight that misbehaves can be pinned without holding up the mode. The goal is an
  empty list.
- **Bosses get entries in the live-only table** as the playthrough reaches them:
  longer tells for the attacks that wipe a party, anchoring for the ones that should
  hold the middle of the board, and a higher tempo where 8-second rounds make a boss
  too passive.
- **The boss music** follows HP as it does now.

A boss fight should read as: learn the tells in the first round, build Spirit while
keeping out of the big hits, then spend it when the boss is recovering.

### Camera

- **Follow camera.** Behind and above the leader, on the orbit circle the target
  camera already uses, turned so the leader and the locked target are both in frame.
  The right stick orbits and raises it, which is the input that camera reads today. It
  pulls back by the actors' extents (the overview camera's measure) when more enemies
  or a large one need to fit.
- **Ring open.** The camera rises a little so the board and the area markers read
  clearly.
- **Scene actions** keep their own cameras, then hand back with a short blend.
- **Classic camera option.** `camera = cinematic` keeps the roaming overview and lets
  the leader auto-approach the locked target, for players who want the look of the
  original with the pace of the new mode.
- The live cameras draw nothing from the battle's random number generator. The
  classic cameras do (an extra roll by the overview camera is how one port bug showed
  up against Dolphin), and keeping the live ones out of it keeps battle logic and
  presentation apart.

### Controls

The GameCube pad is the reference, since that is what the game reads. Modern pads map
through aurora's controller layer as they do now. The keyboard column is today's
default layout ([README](../../README.md)); every binding becomes changeable when the
options table has a bindings page.

| Action | GameCube pad | Keyboard (default) |
| --- | --- | --- |
| Move | Control stick | Arrow keys |
| Camera | C stick | I, J, K, L |
| Strike | A | X |
| Dash; back, in the ring | B | Z |
| Command ring (hold, or tap to toggle) | X | C |
| Moonstone dial (hold and flick) | Y | S |
| Guard (hold) | R | W |
| Lock on; hold and flick the C stick to change target | L | Q |
| Focus (hold) | Z | D |
| Switch leader | D-pad left and right | F and H |
| Orders: all Fight, all Cover | D-pad up and down | T and G |
| Pause | Start | Return |

In the ring: the stick turns it, A accepts, B goes back, and L and R turn it to another
member. L + R + Start still opens the cheats menu
([decision 0020](../decisions/0020-cheats-menu.md)); the game is blinded while that is
open, as now.

Keyboard play has eight directions of movement, so `auto_approach` (below) defaults to
on when no controller is connected.

### HUD

The classic HUD's pieces stay where players know them: the party's HP and MP plates
and the Spirit gauge. Live battles add:

- a readiness arc on each party plate, and a pip when the charge is ready;
- the bell ring around the Spirit gauge;
- the locked target's name, HP bar, element icon and readiness;
- ground markers for areas, lines for single hits and the move-name banner;
- each ally's order as a small icon on its plate.

Everything 2D uses the edge pins the widescreen work built
(`src/game/include/widescreen_pin.h`, [widescreen.md](../widescreen.md)), so the HUD
is laid out once for 4:3 and wide screens.

## Accessibility and difficulty

The classic game has no difficulty setting. Live battles add presets for the new
skills only; none of them changes experience, gold or drops.

| Preset | For | Settings |
| --- | --- | --- |
| **Wait** | Players who want to think, or can't play fast | The ring stops time. Auto-strike and auto-approach on. Allies may heal. Wide guard windows, long tells. |
| **Standard** | The default | The ring slows time to a tenth. |
| **Rogue** | Players who want to be tested | The ring slows to a third. Normal windows, shorter tells, enemy tempo 1.2, casts can be interrupted. |

Every setting is also its own option. Names are provisional and all go in the options
table.

| Option | Values | Default | What it does |
| --- | --- | --- | --- |
| `battle.mode` | classic, live | classic | Chooses the system for the next battle |
| `live.ring_time_scale` | 0 to 0.5 | 0.1 | Battle speed while the ring is open; 0 is a full stop |
| `live.ring_hold` | hold, toggle | toggle | How the ring button works |
| `live.round_seconds` | 5 to 15 | 8 | Length of a round |
| `live.auto_strike` | off, on | off | The leader strikes the locked target without presses while in reach |
| `live.auto_approach` | off, on | off | The leader walks into reach of the locked target |
| `live.auto_guard` | off, on | off | The leader guards marked single hits at the classic value (no timed guard) |
| `live.hold_to_toggle` | off, on | off | Guard and Focus become toggles |
| `live.guard_window` | 0.5x to 3x | 1x | Width of the timed-guard window |
| `live.telegraph_scale` | 0.5x to 2x | 1x | Length of enemy wind-ups |
| `live.enemy_tempo` | 0.5x to 1.5x | 1x | How fast enemy readiness fills |
| `live.damage_taken` | 25% to 200% | 100% | Scales damage to the party |
| `live.sp_flow` | 0% to 200% | 100% | Scales Spirit from flow |
| `live.ally_heal` | off, on | off | Allies may heal on their own |
| `live.dash_invulnerable` | off, on | off | The dash avoids hits during its first steps |
| `live.cast_interrupt` | off, on | off | A heavy hit breaks a cast |
| `live.lock_on` | soft, hard | soft | Whether the lock moves by itself |
| `live.camera` | follow, cinematic | follow | Camera style |
| `live.cinematics` | full, short, first time only | full | How much of S-moves and supers is shown |
| `live.camera_shake` | off, on | on | Shake on heavy hits |
| `live.reduce_flashes` | off, on | off | Softens full-screen flashes in effects |
| `live.telegraph_cues` | visual, visual and sound | visual and sound | A sound for each kind of wind-up |

Other points:

- **One hand.** With auto-approach, auto-strike and toggles on, a fight can be played
  with the ring button, the stick and A.
- **No colour-only information.** Elements carry icons; area markers use shape and
  outline as well as colour; a marker's edge thickens as release nears, so timing can
  be read without the sound.
- **Input buffering.** A press made in the last few steps of a strike or a dash is
  kept and acted on when it ends.
- **The cheats still work.** Easy battles, invincible and sparring write the member
  records, which live battles read like everything else ([cheats.md](../cheats.md)).

## How it hooks into the code

Live battles are a feature in the sense of the
[architecture plan](../architecture-plan.md): one folder, `src/features/live_battle/`,
behind an option, naming no retail address, and reaching the game only through the
plan's three seams. This section says what it needs from each. The battle module is
consolidated (2026-11-15). The options table, the hooks and the game-state interface
are still to do in the plan, so the prototype adds the few it uses, in the shape the
plan describes, as the roaming enemies prototype did for its own.

### Options

The table in the previous section, registered with the options table, so the command
line, the settings file and the future in-game settings menu all show it.

### Hooks

`battle_set_up` and `pad_read` are in the plan's list already. The others are new.
[Roaming enemies](roaming-enemies.md) adds `battle_start_mode` and `battle_ended`,
which this mode also listens to. Each is a call the battle code makes;
with no subscriber the game does exactly what it does now.

| Hook | Called | Live battles use it to |
| --- | --- | --- |
| `battle_set_up` | When the members and the board exist | Create the live state: readiness (from the start mode), leader, orders |
| `battle_phase` | Before the state machine runs a phase handler; a subscriber may say it handled the phase | Replace phases 1 and 2 (choose, then order) with the live scheduler, and decide what follows phases 5 and 6 |
| `battle_ring_open`, `battle_ring_close` | The command ring task starts and ends | Set the battle time scale; add the member switch and the Orders page |
| `battle_action_begin`, `battle_action_end` | A slot's action starts and ends, with the slot, the command and the targets | Spend charges, show tells, stop and restart battle time for scene actions |
| `battle_hit` | After the hit chain has its result and before it is applied; a subscriber may change it | Timed guard, strike scaling, Spirit from flow |
| `battle_round_end` | The upkeep has run | Ring the bell; draw it |
| `battle_camera` | Each step no scene action owns the camera | The follow camera |
| `battle_hud_draw` | With the battle HUD | Readiness, markers, the target plate |
| `pad_read` | Controller 1 is read | The live controls; a recorded session carries them like any others |

### The game-state interface

Typed accessors that the battle module would own. Each is a thin wrapper over
something the code does today.

| Accessor | Gives | Today |
| --- | --- | --- |
| Member | HP, MP, flags (present, able, guarding, statuses), attack, defence, Quick, hit, dodge, the six element values, level | The 0x114-byte member records, `lbl_80309DE4` |
| Spirit | Current, limit; add with the cap | `lbl_80347390`, `fn_8006EF48` |
| Command | A slot's command, its spell, S-move or item, and its target; set and clear | The command records `lbl_80309174` |
| Board | A piece's cell and footprint, cell to world and back, the stage's cell map, who occupies a cell, a path between cells, reach between two pieces | The pieces `lbl_80309700` ([battle_piece.h](../../src/game/include/battle_piece.h)), the grids, `fn_80082D8C`, `fn_80083878` |
| Enemy choice | The command and target an enemy's script picks now | `fn_8008A424` |
| Hit | Resolve one attack between two slots and return what happened | `fn_80081B94` and the chain under it |
| Action | Start a slot's chosen command and report when it is done | Phases 3 and 4 |
| Round | The round counter; run the upkeep | Phase 6 |
| Camera | Place the eye and the look-at; ask who owns the camera | The camera globals `lbl_80309EC8` |

### Battle time

Slowing a fight needs one new thing in the engine: a time scale for the battle's
tasks. Every task a battle creates hangs after the battle's anchor task
(`lbl_80346A98`; the teardown walks them from there), so the scheduler can tell
battle tasks from the rest. The ring, the HUD and the live feature's own input run at
full speed; the battle's tasks step at the scale.

The scheduler steps once per frame, so a scale of 0.1 means one step every ten frames:
a fight that advances in small jumps while the ring is open. That is acceptable for a
mode whose point is "nearly stopped".

Correction (2026-11-15, from [true-high-fps.md](true-high-fps.md#live-battles-and-ship-combat)):
this section first said the 120 fps work would separate the simulation step from
drawing. It did not; `--fps` redraws the graphics stream between ticks. A task draws
in the same call that steps it, so a battle task that is not called on a frame draws
nothing on it. Stepped slow motion, and Wait mode's full stop, therefore need the
battle tasks' last draws kept and replayed on the frames they skip, and smooth slow
motion is the same replay blended between the last two steps. Both stand on the task
markers that document plans for aurora. Live battles should use that and not build
their own.

### Two kinds of action

(The prototype changed the second kind: a live action is not a classic handler run
differently but a light hit of the mode's own. See
[what the prototype found](#what-the-prototype-found-and-what-changes).)

The classic code runs one action at a time, with one acting slot and the camera owned
by the action. Live battles split actions in two.

- **Scene actions** (S-moves, supers, and at first every spell) run through the
  classic handlers exactly as they are: phase 3 starts them, phase 4 waits, phase 5
  clears up. Battle time stops for everything else. This needs no change to the action
  code and is why S-moves can be left alone.
- **Live actions** (strikes, enemy basic attacks, guards, movement) run while time
  flows, several at once. They can't use the classic handlers as they are, because of
  the single acting slot. A live action is run by the feature: move the piece, play
  the motion, call the hit accessor on the motion's hit step, play the reaction.

How cheap live actions are depended on how the classic ones are stored, and the
answer is the convenient one. A weapon attack is not a command list. It is the piece
state machine described above (`fn_80086308`), and its second half is exactly a live
strike: dispatch the target's reaction, play motion 5 or 6, queue the damage number,
take the counter, settle. A live strike is a small state machine of the feature's own
that makes the same calls, with the path and the walk replaced by the player having
walked there. Every character and weapon keeps its own swing, because the motions are
numbered per piece. The classic handler reads its attacker and target from its piece
and the acting slot's command record, so the calls it makes need an **action
context** (who acts, on whom, with what) wherever they read the acting-slot globals;
which of them do is for the prototype to find. Enemy basic attacks go through the
enemy action table and are still to be read.

### What the battle module still needs

The consolidation merged the battle code into 28 sources and proved it unchanged; it
did not name the phases or gather the globals. These are the mode's own first
commits, in the order they help:

1. Name the phases, the command kinds and the start modes.
2. Keep the board in one file with one header: cells, footprints, paths, reach.
3. Make "start this slot's action" and "is it done" callable on their own.
4. Gather the acting-slot globals (`lbl_80347334` and its neighbours) into one
   record, even while there is only one of it.
5. Keep the enemy script chooser free of side effects beyond the command record it
   fills.

None of these changes behaviour, so each fits the "moves only" half of the rule that a
commit either moves code or changes behaviour.

### Keeping the classic game safe

- With `battle.mode` classic, no hook has a subscriber. The replay suite must show the
  same random-number traces and frames with the feature compiled in as without it.
- Live battles write nothing new to the save. Options live in the settings file.
- The live-only table and any icons are the port's own. No retail data is added to
  git.

## Testing without an oracle

Dolphin can't play this mode, so Dolphin can't be the oracle for it. What replaces it:

- **Same numbers, proven.** For a fixed seed, attacker, target and command, the live
  path and the classic path must give the same hit result and damage, because they
  call the same functions. A test asserts it for every weapon, spell and S-move on the
  sparring battle the spell tests use.
- **Effects are still checked against Dolphin**, because they are the same sequences:
  the spell-test comparison ([spell-tests.md](../spell-tests.md)) covers them.
- **Determinism.** A recorded live battle must replay to the same result. All timing
  is in steps.
- **A live autopilot.** `roam` learns to fight in this mode (approach, strike, guard
  marked hits, pick ring commands at random), so soak tests cover it with ASan as they
  cover the classic battles ([soak-tests.md](../soak-tests.md)).
- **Balance telemetry.** A `--trace-battle` log per battle: length, damage dealt and
  taken by source, Spirit earned by source, commands used. The same encounters played
  in classic give the baseline. Targets: random encounters 15 to 30 seconds, bosses 2
  to 5 minutes, Spirit income per round between 100% and 150% of classic, and a party
  that survives the fights it survives today when played at Standard.

## The prototype

One battle, to find out whether this feels right before building any of the rest.

**The battle:** the deck encounter at frame 12114 of Endymion's session on card35, the
one the spell tests use (Vyse, Aika, Fina, Enrique). It already has a recording that
reaches it, sparring flags and comparison tooling.

**In:**

1. The live scheduler in place of phases 1 and 2: readiness for all twelve slots, and
   the bell running the classic upkeep. It has to expect all three start modes in the
   classic data, since phase 0 skips the command phase in an ambush.
2. The leader moving freely on the board's area, blocked by other pieces.
3. Strike on A with the classic weapon attack's motion and scaled damage.
4. The ring on X, slowing battle time by stepping the battle's tasks one tick in ten
   and replaying their last draws on the ticks they skip (see
   [Battle time](#battle-time)). A full stop needs the same replay, so if it isn't
   ready the prototype's ring leaves the fight running at full speed, which still
   tests everything else. Magic, S-Move and Items for the leader, each run as a scene action
   through the classic handlers.
5. Enemy wind-ups for basic attacks: the name banner, a line to the target and a
   delay. Enemy specials run as scene actions.
6. Guard held on R, and the timed guard with its counter.
7. A follow camera on the orbit the target camera already has.
8. Allies on Fight only: each takes a classic Attack when its readiness fills.
   Switching leader.
9. A debug HUD in the ImGui overlay the cheats menu uses: readiness bars, the bell,
   Spirit by source.

**Out:** the moonstone dial (the classic colour change stays reachable), orders, Focus
as a hold, the dash, area markers on the ground (the areas themselves already follow
where everyone stands), bosses and event battles, smooth slow
motion, the real HUD, balance, keyboard polish.

**What it has to answer:**

1. Do movement and strikes feel good with the motions on the disc, or does this need
   new animation before it is worth playing?
2. Can a live strike make the calls the classic attack's state machine makes
   (`fn_80086308`, from the contact step on) while other pieces are acting, or do
   those calls need the action context first?
3. Do the classic handlers run cleanly when started one at a time outside the round
   loop, or do they assume a round around them?
4. Do enemy scripts behave when asked at any moment instead of once a round?
5. Is stepping one tick in ten acceptable until the blended replay exists?
6. Is 8 seconds the right round?

**When:** it can start (2026-11-16). Endymion asked for the function rename to come
first, because it touches every battle source and a prototype branch started before
it would have been rebased across the whole module. The rename is on main (decision
[0022](../decisions/0022-function-names.md)): 887 of the battle module's 1,443
functions have names, the ones this design leans on among them
(`battle_command_weapon_attack`, `battle_phase_build_turn_order`,
`battle_spirit_recover_end_of_round`). The prototype is a feature folder plus a few
hook calls in named files, on its own branch, built and played on the Mac (it needs
the disc). A battle function it has to understand that is still `fn_<address>` gets
its marker titled and its name added as it goes, in a commit of its own. Two things other threads built make
it cheaper: the replay suite has a random battle with spells to prove the classic game
unchanged with the option off ([regress.md](../regress.md)), and `fn_800C1A34` starts
any formation on demand (roaming enemies, step 0), so the test battle needs no
walking around.

**Done first, with no game code touched** (2026-11-16): most of the open questions
were answered by reading the consolidated code, and written up as the battle page
[game/battles.md](../game/battles.md). What is left needs traces on the Mac and is
listed below.

## What the prototype found, and what changes

The prototype is on main behind `--live-battles` (2026-11-16), built in its own thread
from the list above. [live-battles.md](../live-battles.md) has how to play it, its
tunables and its findings from sixteen runs on the Mac. In short:

| Question | Answer |
| --- | --- |
| 1. Do movement and strikes feel right with the disc's motions? | Movement does. A strike does not: played as the classic attack it takes 109 to 186 steps (3.6 to 6.2 s) end to end. The swing itself is 75 steps with the hit 12 steps in; the rest is the target's reaction and the damage number. |
| 2. Can a strike run while others act? | No. Everything plays one at a time through phases 3 to 5, so with three allies attacking each round the leader gets about one strike a round and stands waiting. |
| 3. Do the classic handlers run one at a time outside the round? | Yes. (One freeze, after an enemy calls allies, is a bug of the port's classic battles, being fixed in its own thread.) |
| 4. Do enemy scripts answer at any moment? | Yes, and their commands survive the bell. |
| 5. Is one tick in ten acceptable for the ring? | It works (139 frames on the ring cost 14 steps of battle time). Nobody has judged it by feel yet. |
| 6. Is 8 seconds the right round? | Rounds ran 9 to 13 s, because three or four actions of 4 to 6 s each don't fit in 8. |

So the scheduler, the bell, readiness, the ring, the enemy scripts and free movement
all stand. What fails is one assumption of this design: that a strike could be the
classic weapon attack with its walk removed. The classic attack is an exchange staged
for an audience: the attacker's whole swing, the target's whole reaction, the number,
a pause for a counter, both settling. It owns the one acting slot while it plays.
Shortening it would not make it overlap, and questions 1, 2 and 6 are that one
problem seen three ways.

### Light hits

A **light hit** is the live mode's own weapon blow. It replaces the classic attack for
the leader's strikes, the allies' attacks and the enemies' plain attacks. Spells,
S-moves, items and enemy specials stay scene actions, exactly as now.

- **The swing.** The attacker plays its own attack motion from where it stands.
  Nobody else is held, and no action "starts" as far as the classic phases know.
- **The hit step.** On the motion's hit step (12 steps into the swing in the
  prototype's runs) the target must be in reach, tested then and not when the button
  was pressed. If it is, the game's own resolver rolls the blow
  (`battle_board_attack_resolve`, which already takes its attacker and target as
  arguments: miss, hit or critical, guard, element, the status and counter rolls).
- **Applying it.** The result is applied at once: HP, the number, a knock-out. The
  target flinches only if it is doing nothing; a target in the middle of its own swing
  or wind-up takes the damage and carries on. A boss does not stop for a light hit.
- **Recovery.** After the hit step the attacker is free again after a short recovery
  (`strike_recovery`, 8 steps to start with): it can move, guard or strike again. A
  strike is then about a second, where the prototype's took 109 steps or more. (The
  first draft said 20 steps and a one-two with the character's second swing; the
  measured swings changed both, [below](#what-the-light-hits-test-found-and-what-it-settles).)
- **Several at once.** Light hits don't go through phases 3 to 5, so Vyse, Aika and
  an enemy can all be mid-swing on the same step.
- **Counters and deaths** use the game's own: a counter is the target's light hit
  back, and a knocked-out combatant falls and is retired by the classic code.

What it keeps is every number: the hit and critical rolls, attack times two minus
defence, the spread, the element scale, the guard halving, the cap, the counter
chance. What it drops is the staging: the walk-up (the player does the walking;
allies and enemies walk with the path code they have), the held reaction and the
pause.

**Damage** keeps its rule, with a steadier input: a strike's share of a classic
attack is its length over the round's, times the leader bonus, and its length is now
fixed by the motion. At 31 steps (the first swing with its tail cut) in a 240-step
round with the bonus at 1.5, a strike does about a fifth of a classic attack, and
nearly eight strikes in a round do one and a half.

**Allies fight continuously too.** In the prototype an ally takes one classic Attack
each time its readiness fills. With light hits an ally on Fight closes with its
target and strikes in the same rhythm as the leader, its damage scaled so that a
round of it is one classic attack. Readiness then gates only what it should: the
party's commands and the enemies' turns.

**Enemies' plain attacks** become: readiness fills, the script picks Attack, the
wind-up shows (the banner and the line to the target, as in the prototype), the enemy
walks into reach and swings a light hit. Stepping out of reach before the hit step
avoids it; guarding halves it; a timed guard answers it.

### How a light hit lands

The resolver fills in a result and stops. What applies it was found by reading
(2026-11-16; [the battle page](../game/battles.md#when-the-damage-lands) has the whole
chain, with the functions). In the classic game the attacking character's motion
carries a hit event; the event takes the waiting result out of the target's piece and
applies it as one effect, and the same event hands the target's character the number
to show and the way to react. The call that applies a result is
`battle_effect_apply_to_slot(target, 1, 0)`: kind 0, plain damage, taken from the
amount the resolver left in the piece. The upkeep already makes that call with no
action playing, so it does not need the classic phases.

A light hit is then, on the hit step:

1. Make the attacker the acting slot (`lbl_80347334`) for the length of the call, with
   an Attack on this target in its command record, and put the old value back after.
   Four things read it on the way: the counter (which is resolved at once as "the
   acting slot is hit by its target"), the effect class, the kill credit and one
   pending bit. A negative acting slot is not rejected by the kill credit, so it must
   be a real slot.
2. Test reach. Out of reach: the swing whiffs and nothing is rolled.
3. `battle_board_attack_resolve(target, attacker)`, as the prototype already hooks for
   the strike's share of damage.
4. Mark the result as waiting (the piece's +0x37, as `battle_slot_apply_command_to_target`
   does) and let it land.

There are two ways to let it land. The first Mac run (2026-11-16) showed the first
one works: a swing played outside an action does fire its hit event, in 101 of 112
blows. The second is kept as the fallback for the rest.

- **By the motion's own hit event (preferred).** Play the swing motion and put steps 1
  to 4 in one hook at the top of `battle_actor_apply_action_event`, which the motion's
  hit event calls with the attacker and the target. The classic body then applies the
  result, shows the number and starts the target's reaction with the game's own code,
  and several swings can overlap because the acting slot is only borrowed inside the
  call. This works if a swing played outside an action still fires its hit event; the
  run has to show that.
- **By the mode's own step count.** If the event does not fire, the mode counts to the
  hit step itself, calls `battle_effect_apply_to_slot(target, 1, 0)`, and draws the
  number in its overlay.

Three things in the chain are per blow in the classic game, and a light hit is an
fraction of a blow, so the mode scales each by the strike's share, as it already scales
the damage:

- **The weapon's status roll.** Every resolved hit rolls the weapon's status at its
  full chance. Eight light hits a round would land poison, or an instant knock-out,
  eight times as often. The mode keeps a rolled status with a probability equal to the
  strike's share and discards it otherwise (the target's command record +0x09 back to
  -1, before the result lands).
- **The counter build-up.** A counter is not a flat chance: each time a member takes
  damage its running chance rises by its counter value, and it resets when the counter
  happens. Left alone, an enemy hit by a flurry of light hits would counter almost at
  once. The mode gives back all but the strike's share of each rise (the member's
  +0xB4), carrying the fraction.
- **Statuses and a few flags are filtered only while an action plays** (phase 4): a
  target's per-round "takes nothing" flag (member flag 0x10) is tested there and
  nowhere else. Light hits land outside phase 4, so the mode tests that flag itself and
  lands nothing.

**A knock-out** is counted the moment HP reaches 0 (the kill, the rewards, the drop).
The fall is the piece's: the mode asks for motion 14 and, when it ends, does what the
upkeep's own retirement does for an enemy (give the cells back, release the piece
task, mark the slot gone) or a party member (the state-13 task), repoints any enemy
that was aiming at the fallen, and then lets phase 5 run once so the game's own test
for victory or defeat decides what is next.

**A flinch** is the piece's pending-reaction flag (+0x04 bit 0x20): the next motion
request turns into the reaction motion once. The mode sets it only on a target that is
idle, and returns the target to idle when the reaction is over.

This is the whole of what this design used to call the action context: with light
hits, nothing else has to run outside the single acting slot, because everything else
that uses it is a scene and scenes are meant to run one at a time.

### What the light hits test found, and what it settles

Light hits were built the same day (2026-11-16, on main;
[live-battles.md](../live-battles.md#what-the-light-hits-test-found) has the runs).
They work: the swing's own hit event lands the blow, the number and the reaction; up
to five swings overlap; allies and enemies walk into reach; a counter is the target's
own swing back; knock-outs fall and the game's own test gives victory. Four things
came out of the runs that the design has to answer.

**1. A swing that never happened lands nothing.** One enemy was asked to swing while
three allies were hitting it, was held in its hit reaction until the mode stopped
waiting, and the mode then landed its blow anyway. That is wrong on its face: the
player saw no swing. The rule is that a blow lands only when its swing reached its hit
frame. The fallback stays for the one case the runs found where a swing plays in full
and its event does not fire (two characters swinging at each other on the same frame),
and it lands on the motion's hit frame, not at the swing's end. A swing that never
started, or was cut short before its hit frame, is dropped, and an enemy whose attack
was dropped keeps half its readiness so its turn comes round again soon.

**2. Who can be made to flinch.** Dropping that swing is only fair if an enemy cannot
be kept from ever acting, and three allies who strike without pause land a blow every
half second. So:

- A **light** blow (a share of a classic blow: the leader's and the allies' strikes)
  makes its target flinch only when the target is idle. A target that has begun its
  wind-up, is walking in to attack or is mid-swing takes the damage, shows the number
  and carries on. This was already the intent ("a boss does not stop for a light
  hit"); the first build lets the game's reaction play every time.
- After a flinch, a target does not flinch again from light blows for a short while
  (`flinch_gap`, 45 steps to start with), so an idle enemy under three allies staggers
  now and then and does not vibrate.
- A **whole** blow (an enemy's plain attack, which is telegraphed, and any counter)
  staggers its target whatever it is doing, and a swing of the target's that has not
  reached its hit frame is dropped. That is the price of swinging through an attack
  the banner warned of. Guarding or stepping out avoids it.
- Scenes are untouched: nothing interrupts a spell, an S-move or an enemy special once
  it has started.

**3. Swings are longer than the design assumed.** Vyse's first swing hits 23 frames in
and ends at 52. His second swing (the one the classic game keeps for a critical) hits
43 frames in and ends at 78. Allies take 47 to 54 frames. The build plays each swing to
its end, so a strike is nearly two seconds and a one-two is 2.2. The design's "about
20 steps" was a guess, and it was wrong. What changes:

- **The tail is cut.** The attacker is free `strike_recovery` steps after the hit
  frame, not after the motion ends: it can move, guard, or start the next swing, which
  replaces the rest of the motion. A first swing is then about a second (23 to the hit,
  8 to recover).
- **The chain is light, light, heavy.** The second swing is too slow to be the second
  beat. A chain is the first swing twice and then the second swing as a finisher. A
  strike's share of a classic blow is still its length over the round's, so the
  finisher does more without a rule of its own.
- **Time to the hit is the thing to judge by playing.** Three quarters of a second from
  the button to the blow is slow for an action game. If it feels slow, the two things
  to try, in order, are playing the swing faster (if the motion player has a rate) and
  starting it a few frames in. Neither is designed until Endymion has played it.

**4. The round holds at 8 seconds.** Bells came 6.3 to 10.2 seconds apart and 7.7 on
average. They alternate long and short because a bell waits for the swings in the air
(up to about two seconds) and the next round is then shortened to catch up. Cutting
the tails halves that wait. If rounds still feel uneven, the next step is to let the
bell run the upkeep's bookkeeping alone while swings are in the air, and the full
upkeep only when someone has to be retired; that is not needed yet.

### Small things the prototype settled

- **Models are put on their cell's centre when a classic action starts.** With light
  hits that happens only for scenes, where the game's camera cut covers it.
- **The leader's piece follows the model cell by cell**, so enemy pathing and every
  area find the leader where they stand, as the area trace predicted.
- **The ring needs a latch**: X pressed during an action has to be remembered, or it
  is lost.
- **A timed guard works with a window of a step or two**, and the counter follows.

### Still to judge by playing

Whether the ring at a tenth of battle time feels right, whether running and the
follow camera feel right in the hand (the runs were scripted), and whether 8 seconds
is right once blows are short. These are Endymion's to judge.

## Stages after the prototype

| Stage | Adds | Needs |
| --- | --- | --- |
| A | The prototype (done 2026-11-16, `--live-battles`) | |
| A2 (chosen by Endymion and built 2026-11-16) | Light hits for the leader, the allies and enemies' plain attacks; allies fighting continuously; the round measured again | |
| A2, second pass | The rules the test settled: dropped swings, who flinches, the cut tail, the light-light-heavy chain | Then Endymion plays it |
| B | Enemy specials and spells with a wind-up in place of a scene where their scripts allow it, ground markers for areas (the game's own squares and lanes of cells), the dash, Focus as a hold, the moonstone dial, orders | Stage A2 played by Endymion |
| C | The real HUD, the options and presets, the live autopilot, telemetry and a first balance pass on random encounters from Endymion's saves | The options table |
| D | Bosses in story order, each with its entry in the live-only table; the pin list shrinking | The playthrough's saves |
| E | Smooth slow motion; the leader and the follow camera at the display's rate; the live-only table opened to mods | The task markers and step clock of [true-high-fps.md](true-high-fps.md); the modding tables |

## Open questions

Answered from the code on 2026-11-16 (details and functions in
[game/battles.md](../game/battles.md); none of it has been watched in a run yet):

| Question | Answer |
| --- | --- |
| What each command kind is | The ring's order: 0 Focus, 1 Magic, 2 S-Move, 3 Attack, 4 Guard, 5 Items, 6 Run; 8 Vyse's special commands; 11 can't act; 12 an enemy's action |
| Whether a weapon attack is a command list | No. It is a state machine on the piece (`fn_80086308`), and the hit is dispatched on contact, before the swing's motion starts |
| What the "shared gauge" in the enemy conditions is | The party's Spirit: at or below a quarter, at or below half, or full |
| Which colour the results code uses for magic experience | Each standing member's colour at victory, given to every standing member, double for the owner |
| What classic Focus adds | The 16-bit value at +0x1C of the member's party record, nothing under some statuses |
| Where the weapon's colour is stored | Member +0x100, from the party record +0x0F and back to it at the end |
| How a move says who it reaches | A targeting code per move: one, a side, everyone, or one of three kinds of area (aimed at an enemy, not aimed, on the party's side) |
| Which of the calls a strike makes read the acting slot | The counter (resolved as "the acting slot is hit by its target"), the effect class of the waiting result, the kill credit, one pending bit, and the filters of phase 4. A light hit borrows the acting slot for the call ("How a light hit lands") |
| How a move with an area decides who is inside it (traced in port runs, 2026-11-16) | By cells of a 9 by 9 grid that every character marks from its position each frame. The move's effect picks, when its hit command runs: a square of cells around the target (3, 5 or 7 on a side), or one, three or five lanes from the caster through the target. Alpha Storm is three lanes. Everyone else on the side is let off |

Still open:

| Question | How to answer it |
| --- | --- |
| How Royal Blade picks its target (it has an area code and hit one enemy each time, with no square, lane or cone), and which moves use the cone | `--trace-area` with the effect commands' names logged; enemies with breath attacks |
| Where the weapon's colour is changed mid-battle | The ring task and the party HUD; or a watch on member +0x100 |
| What command kinds 7, 9 and 10 are | The command switches, with a trace |
| How an enemy's basic attack is played (the party's is `fn_80086308`) | The enemy action table `lbl_802AD440` |
| Which event battles have scripted turns or prompts | `epevent.evp` rows, found by playing |

## What needs a decision

1. **Free strikes for the leader** (recommended), scaled so a round's worth equals
   about one and a half classic attacks; or strikes that spend readiness, which is
   closer to the classic game and much less like an action game.
2. **Allies never spend Spirit, MP or items on their own** (recommended), with the
   healing option for those who want it; or allies that play themselves fully.
3. **S-moves stop the fight and play in full** (recommended, and it leaves their code
   alone); or S-moves reworked to play in real time, which is a far larger job.
4. ~~Answer the open questions, then prototype.~~ Settled: Endymion put the function
   rename first (2026-11-15), and it landed on 2026-11-16. The questions that reading
   could answer are answered above. What is left to decide is when the prototype
   starts.
5. **Stepped slow motion until the blended replay exists** (recommended); or hold the
   mode back until slow motion can be smooth.
6. **The name.** "Live battles" is a placeholder.
7. ~~Light hits, or only cut the classic attack's waits.~~ Settled: Endymion chose
   light hits on 2026-11-16, with allies striking continuously. Stage A2 builds them.
