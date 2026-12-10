# Roaming enemies (design)

Status: **proposal** (2026-11-15), with step 0's measurements run the same day
([Step 0 results](#step-0-results), at the end: all four came out well, and an enemy's
battle model does draw in the field), and step 1, the prototype in one dungeon, built
the same day on a branch ([Step 1 results](#step-1-results)). From Endymion's idea: enemies that can
be seen roaming in dungeons and on the world map instead of purely random encounters,
with touching one leading to the normal battle screen. Optional, off by default. Keeping
the fight on the field is a later and bigger step; where it connects, and where this
meets the real-time battle design, is at the end.

Nothing here changes game code. This is the investigation, a design, a prototype
scope, and the results of the first measurements. How the game's random encounters work today is written up in
[docs/game/random-encounters.md](../game/random-encounters.md); this file only repeats
what the design leans on.

## The short version

- **The game already has most of the machinery.** A battle can be started on demand
  with a chosen formation (the call scripts use), first strikes and ambushes already
  exist as a battle start mode, and a map's enemy data is in memory the whole time the
  player walks around. The port already has pathfinding on the game's own collision,
  on foot and in the sky.
- **What is new** is the roamer itself: something visible that moves, notices the
  player and is remembered across the battle. That is port code, in one feature folder.
- **The picture works.** Enemies only have battle models, and that was the one real
  unknown. Step 0 showed an enemy's battle model loads and draws beside Vyse while the
  field runs, with its own idle and run motions, for about 0.3 MB where 9 MB is free.
- **A first prototype needs no game-code edits**: real enemies that roam one dungeon,
  start the right battle when touched, give a first strike from behind, and stay gone
  when beaten.
- **The sky needs a reason for each enemy to be there.** The game already has ships
  that hunt the player on the world map, with a territory, a warning sound and a
  bearing icon, so the behaviour is a known shape. The picture is the open part:
  fliers roam as themselves, people board from a small boat, beasts ride a drifting
  rock, and a dark squall stands in for anything else
  ([Roamers in the sky](#roamers-in-the-sky)).

## What the idea needs, and what is already there

| Need | Already in the game or the port | Still to build |
| --- | --- | --- |
| Turn random battles off | The scheduler's off switch, bit 2 of `lbl_80310B3C + 0x80`, which the cheats menu owns today. The game's own code never sets it. | Nothing |
| Start a battle with a chosen group | `fn_800C1A34(0, formation, stage, -1)`, the request the script command `fn_801FF210` posts. The scheduler serves it before every other check, the off switch included, and the field then runs its normal transition. | Nothing |
| Know which groups belong where | The map's `.ect` (eight zones, each with a rate, a stage and 32 weighted formations) and `.enp` (formations and every enemy's record), both loaded and in host byte order. The floor's zone bits say where each zone is. | A reader that picks a formation the way the scheduler does |
| First strike and ambush | The battle start mode `lbl_80347344` (`fn_80010CF4`): 2 is party first with the enemies' backs turned, 0 is enemies first with the party's backs turned. | Choosing the mode from how the two met, instead of the level roll |
| Move over real floors | `src/devtools/navigate.c`: the game's own footprint test on a lattice, with A* (the autopilot's `walkto`). `src/devtools/skynav.c` does the same with the ship's sky test. | Cheap per-frame steering on top of them |
| A precedent for roaming things | Sky fish: a school is a map object that spawns each fish as a task, wanders, follows the player's grid cell, and reacts when the ship comes close (`fn_800C926C`, `fn_800CA3C0`). | An enemy version |
| A precedent for hunting in the sky | Two of the world map's route tasks (`fn_800F8A50`, `fn_800FB6F4`) chase the ship inside a territory with a turn limit (`fn_800FE688`), sound a warning, show a bearing icon and run a script on contact. | A deck-battle version, and something to look at |
| Draw an enemy on the field | The engine can draw a model with a motion outside an actor (`fn_80292D88`, the sky fish path). Battle models are model files of the same family (`fn_801DB124` relocates them, `model_data.c` converts them). | Shown in step 0: the plain loader `fn_801DB244` takes a `/BCHARA` model, and it draws from a task with the sky fish's calls. Placing, turning and a shadow remain. |
| Remember who was beaten | Nothing. The field is torn down for every battle and rebuilt after it. | A registry kept by the port, outside the game's tasks |
| Know how the battle ended | The battle's last phase, `lbl_8034733C`: 7 for a win, 9 for an escape, 8 for a loss (watched in step 0). | A hook that reads it |

## Design

### Turning it on

One option, `--roaming-enemies`, and a line in the cheats menu beside the two
random-battle lines, so it can be switched on a map at a time. With it off nothing
runs and nothing is written, so replays and Dolphin comparisons are untouched.

With it on, the feature holds the scheduler's off switch the way the cheats menu does
and supplies battles itself. Scripted battles, bosses and ship battles are not touched:
they come through the event path.

### Roamers

A **roamer** is one enemy group on the map: a position, a facing, a state, and the
battle it stands for, which is fixed when it appears (zone, formation number, stage).
What you see is what you fight.

- **Where they appear.** Only on floor whose zone bits are 1 to 8, on maps that have
  encounter tables with a non-zero rate. Spawn points come from flooding the walkable
  lattice once when the map loads (the `navmap` code), keeping points in a zone, away
  from the entrance the player came in by, and out of sight where possible. No
  hand-placed data per map, so every dungeon works on day one.
- **Which group.** Picked from the zone's weighted list exactly as the scheduler picks
  it, including the world map's rule that small ships only meet formations of
  one-cell-wide enemies (`fn_801F53A4`).
- **How many.** The retail rate sets the density, so the option doesn't quietly change
  the game's difficulty. Retail gives a battle about every `30 + 2000 / √rate` frames
  of movement, so a zone gets about one roamer per that much walking, times a tuning
  factor that starts at 1. The prototype checks the factor against a recorded session:
  `tools/soak/soak.py zones` already lists a session's encounter stretches.
- **What it looks like.** The formation's first enemy, standing in for the whole
  group, drawn at scale 1 (its battle size, which looked right beside Vyse in step 0)
  with its idle motion when it stands and its run cycle when it moves. The enemy's
  record gives its size on the battle grid, which makes a sensible contact radius.

### Movement and awareness

Roamers are simple on purpose. Each has four states:

| State | Behaviour |
| --- | --- |
| Wander | Walks between nearby lattice points at a slow pace, pausing. Stays in its zone. |
| Notice | The player is within sight range and roughly in front of it. A short beat, so the player can react, then chase. |
| Chase | Heads for the player along the lattice, a little slower than the player runs. Gives up past a leash distance or when the player leaves its zone, and walks home. |
| Flee | When the lead character's level × 4 is well above the formation's level byte (the same comparison the game uses for first strikes), weak groups run away instead of chasing. Optional, and a nice touch for backtracking. |

On foot the steering uses the footprint test the player's own movement uses
(`fn_80116B84`), so roamers can't leave the floor, cross railings or climb ladders.
Roamers don't push the player and aren't solid; touching one is the whole interaction.

The feature uses its own random numbers, seeded from the map and the frame, never the
game's `rand`. The game's sequence then stays what it would have been, and a recorded
session replays the same way with the option on.

### Contact

Each field frame, after the game's own field step, the feature compares the player's
position (actor `+0x38`) with each roamer's. On contact it posts the battle request and
sets the start mode from the geometry:

| How they met | Start mode | In battle |
| --- | --- | --- |
| The player touches a roamer that hasn't noticed them, from behind | 2 | Party acts first, enemies' backs turned, escape always works |
| A chasing roamer catches the player from behind | 0 | Enemies act first, party's backs turned, no commands in round one |
| Anything else | 1 | Normal |

This replaces the level roll for roamer battles, which makes first strikes a matter of
play instead of luck. An option could keep retail's roll instead.

The mode can be forced without touching game code by writing the two debug chance
bytes (`lbl_8030B4D4 + 0x2D5` and `+0x2D6`) with the request. Step 0 showed this works
in the port and in Dolphin, and that the game clears both bytes at the end of every
battle, so one write lasts exactly one battle. The second byte also replaces the
formation's level, which shifts the escape odds. The clean form is a hook in
`fn_80010CF4`, a one-line behaviour change behind the option. The prototype can start
with the bytes.

### After the battle

The field is rebuilt after every battle, so roamers live in a **registry** the port
keeps outside the game's task tree, keyed by map number and letter. When the field
comes back, the registry puts the survivors back where they were.

- **Won:** the roamer is removed.
- **Escaped:** the roamer stays, dazed for a few seconds so the player can get away,
  which also mirrors retail's 30-frame grace after a battle.
- **Respawn:** a beaten group comes back after a period of time (Endymion, 2026-11-15).
  - Winning starts a timer for that roamer's slot. It counts only field frames in
    which the player has free control in that place: not battles, menus or events.
    The default is three minutes, and `--roaming-respawn=SECONDS` sets it; 0 means
    never.
  - When it ends, a new roamer takes the slot: a fresh pick from the zone's list, as
    the game picks a random battle, so it need not be the same group.
  - It appears wandering, at a point of its zone well outside its notice range from
    the player and out of view where that can be told. If there is no such point, it
    waits. Nothing ever appears beside the player.
  - A room never holds more roamers than its density gave it.
  - Leaving the area (the map number changes; letters are rooms of the same place)
    still refills every room at once and clears the timers.

The registry is not saved at first. Loading a save starts each map fresh.

### When roamers stand down

Roamers freeze, and are hidden when a scene starts, whenever the game itself would
refuse a random battle: an event has the player (`lbl_80347408`), the menu is open, a
background load is running, or the player is in one of the special action states. The
feature asks the same questions the scheduler asks, in the same order, so the two
agree by construction.

### The world map

The sky gets the same design in three dimensions, with one extra problem: most of what
the party fights on deck has no business flying. That has its own section,
[Roamers in the sky](#roamers-in-the-sky), after this one.

## Roamers in the sky

Asked for on 2026-11-15: the world map needs roaming enemies too, for the foot battles
that are fought on the ship's deck (ship battles are a separate thing, and the game
already lets those roam). The trouble Endymion named is the picture: a crab or a soldier
drifting about in open sky has no right to be there.

This section is read from the code and is a proposal. Nothing in it has been run.

### What the game already does out there

- **Deck battles are ordinary random battles.** The zone comes from where the ship is
  (story progress, altitude band, a 7 by 6 grid of 2,400-unit cells, the kind of sky
  surface underneath), the tables come from the area and from which ship is flown, and
  a small ship only meets formations whose enemies are all one cell wide
  ([random encounters](../game/random-encounters.md#on-the-world-map)).
- **The game has its own hunters.** Six tasks fly models along routes on the world map
  (`fn_800F8A50`, `fn_800F9D58`, `fn_800FA9EC`, `fn_800FB6F4`, `fn_800FC8EC`,
  `fn_800FD63C`; they measure distance the short way round the world's 16,800 by 14,400
  wrap). Four are traffic that only passes. Two are pursuers, and they are a complete
  roaming-encounter system already
  ([the world map](../game/world-map.md#ships-that-hunt-you)):
  - a pursuer flies a loop of waypoints, accelerating, cruising and braking;
  - it has a **territory**, a radius round a point of its route. While the player's
    ship is inside it, the pursuer steers at the ship instead (`fn_800FE688`), turning
    by no more than a set angle a frame, so it can be out-turned;
  - while it hunts, a sound repeats faster the closer it gets, and an icon is drawn on
    a ring in the flight display at the pursuer's bearing (`fn_8016BF54`);
  - inside a **contact distance** it runs its own script, once. Starting a ship battle
    is a script command (`fn_80214994`: load a route by name, and a route numbered 500
    or more is a ship battle);
  - while its script is pending the ship takes no steering and the random-battle
    scheduler stands down (`fn_800D1630` and `fn_800C1C24` both test the same latch);
  - its position survives the battle, and when the player comes back it waits for the
    ship to move away before it can trigger again;
  - it has an event flag, and once that is set it never appears again.

  The map's other ships are its `fldManshipE` and `fldManshipF` objects, 41 of them in
  the first story version, 6 to 12 units in radius
  ([world map scale](world-map-scale.md)). Which name goes with which task, and so
  which of them are the hunters, has not been matched yet.
- **Sky fish** are the other precedent: a school spawns its fish as tasks and follows
  the ship's grid cell.
- **The cloud walls** show how the game fills an endless sky: a fixed set of objects
  re-anchored each frame to the cell the ship is in.

So chasing, a warning, contact, remembering and "beaten for good" all exist in the sky
already, for ships. What the deck battles lack is only something to look at.

### Why the picture is hard

1. **Fiction.** Some of the sky's enemies fly by nature and some plainly do not. Which
   is which, area by area, has to be counted from the world map's enemy blocks on the
   Mac; the records have no "flies" flag that we have found.
2. **Scale.** On the world map the ship is a miniature among miniature islands: the
   other ships are 6 to 12 units in radius, and the islands 50 to a few hundred. An
   enemy drawn at its battle size beside the ship may be a speck, or a giant. Step 0
   only showed that scale 1 is right next to Vyse on foot.
3. **Distance.** The ship does 3 or 4 units a frame, the fog starts at 420 units and
   everything is gone by 1,200, which is ten seconds of flying. A ship-sized thing is a
   few pixels at that range. The game's answer for its own hunters is the sound and
   the bearing icon, and it favours something bigger and simpler than a creature: a
   squall can be several ships across.

### Who is flying, and why: six ideas

| Idea | What you see | Why it can be there | New art | Covers |
| --- | --- | --- | --- | --- |
| **1. Fliers as themselves** | The formation's flying member, alone or as a small flock, as sky fish are | It flies | None: its battle model, as in the dungeons | Formations with at least one flier |
| **2. Boarders** | A small boat with the group's lead standing in it | They sail up and board you, which is exactly why the fight is on your deck | A boat: one of the disc's own ship models drawn small, loaded from the player's disc | People: soldiers, pirates |
| **3. Drifters** | A chunk of floating rock or wreckage with the creature on it | Everything in Arcadia floats on moon stones; a rock that drifts with something hungry on it fits | A rock, which the port can build itself (no disc data) | Beasts that walk or crawl |
| **4. Riders** | The enemy on the back of a flying creature | It is carried | None, but a walking model has no riding pose, so it will look perched | Anything, badly |
| **5. Squalls** | A small dark cloud that moves against the wind, with shapes or eyes in it; or a wheeling flock | You can't see what is in it until it is on you | A cloud puff, built by the port or borrowed from the map's own cloud wisps | Everything |
| **6. Lurkers** | A shadow or a ripple running along the cloud sheet under the ship | It surfaces from the cloud sea when you pass over | A decal on the lower cloud layer | Everything, but only near a cloud sheet; the ship's band is 300 units tall |

Leaving the non-fliers out altogether ("sky creatures only") is also possible, and
cheapest, but it changes who the player meets: some enemies would become rare or
unseen, and their drops with them. Keeping random battles for those formations at a
reduced rate would bring back the thing the option exists to remove.

### The rule: you see how it gets to your deck

Endymion chose this on 2026-11-15. One rule picks the picture, in this order:

1. **If the formation has a flier, the flier is the roamer.** This needs nothing new
   and it is honest: the thing you see is in the fight.
2. **Otherwise it arrives on something.** People come in a small boat and board;
   beasts come on a drifting rock. Both make the deck battle make more sense than it
   does today.
3. **A squall is the stand-in** for any kind whose model, size or carrier isn't right
   yet, and the whole of a first prototype can be squalls and fliers.

Riders and lurkers are left out: riders need poses the models don't have, and lurkers
only work near the cloud sheets.

The split between fliers, people and beasts is a small table the port keeps by enemy
kind, curated by hand with the evidence cited, like its other tables.

### How a sky roamer behaves

The pursuers above are the model, with the dungeon design's states:

- **Spawning.** Roamers are made for the cells round the ship from that cell's zone,
  altitude band and story stage, with the tables for the ship being flown, and dropped
  when the ship is cells away. A pick honours the small-ship rule, because a request
  for a battle skips the scheduler's own check. Density comes from the zone's rate.
- **Territory.** A roamer wanders inside its cell and its altitude band. It hunts only
  while the ship is inside its territory, and gives up at the edge. Climbing or diving
  out of its band is a way to lose it. Every move is checked with the ship's own sky
  test (`skynav.c`), so a roamer never flies through an island or a barrier wall.
- **Pursuit is turn-limited**, as the game's own is, so flying well is how you dodge.
  Fliers are quick and turn tightly; boats are slower and turn wide; rocks only drift
  and are a danger only if you fly into them. That gives the three pictures three
  feels with one piece of code.
- **Warning.** The game's own hunting sound and bearing icon are reused, so a roamer
  closing from behind is heard and seen on the display before it arrives.
- **Contact** is a sphere round the ship. Reaching a roamer that hasn't noticed the
  ship, from behind it, is a first strike. Being caught from behind is an ambush.
  Anything else is a normal start. The battle is the usual deck battle.
- **Afterwards.** A beaten roamer comes back after a while, as in the dungeons, out of
  sight of the ship, and at once when the ship leaves the area. One the
  party ran from waits for the ship to move away, as the game's pursuers do.
- **Standing down.** No roamers while an event has the ship, while docking, or close
  to one of the game's own pursuers, so the two kinds of fight don't stack.

Two other designs touch this one. If the world is made to feel bigger by slowing the
ship ([world map scale](world-map-scale.md)), roamers shrink with the ship and get
easier to see coming, and its encounter pacing isn't needed while roamers are on. And
the scheduler's off switch is held by the cheats menu, by that design and by this one,
so one piece of port code has to own it for all three.

### What to measure first

The sky's own step 0, on the Mac, before any of this is built:

1. **A battle on demand on the world map**: that the request starts a deck battle with
   the right stage for the ship, and returns the ship to its place.
2. **Size and distance**: the ship's length and speed in world units, how far away an
   enemy model and a cloud puff are still drawn and still readable, with captures.
3. **The game's pursuers as starting numbers**: which of the map's `fldManshipE` and
   `fldManshipF` objects use the two pursuer tasks, and their territory radius,
   contact distance, speed and turn limit. Those are dials the game's designers
   already tuned for this sky.
4. **The count**: for each area and ship, how many formations have a flier, how many
   are people, how many are beasts. That says how much work ideas 2 and 3 really are.
5. **The bearing icon and the sound from port code**: that publishing a bearing shows
   the icon without one of the game's pursuers being present.

## Where the code would live

One folder, `src/features/roaming/`, in the layout the
[architecture plan](../architecture-plan.md) describes: an option in the options table,
no retail addresses of its own, and three named hooks.

| Hook | Where it fires | Used for |
| --- | --- | --- |
| `field_frame` | In the field's state 8, where the scheduler is called | Step the roamers, test contact, post the request |
| `battle_start_mode` | In `fn_80010CF4` | Override the level roll for a roamer battle |
| `battle_ended` | In the battle teardown, with won, lost or escaped (from the last phase, not `lbl_8034736A`) | Update the registry |

The game-state interface needs a few more accessors: the current zone, the map's
encounter tables, the player's position and facing, and "would the game allow an
encounter now". Navigation moves from `devtools/` to somewhere both the autopilot and
this feature can use.

The restructure is under way, and the field and battle modules these hooks sit in
aren't consolidated yet. The prototype therefore stays on the port's side (it can run
where the autopilot runs today, inside the game's pad read, on the game thread), and
the three hooks are added when those modules are done. Step 0 drew a real enemy model
from host code alone, so the prototype doesn't have to wait for the render modules.
A host task that draws in the field has to end before the field's teardown, as the sky
fish end with their school (step 0, measurement 4).

## Risks and unknowns

1. **Battle models on the field: answered for ordinary enemies.** Step 0 loaded and
   drew one (`MB102`) with the plain loader and the sky fish's draw calls, and the
   battle that followed was undisturbed. Still open: the `MG` kinds from 0x80 up,
   turning the model to face its heading, a shadow, and the world map.
2. **Memory: not a constraint.** On a loaded dungeon map the port has 9 MB free for
   textures and 41 MB in the main heap. A model costs its unpacked size, a median of
   0.27 MB over the 120 ordinary enemy models, and the largest is 0.9 MB.
3. **Which motion to play: answered for the one tried.** It has an idle and an
   18-frame run cycle among its 28 motions. Which motion number is which will differ
   by enemy, so each kind needs a small table or a rule read from its `.STD` files.
4. **Balance.** Visible enemies can be dodged, so a careful player arrives at bosses
   under-levelled. Chase speed, narrow corridors and the density factor are the dials.
   The planned experience-rate cheat is the safety net.
5. **Maps that surprise.** Rooms where the zone covers a thin strip, moving floors,
   scripted chases. The stand-down rule covers scenes; odd rooms may want a per-map
   "use random battles here" list.
6. **No oracle.** Dolphin can't check a feature the original doesn't have. Tests are
   the port's own: a soak with the option on, and a replay that must repeat exactly.

## Prototype scope

Three steps, each useful on its own. All of them need the Mac (disc and saves).

**Step 0: measurements (done, 2026-11-15).** Free heap on a loaded map, the battle's
final phase for a win, an escape and a loss, both start modes forced, a battle on
demand, and one enemy's battle model drawn in the field. All came out well; see
[Step 0 results](#step-0-results).

**Step 1: roamers in one dungeon (medium; built 2026-11-15 on a branch, see
[Step 1 results](#step-1-results)).** Host code only, behind
`--roaming-enemies`:

- the registry, spawn points from the lattice, formation picks from the zone's list;
- wander, notice and chase on the footprint test;
- each roamer drawn as its formation's first enemy, idle or running, turned to its
  heading (a marker for any kind whose model or motions misbehave);
- contact posts `fn_800C1A34(0, formation, stage, -1)` with the off switch held;
- start mode from the geometry, through the debug bytes;
- beaten groups stay gone, escaped ones are dazed, the area change respawns (a timed
  respawn was added to the prototype afterwards, at Endymion's request).

Done when Endymion can walk a dungeon from one of his saves, see enemies move, sneak up
on one for a first strike, get caught from behind for an ambush, and clear a room that
stays clear. A scripted autopilot run of the same thing becomes its soak test.

**Step 2: the hooks, every enemy kind, and the sky (large, after the restructure
reaches the field and battle modules).** The hooks replace the prototype's
workarounds; the motion table covers every enemy kind, the `MG` ones included;
shadows.

**The sky (its own track, after step 1 has shown the loop works on foot).** First the
five measurements under [What to measure first](#what-to-measure-first). Then a sky
prototype in one area near Pirate Isle with host code only: fliers as themselves and
squalls for everything else, territory and turn-limited pursuit, the game's warning
sound and bearing icon, contact starting the deck battle with a first strike or an
ambush from how the two met. Boats and drifting rocks follow once the count says how
many formations need them.

Out of scope for all three: fights that stay on the field, new enemy placements by hand,
saving roamers in the save file.

## Where this meets live battles

[Live battles](realtime-combat.md) is the real-time battle mode designed alongside
this. It keeps the fight on the battle screen, on the game's own 9 by 9 board, so the
two features don't overlap: roaming enemies decide **when and how a battle starts**,
live battles decide **how it plays**. Either works without the other, and a roamer
posts the same battle request in both.

Where they touch:

- **The start mode.** A first strike or an ambush is a free first round in the classic
  game. Live battles have no rounds to give away, so that design needs its own meaning
  for the mode this one sets: for example the favoured side starts with full readiness
  and the other with none. The facings already work on the board (`fn_80084570`).
  Live battles' prototype should also expect the mode in classic data: phase 0 skips
  the command phase in mode 0, and the turn order is built from one side only.
- **The hooks.** Both want `battle_set_up`. This design adds `battle_start_mode`,
  which fires earlier (inside the grid's set-up, before the slots are turned), and
  `battle_ended`. The phase table live battles lists as an open question is in the
  decomp's note for `fn_8000A118`: indices 7, 8 and 9 are the results screens
  (`fn_8006F4B0`), the loss path (`fn_8006F424`) and the escape path (`fn_8006F020`).
- **Short fights matter more.** With roamers, the player chooses most fights. Live
  battles' goal of 15 to 30 seconds for an ordinary encounter is what makes choosing
  to fight attractive.

**Fights that stay on the field** (Endymion's "maybe later") would be the two designs
joined: live battles' rules running while the field is loaded, with the roamers as the
enemies. What this design would hand to that step:

- **The roamer is the enemy.** A fight on the field needs enemies that exist there with
  a model, a position and steering. The registry here is that list.
- **The data is already on the field.** A map's `.enp` holds each enemy's full record
  (HP, stats, resistances, drops, the AI program) and is loaded with the map.
- **The lattice is the board.** Live battles move pieces on the battle board's cells.
  On the field the walkable lattice from `navigate.c` is the nearest thing to it.
- **Contact is the seam.** Here contact means "post the battle request and play the
  transition". There it would mean "engage in place". If contact goes through one
  function, roaming enemies are the first half of that change instead of a detour.
- **The shared hard problem** is battle models, motions and effects running while the
  field is loaded (risks 1 to 3). Step 0's measurements say how far that can go.

What doesn't carry over to the field: the stage number, the formation's layout on the
board, and everything the battle mode sets up and tears down around a fight.

## Questions for Endymion

1. **Respawn.** Answered (Endymion, 2026-11-15): beaten groups come back after a
   period of time. The rule is under [After the battle](#after-the-battle); the length
   of the timer (three minutes to start with) is his to tune by playing.
2. **First strikes.** Decided by how you touch the enemy (recommended), or keep the
   game's level-based roll?
3. **Prototype dungeon.** Settled by step 1: the fortress of route 116, from session
   31's save, which was the newest play session. Which dungeon to widen to next is
   still open.
4. **Who is flying.** Answered (Endymion, 2026-11-15): fliers as themselves, boarders
   in boats, beasts on drifting rocks, with squalls as the stand-in. The other two
   choices were squalls for everything and only the creatures that really fly.

## Sources

Read from the code, in the port's copies under `src/game` (names as in the decomp):

- Encounters: `fn_800C1C24`, `fn_800C1A50`, `fn_800C24CC`, `fn_800C23CC`,
  `fn_800C1A34`, `fn_801FF210`, `fn_801F53A4`, `fn_8009C518`, `fn_80119AF4`,
  `fn_800D07F8`, and the `.ect` and `.enp` layouts in `src/formats/battle_data.c`.
- Start mode: `fn_80010CF4`, `fn_80070C18`, `fn_80071990`, `fn_80084570`,
  `fn_8008DEEC`, `fn_80010340`.
- The field around a battle: `fn_80101828`, `fn_80119850`, `fn_80009FD8`,
  `fn_8007050C`.
- Models: `fn_800308FC`, `fn_8002F80C`, `fn_8006C8DC`, `fn_80074E2C`,
  `src/formats/battle_files.c`, and the converter-check lesson in
  [lessons-learned.md](../lessons-learned.md).
- Roaming precedent: `fn_800C926C`, `fn_800C9E40`, `fn_800CA3C0`
  ([the world map](../game/world-map.md)).
- The game's pursuers: `fn_800F8A50`, `fn_800FB6F4`, `fn_800FE688`, `fn_800FEAF4`,
  `fn_8016BF54`, the script command `fn_80214994` with `fn_80147E2C`, and the latch
  tests in `fn_800C1C24` and `fn_800D1630`; the four passing siblings `fn_800F9D58`,
  `fn_800FA9EC`, `fn_800FC8EC`, `fn_800FD63C`.
- Navigation: `src/devtools/navigate.c`, `src/devtools/skynav.c`
  ([autopilot](../autopilot.md), [field collision](../game/field-collision.md)).

Everything above "Step 0 results" was written from the code before anything was run.
That section says what the runs confirmed and where they differed.

## Step 0 results

Run on the Mac on 2026-11-15 (branch `claude/project-thread-46uwfk`, from main at
387ce9bb, RelWithDebInfo build), every run `--fast` through `tools/run/run.py`. The
dungeon is route 116, the fortress Endymion's session 31 starts in: the replay reaches
free control in encounter zone 2 by frame 990, where an autopilot script takes over.
The world map numbers are from session 35 (route 99, frame 900). The watches are
`--cheat` lines; the three debug options (`--probe-heap`, `--probe-battle`,
`--probe-enemy`) are host code in `src/platform/roaming_probe.c` on that branch only,
which predates the host code split. No game code changed.

**All four answers are yes.** A battle's end shows in its last phase, both start modes
can be forced, a battle starts on demand with random battles off and returns the player
to the same spot, there is memory to spare, and an enemy's battle model loads and draws
in the field with its own motions, without disturbing the battle that follows.

### 1. Start mode and battle end

| Run | What it did | Seen |
| --- | --- | --- |
| `m1a` | Roam with random battles on, `--easy-battles` | First battle at frame 2057, start mode 1. Each round the phase `lbl_8034733C` went 1 (command menu), 2, then 3, 4, 5 once per action, 6 at the round's end, and back to 1. The win ended in **7** at 5255; the field was back (main mode 6) at 5439. |
| `m1d` | The same, with Run chosen on the first ring (`turn LEFT LEFT LEFT A`) | 1, 2, 3, 4, 5, then **9** at 2474, field at 2484. No 7. A results page with 0 experience and 0 gold shows on the way out. Its second battle rolled mode 0 by itself. |
| `m1loss` | A requested battle with the party's HP held at 0 by cheat lines | **8** at 2681, field mode at 2691, then the game over and the port's restart. |
| `m1b` | `0x8030B7A9` held at 0x64 | Start mode 2 in both battles; enemies' backs turned; Run then gave phase 9. |
| `m1c` | `0x8030B7A9` held at 0, `0x8030B7AA` at 0x64 | Start mode 0: the phase went from 0 straight to 2 (no command menu), an enemy acted at once, the party's backs turned. The mode went back to 1 when phase 6 came. |

So the reading holds: a win passes through phase 7, an escape through 9 without 7, a
loss through 8. Where the runs differ from the reading or add to it:

- **`lbl_8034736A` is not the outcome.** It stayed 0 through every win and escape and
  became 2 only on the loss, a frame after phase 8. The `battle_ended` hook should
  read the phase.
- **The game resets the two debug bytes itself.** `docs/game/random-encounters.md`
  says nothing in the code we have writes `lbl_8030B4D4 + 0x2D5` and `+0x2D6`. In all
  three forced runs both bytes read 0xFF again nine frames before the main mode
  returned to 6 (the cheat line then rewrote them). The writer was not looked for. For
  the prototype this is convenient: one write before the request lasts for exactly
  that battle.
- **An escape in round one leaves the start mode set.** `lbl_80347344` goes back to 1
  only at phase 6, which an escape in the first round never reaches. Harmless, since
  the next battle rolls or is forced anew, but a hook that reads the mode after the
  battle would see the old value.
- An escape that fails was not tried: Run worked the first time in mode 1 as well.

**Against Dolphin.** The same writes were made in Dolphin (`oracle.py replay --cheat`
on a recording of the port run, with `--sync`): the battle request of measurement 2
at port frame 1150 and the debug bytes. Dolphin started the battle at its frame 1217
(the port's 1198), with `lbl_80347344` = 2 and the first command phase at 1428 (the
port's 1412) in one run, and with the phase going from 0 to 2 at 1428 in the other.
The captures agree on which side has its back turned and on who acts first. The
positions on the board and the action the enemies chose differ between the two, as
battles do between any two runs that don't share a random seed.

### 2. A battle on demand

`--probe-battle 1150:N` calls `fn_800C1A34(0, formation, stage, -1)` with the stage of
the current zone's `.ect` record and formation N of its list, in a run with
`--no-encounters` and nothing turning encounters back on.

- **It starts.** The next frame the scheduler published -1, the formation and the stage
  in `lbl_803097F0`; the shatter transition played as it does for a random battle; the
  main mode was 7 at 1198 and the battle was set up at 1199.
- **It is the requested formation.** Formations 0, 6 and 9 gave three different groups
  (one large enemy, three Officers, two mages), and the published word matched each
  time. In this zone entry k of the list holds formation k, and an entry with weight 0
  is still a real formation the request can start.
- **The player comes back to the same spot.** Position (8.4, 1792.0, 756.7) and heading
  61350 before the request; the same position and heading when the player actor was
  back, 290 frames after the main mode returned to 6.
- Five plain cheat writes at one frame (`lbl_803473D0`, `CC`, `C8`, `D8`, then `D4` = 1)
  do the same as the call, in the port and in Dolphin.

### 3. Free memory

Host bytes, with the player in control. The port's fixed heaps are twice the
console's size (the display-list heap four times) and the main heap takes the rest of
a 64 MB arena (`fn_801DC62C`), so this is what the port has, not what a GameCube had.

| Heap | Size | Dungeon (route 116): used, free | World map (route 99): used, free | In a battle: used |
| --- | --- | --- | --- | --- |
| 0, display lists | 6,291,456 | 6,043,712 used, 247,744 free | the same | the same |
| 1, engine work and texture images | 12,582,912 | 3,468,224 used, 9,114,688 free | 3,068,800 used, 9,514,112 free | 3,656,256 |
| 2, sound | 819,200 | 216,448 used, 602,752 free | 272,512 used, 546,688 free | |
| 3, texture slots and text | 917,504 | 239,488 used, 678,016 free | 247,168 used, 670,336 free | |
| 4, main | 44,867,456 | 3,838,720 used, 41,028,736 free | 6,140,928 used, 38,726,528 free | 8,677,600 |

In heaps 1 to 3 the free space is one block. In the main heap the largest free block
was 40,991,008 bytes in the dungeon and 38,725,920 on the world map.

What enemies cost. This map's `.enp` carries five enemy kinds. Their files unpack to:

| Kind | `.mld` on disc, unpacked | `.std`, `0.std` unpacked |
| --- | --- | --- |
| MB075 | 78,895, 147,408 | 496, 6,400 |
| MB099 | 317,349, 608,192 | 520, 48,408 |
| MB102 | 178,867, 314,956 | 688, 2,736 |
| MB103 | 296,397, 555,216 | 808, 5,560 |
| MB104 | 148,755, 284,408 | 544, 35,384 |

Across all 120 `MB*.mld` files the unpacked size runs from 78,796 to 901,444 bytes,
median 267,614. Loading MB102 in the field (below) cost 97,824 bytes of the main heap
(the model and its 28 motions, in one block), 217,216 bytes of heap 1 in 14 blocks (its
texture images) and 1,344 bytes of heap 3: 316,384 bytes, its unpacked size. One of
each of this map's five kinds is about 1.9 MB, a fifth of what heap 1 alone has free.
Memory is not the constraint.

### 4. An enemy's battle model on the field

`--probe-enemy 1150:102:M` makes a task under the player's task (`fn_80226704`). The
task loads `/BCHARA/MB102.MLD` with `fn_801DB244`, the plain "load a model file by
path" call the battle itself falls back to, takes the model's object and texture list
from the file's first record, registers the textures (`fn_80227810`) and draws the
model each frame 12 units beside the player with the sky fish's calls
(`fn_80299040`, matrix push, `fn_80286EE8`, `fn_8028B498`, translate, rotate, scale,
`fn_80292D88`, pop). The first approach worked, after two fixes:

1. **The texture list.** The battle prefers the record's own list (+0x20) when it has
   one (`fn_80074E2C`). For MB102 that list has one entry and the model's own list (in
   its model reference, from its NJTL chunk) has 13. Drawing with the record's list
   stopped in `fn_8029D0F4` reading entry 1's binding. The model's own list is the
   one its polygons index.
2. **The teardown.** When a battle starts, `fn_80101828`'s state 11 resets the texture
   cache (`fn_80101158`, `fn_802280D4`) and then runs the task pass three more times.
   A task that still draws there binds a texture that is gone (the same stop in
   `fn_8029D0F4`). The task now ends when its parent is flagged dead or the field's
   state is 11, as the sky fish end with their school.

Results:

- **It loads.** One record, one chunk model, 13 textures, 28 motions, with no
  complaint from the model converter. The note in lessons-learned that the converter
  check stops on `/bchara` models is about that check's harness, which skips them;
  the loader takes them as it takes field models.
- **It draws**, textured and shaded, in the field's own pass, and it is part of the
  frame the shatter transition captures.
- **Motions.** All 28 play. Motion 0 (30 frames) is the battle idle stance. Motions 2,
  11, 12 and 24 (18 frames each) are the same run cycle, which reads as running in
  place when the model doesn't move, so a roamer has a walk. The rest are attacks,
  hits, a knock-down and several 81-frame stances.
- **Scale.** 1.0 looks right beside Vyse: the Officer stands a little taller than
  him, as it does in battle. The enemy record's +0x28 value is much larger than 1 for
  this kind and is not a draw scale.
- **Cost.** 316,384 bytes, as in measurement 3.
- **The battle afterwards.** With the Officer drawn for 150 frames and a battle then
  requested against three Officers (the same model), the battle loaded, drew them
  correctly and ran to its results; after it the field's heaps were where they were
  before the model was loaded (main heap 3,838,784 used against 3,838,720, the same
  376 blocks; heap 1 identical). Each mode's start resets the task list and the
  tracked allocations, so the field's copy is simply gone and nothing has to be freed
  by hand.

What this leaves for step 2: placing and turning the model (it was drawn at the
player's heading), a shadow, the `.STD` tables if roamers should use the battle's own
choice of motion per action, and the `MG` kinds from 0x80 up, which were not tried.
The world map was not tried either; the sky fish already draw there this way.

### Captures

Under `build/roaming/` in the worktree (not in git; the full-size frames were deleted):

- `start_2280.png`, `start_2300.png`: the start of the same random battle in modes 2,
  1 and 0, left to right.
- `m1b/sheet.png`, `m1c/sheet.png`, `m1d/sheet.png`: twelve frames of each of those runs.
- `mode2_port_vs_dolphin.png`, `mode0_port_vs_dolphin.png`: the forced modes, port
  beside Dolphin.
- `m2/sheet.png`: the transition of the requested battle. `m2_formations.png`:
  formations 0, 6 and 9.
- `m4a/sheet.png`: the Officer beside Vyse. `m4b/motions_a.png`, `motions_b.png`: two
  frames of each of the 28 motions. `m4_stride_motions.png`: the idle and the run cycle.
- `m4c/sheet.png`, `m4d_m3w_sheet.png`: the battle that followed, and the world map
  where the heaps were read.

## Step 1 results

Built on 2026-11-15 on branch `claude/project-thread-3kldhd` (from main at be2b3e4f):
`src/features/roaming/roaming.c` behind `--roaming-enemies`, host code only, with two
additions to `src/devtools/navigate.c` (a flood that reports each lattice point's
encounter zone, and the footprint test for a point that isn't the player's) and four
autopilot steps (`approach`, `fight`, `roamers`, and `--roaming-motions` for choosing
motions). No game code changed. The code and its guide (`docs/roaming-enemies.md`) are on
that branch, not on main, until Endymion has tried it.
All runs: session 31's replay to frame 900 on route 116 (room 116g), then an autopilot
script, `--fast --easy-battles`, RelWithDebInfo build, through `tools/run/run.py`.

**The loop works end to end.**

| Run | What happened |
| --- | --- |
| Spawn (frame 795) | The flood from the player reached 1,812 lattice points in 37 ms, 1,682 of them in zone 2 (rate 45, stage 34): 1,121 units of walking at 24 units of corridor width, against one battle every 328 frames (525 units of running), so 2 roamers. Roamer 0: formation 17 (MB103, MB104, MB104), drawn as the hooded mage MB103. Roamer 1: formation 30 (three MB075), drawn as the walker. Both models and their textures loaded by the draw task in the same frame. |
| Wander | Each roamer walks to a lattice point within 48 units of home, pauses 1 to 3 seconds, and goes again, on the footprint test (`build/roaming1/keep/1-roamers-move.jpg`). |
| Sneak (`approach 1 behind`) | Contact at 1125, 8.7 units, the player straight behind roamer 1 (-1.00 off its facing) while it paused: start mode 2. The watch read `0x8030B7A9` = 0x64, `0x8030B7AA` = 0 at 1126 and `lbl_80347344` = 2 at 1175; the battle opened with the enemies' backs turned (`2-sneak-party-first.jpg`). Won (last phase 7) at 2895; roamer 1 gone. The field was back at 3106, roamer 0 exactly where it had stood (288.1, 713.8). |
| Caught (`approach 0 front`) | Roamer 0 noticed the player at 3210 (41 units), turned, chased at 3241 and reached the player's back at 3267 (the roamer -0.99 off the player's facing): mode 0, the debug bytes 0 and 0x64, `lbl_80347344` = 0 at 3317, enemies first with the party's backs turned (`3-caught-enemies-first.jpg`). Won at 5351; the room was clear when the field came back (5548) and stayed clear. |
| Escape | Run on the first ring of the party-first battle: last phase 9 at 1548, roamer 1 back dazed beside the player and no new contact while the player stood there; it woke 240 field frames later and wandered on. |
| Repeat | Two runs of the loop script logged the same 58 roaming and autopilot lines (only the script's path differs); the ASan build logged the same lines too. |
| Menu | X at 1015 opened the field menu; both roamers froze ("the menu is open") and were where they had been when it closed. |
| Sanitizer | `macos-asan`, the whole loop: no FATAL or AddressSanitizer line. No FATAL in any of the 11 run logs. |

**Option off: unchanged.** The replay suite (`tools/regress`, all four sessions,
recorded on main's binary at be2b3e4f and on this branch's without the option) passed:
`opening`, `s35`, `s35-sail` and `shop` the same, every RNG trace byte-identical, every
card file identical, two `s35-sail` captures (16500, 18000) within the suite's GPU noise
as on main. Session 31's replay to 3000 on route 116, where the feature would act, gave
byte-identical `--trace-rng` and `--trace-pos` files on both binaries. (The branch's
binary for these lacked only the spawn log's timing line, which runs with the option
on.)

**What the runs taught or changed:**

- **The results screens run in main mode 6.** The battle mode word goes from 7 to 6
  when the win's results begin, before the field is loaded, so a step that waits for
  "not mode 7" stops on the results page. The roamer's outcome is read at that change
  (the phase is final by then); the autopilot's `fight` presses on until free control.
- **Motions.** Motion 0 is the idle in all five kinds; motion 2 is the run in MB075
  (10 frames), MB102 (18), MB103 and MB104 (32); motion 1 is a flinch in MB103 and
  MB104; MB099 (the armoured machine) has no walk among its first motions and slides in
  its idle. Two stills per motion couldn't tell this; motions 0 to 2 filmed every 3
  frames could (`build/roaming1/keep/`).
- **Facing.** A battle model drawn at heading h faces the way an actor at heading h
  does (0 is +z, 0x4000 is +x): drawn at 0xC000 every kind faced -x, and a roamer
  walking toward the camera shows its front.
- **The special-action test is narrower than the scheduler's.** The scheduler refuses
  on any non-zero answer of `fn_8011768C`, which by its code includes -1 for an action
  state outside its groups (actor +0x170 = 0 is one). Roamers freeze only on its 1 to 4;
  in the runs they kept moving while the player stood, which the scheduler's own test
  would not settle either way, and what +0x170 holds while standing was not read.
- **The scheduler's request is the whole interface.** `fn_800C1A34(0, formation, stage,
  -1)` posted at the VI boundary was served on the next field frame every time, with
  random battles held off; the shatter transition and the field's teardown ran as for
  a random battle, and the draw task ended in the teardown's state 11 each time.

**What is rough:**

- Only route 116g was played. The other rooms of route 116, other dungeons, rooms with
  several zones and a map-number change were not run; nor was an event starting while
  roamers are out (they should hide).
- Chasing steers straight at the player and slides along walls; it doesn't plan a path.
- Each group is drawn as its first enemy, with no shadow. Kinds from 0x80 up get a
  half-size copy of another roamer's model as a marker (no such kind on route 116).
- MB075 looks much the same from the front and the back, so a sneak on it reads less
  clearly than on the mage.
- The second debug byte stands in for the formation's level, so escape odds in roamer
  battles aren't retail's.
- The density rule's corridor width (24 units) is a guess; two roamers in this room
  felt sparse rather than crowded.
- Dolphin has no counterpart for any of this. Nothing here was compared with it beyond
  what step 0 compared (the battle request and the two start modes).

### Timed respawn

Added the same day at Endymion's request, on the same branch: `--roaming-respawn
<seconds>` (default 180, `0` never), as the rule under
[After the battle](#after-the-battle) puts it. Winning arms a timer on the roamer's
slot; it counts field frames with free control (the frames on which roamers move, so
not battles, menus or events), at 30 a second, in every room of the map number. Once
it runs out and the slot's room is the player's, the slot fills every 15 frames it can:
a new formation picked for the same zone the game's way, at a lattice point of that
zone at least 150 units from the player (the sight range plus 60), 60 from the other
roamers and out of the camera's view, wandering, growing from a quarter to full size
over 20 frames. Out of view is the point (10 units up) in the camera's view space:
the Ninja matrix stack's current matrix (`lbl_80347EB4`, 3x4) when the draw task runs
is the camera's view, and a point counts as seen when it is in front of the camera and
within a frustum of tangents 1.2 across and 0.8 up, widened by 24 units for the model's
size. The runs bore the view out: the standing player was 52.7 units in front of the
camera, near its axis.

| Run | What happened |
| --- | --- |
| `=10` (300 frames) | The loop above (both roamers beaten, the field back at 5548), then standing. Roamer 1's timer had run 188 frames between its win and the second battle and finished at 5660; it filled at 5700 with formation 13 (MB102, MB104, MB104, so not the group beaten), 162.2 units from the player and 108 units behind the camera. Roamer 0's ran out at 5848; the tries at 5850 found no point and it filled at 5865 with formation 6 (three MB102), 245.4 units off, 184 behind the camera. Both then wandered. Walking toward roamer 1 (`build/roaming1/keep/4-respawn.jpg`): it saw the player at 6078, chased, and caught the player face on at 6118 (mode 1), its battle starting as any roamer's. |
| `=0` | The same loop: no slot armed, no respawn, both gone to the end at 6800; the log matches step 1's loop line for line (only the draw task's addresses differ). |
| Repeat | The `=10` run, its capture run and an ASan run logged the same 81 roaming lines. |
| Sanitizer | `macos-asan`, the `=10` run to 6800: no FATAL or AddressSanitizer line. |
| Option off | Main at 4df1aa3 and the branch (merged with it) without the option: session 31's replay to 3000 gave byte-identical `--trace-rng` and `--trace-pos` files. The full replay suite was not rerun for this change. |

Rough: with the player standing still and the camera fixed, a roamer can fill its slot
behind the camera close to where the player is about to walk; the player walking away
from the camera met the new group 18 seconds later without seeing it arrive. Nothing here was compared with Dolphin.

Captures (not in git), in the step 1 worktree's `build/roaming1/keep/`: the four
contact sheets above, `motions_012.jpg` and `zoom.jpg` (motions 0 to 2 of MB075, MB099,
MB103 and MB104), and the full motion sheets of MB075 and MB103.
