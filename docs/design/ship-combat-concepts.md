# Ship combat: concepts for an optional redesign

Status: **brainstorm, no code** (2026-11-15). Asked for by Endymion on 2026-11-15: ship
combat needs its own redesign, separate from the character-battle one, and it needs
concepts to react to before there is a design. This file is those concepts. None is
chosen. The one that is picked gets its own design doc, the way
[live battles](realtime-combat.md) has one.

The two asks behind it are in the after-parity list
([milestone-3-plan.md](../milestone-3-plan.md), section 5):

- "An optional revamp of ship battles (asked 2026-10-10): as retail plays them they are
  slow and repetitive (a grid of commands per turn, long animations for each shot). The
  plan as of 2026-10-23: real-time ship combat, after the battle rework."
- "Faster ship battles within the retail system (asked 2026-10-23): each shot's
  animations take a long time to resolve. Speed them up or let them be skipped, with
  the battle logic unchanged."

Every concept is optional and off by default. With it off the game plays as it does
today.

Where the facts come from: "How ship battles work today" is read from the port's code
(`src/game/shipbattle`) and the decompiled source, plus what every player knows
and what the port has seen in the one ship battle it has studied closely (the
Blackbeard). Each table says which. The port has so far passed most ship battles under
`--easy-battles`, so what the later bosses do is known from players, not from runs.
Everything under "The concepts" is a proposal.

## The short version

Six concepts, from a light refresh to a full rework:

| # | Concept | In one line | Real time | Classic numbers | Size |
| --- | --- | --- | --- | --- | --- |
| 1 | **Brisk broadsides** | The same battle in a third of the time: fast-forward, short shots, repeat last turn's orders | no | identical, Dolphin still the oracle | small |
| 2 | **The helm row** | Still turns, but the captain sets a heading each turn that changes the forecast instead of only reading it | no | same formulas, new inputs | medium |
| 3 | **The rolling grid** | The forecast grid never stops: rounds roll past a "now" line while the ships fight, and you drop orders onto the rounds ahead | yes, at the game's own pace | same formulas, same scripts | medium to large |
| 4 | **Bridge command** | You are the captain, not the helmsman: the four crew stand at stations, and the fight is who is where and when you give the word | yes | same formulas, new timing | large |
| 5 | **The circling duel** | You steer: two ships circling each other, with range and aspect yours to win, guns with arcs, and enemy fire you can see coming | yes | same formulas, new movement | very large |
| 6 | **Open skies** | The world map's free flight, with guns: climb, dive and come about in three dimensions | yes | stats only | the largest |

Plus one piece that bolts onto any of 3 to 6: **boarding**, where a ship fight can turn
into a fight on the enemy's deck.

My recommendation, for reacting to (reasons at the end):

- **Build 1 whatever else is chosen.** It answers the 2026-10-23 ask on its own, it is
  cheap, and it cannot break the game's logic.
- **Make 5 the revamp, and reach it through 3.** The rolling grid builds the machinery
  the circling duel needs (orders while the clock runs, slow time on the ring, the
  round as a beat), it is a playable mode on its own, and it is the natural fallback for
  the boss fights that won't suit free movement.
- **Keep 2 and 4 as ingredients**, not modes: the heading choice and the crew stations
  both fit inside 5.
- **Leave 6 as a later experiment** tied to [roaming enemies](roaming-enemies.md), for
  random ship encounters only.

## How ship battles work today

Sources: **P** is player knowledge, **C** is read from the port's code or the decomp's
notes (not watched in a run for this purpose), **R** is seen in a run of the port
([game/ship-battles.md](../game/ship-battles.md),
[ship-battle-driving.md](../ship-battle-driving.md)).

### What the player sees

| Fact | Source |
| --- | --- |
| A turn has as many rounds as there are party members aboard, up to four. Each round takes one command from one crew member. | P; C: the battle table holds one party card and one enemy card per round, and at most four rounds |
| The grid shows a row per crew member and a column per round, and colours each round by how dangerous it is. It shows the next turn's forecast as well. A "C!" column is a chance: a round the special cannon can fire in. | P; R for the grid and C! in the first battle |
| The commands are Attack, Guard, Magic, Focus, Items, Run, the Delphinus's Crew command, and S-Cannon on a C! round. | P; R for the ring |
| Cannons come in four kinds. Main cannons fire one heavy shot. Secondary cannons keep firing over several rounds. Torpedoes are launched now and land a few rounds later. The special cannon (the Harpoon Cannon, later the Moon Stone Cannon) fires only on a chance. | P; C below |
| Each cannon can be picked once per turn and costs Spirit. The first battle starts with 2 Spirit of 25, and a Main Cannon costs 4. | R |
| Between turns the captain is sometimes asked what to do, and the answer shapes the rounds that follow. | P; R: "What will you do?" in the first battle |
| Boss ships (the Valuan admirals' flagships, the Gigas, the great sky creatures) fight in phases with dialogue between them, and several can only be finished with the special cannon. | P; R: the Blackbeard's three phases |

### Underneath

| What | How it works | Function | Source |
| --- | --- | --- | --- |
| A turn is authored | The battle's script publishes turn templates of up to four rounds. Each round has a length in frames, values for the choreography, and for each side a damage factor and "bars" on what can hit. The script also picks which template plays next, which looks like how a captain's choice changes the forecast. | `fn_80148954`, `fn_8015C4D8`, `fn_801486CC`, `fn_80148640` | C |
| The enemy's turn is mostly authored too | The script places the enemy's action on each round (attack, special, focus or guard, with a span of rounds). A small rule table per enemy picks between variants: a hull at or under a percentage, the party's level, a random chance, how many are attacking. | `fn_80148790`, `fn_80145844` | C |
| The battle clock | A frame counter that advances by a rate of 1 while a turn plays and 0 while it doesn't. The game sets the rate to 0 at the end of every turn and opens the menu. The code compares the clock for equality with whole frame numbers, so the rate can't be anything but 0 or 1. | `fn_801299B4`, `fn_80129DD0` | C |
| One card per side per round | Every command becomes a "card" in the round's slot. Card kinds, by the tables each one reads: 0 Run, 3 Guard, 4 a cannon, 5 Magic (the on-foot spell table), 6 Focus, 1 a ship item, 2 a party item, 7 a crew command. A crew command sets a used bit on the ship, so each works once per battle. | `fn_80143928` | C; the names are inferred |
| The four kinds of cannon are four timings | A cannon card's sub-kind says when it scores: 0 in its own round (a main cannon), 1 in every round from its own to a last one (a secondary), 2 in one later round (a torpedo), 3 in its own round and always landing (the special cannon). | `fn_80143928`, `fn_80143FA4`, `fn_8014359C` | C; which sub-kind is which cannon is inferred from the timing |
| Range is a bar on the round | Each round bars main-cannon fire, secondary fire, both or neither, per side. Torpedoes and the special cannon are never barred, and the special cannon skips the roll to hit that every other shot makes. This is why a torpedo still hits on a round where the guns can't reach. Damaging spells and items are barred with the main cannons. | the same three | C |
| Who has the upper hand | Each round the two ships' manoeuvre values are compared, each with a random spread of up to a quarter of their sum (a round can also have its winner fixed). Each side has two sets of bars for the round, and who won picks which one applies. One effect makes the party win outright. | `fn_80147CC8`, `fn_80144CE4` | C |
| Damage | Twice the attack minus the defence, times the round's factor for that side, with a random spread, then scaled by one of the target's six element values. A guarding target takes a fixed fraction. | `fn_80146BF4`, `fn_80146828` | C |
| Spirit | The party's shared gauge, as on foot. It gains a fixed amount at the end of each round. Focus adds twice the focusing crew member's own value, up to the limit. | `fn_801447A0`, `fn_80143928` | C; R for the gauge |
| Crew commands, spells and items | All of them resolve through one table of 18 effects: damage, repair, stat changes on four timers per side, a 1.5 times boost to attack, defence, speed and every cannon for one round, and one-round flags such as "the other side's cannon fire does nothing", "costs are halved", "Spirit gain is doubled" and "win the manoeuvre". | `fn_80146000` and its handlers | C; which named command sets which is not traced |
| Running away | A roll: 80 per cent, plus the party ship's manoeuvre value, minus the enemy's. A failed attempt turns the rest of the turn's cards into Guard. | `fn_80145D84`, `fn_80143928` | C |
| Winning | When the enemy's hull empties, the game copies values from the enemy ship's record and checks up to three bonuses against a table of conditions: always, 1, 10, 20 or 50 per cent, a hull threshold and two story flags. These look like the rewards and the drops. | `fn_8014419C` | C; inferred |
| The picture is a film | Each ship flies a lane baked from the round's route motion, one sample per frame. The camera is a scripted motion from the battle's model file. Cannons and turrets are tasks hanging off their ship, and the shot effects run between the two ship actors. | `fn_8015635C`, `fn_8012910C`, `fn_8014E0E4` | C; R for the lanes and camera |
| How long it takes | In the first battle a three-round turn plays for about 1,500 frames after the menus: about 25 seconds at 60 frames a second, or eight seconds a round. | R |

Three things stand out for a redesign.

1. **The rules and the picture are separate.** The cards resolve by numbers in a table.
   What you watch is a baked film of two ships on lanes with a scripted camera. Nothing
   in the rules knows where a ship is. Position exists only as each round's bars and
   factors, which the script wrote.
2. **The game resolves one round at a time.** Cards are committed and scored per
   round, even though the menu collects a whole turn first. Stopping for the menu is a
   choice the clock makes, not something the rules need.
3. **What makes these battles Skies** is the forecast (you can see trouble coming and
   plan around it), the three timings of gunfire, the shared Spirit gauge, the chance,
   and the captain's choices. A concept should keep at least those.

## The concepts

### 1. Brisk broadsides

**Pitch.** The same battle, in a third of the time. No rule, number or random draw
changes, so a fight under this option is the fight Dolphin plays, and Dolphin stays the
oracle.

**Core loop.** As today: fill the grid, watch the turn. What changes:

- **Fast-forward.** Hold a button while a turn plays (or set it always on) and the
  game steps two, four or eight times per drawn frame.
- **Short shots.** A `cinematics` setting of full, short or first time only. Short
  plays each round's shots at high speed with only the hits and the damage numbers at
  normal speed. First time only shows each kind of shot once per battle.
- **Repeat orders.** One button fills the grid with last turn's orders wherever they
  are still legal and affordable. The ring already remembers each crew member's last
  command; this does it for the whole grid.
- **Quick fills.** "All Focus" and "all Guard" for the turns where the forecast leaves
  nothing else worth doing.

**What it uses.** The battle clock can't run faster (it must land on whole frames), so
fast-forward steps the whole game more than once per drawn frame. That is what the
port's `--fast` does already for unattended runs. Skipping is the same thing with the
frames not drawn. The game can tell when a turn is playing from the phase bytes the
route timeline sets. Repeat orders goes through the menu's own handlers, so the game's
own checks decide what is legal.

**Risks.**

- Sound: several rounds' effects land close together, and music must not speed up.
- A dialogue box in the middle of a turn has to drop to normal speed. The clock rate
  going to 0 is the signal.
- Skipped frames hide effect bugs. Each battle should be compared with Dolphin at
  normal speed before it is trusted fast.

**Effort: small.** Fast-forward and short shots can land as a flag-gated add-on at any
time; they need no game code changed. Repeat orders needs the menu understood, so it
waits for the ship-battle menu to be consolidated, or drives the menu through the pad
the way the autopilot does.

**With live battles.** It shares the `cinematics` setting the live battles design
already proposes for S-moves ("the same wish as faster ship combat animations"). One
switch, one mechanism, both kinds of battle.

### 2. The helm row

**Pitch.** Keep the turns and the grid, and make the forecast something you shape. Today
the best play is mostly reading colours: Focus or Guard on the bad rounds, fire on the
good ones, save Spirit for the chance. The helm row adds the decision a captain would
make first: where to put the ship.

**Core loop.**

1. At the top of each turn the captain picks a **heading**, on a new row above the
   crew's:
   - **Close**: the guns bear on more rounds, for both ships, and hits are harder.
   - **Stand off**: only torpedoes and secondaries reach, for both ships.
   - **Cross**: spend Spirit to fight for the upper hand on every round of the turn.
   - **Break away**: the enemy's fire is weaker and running is easier, and so is your own
     fire.
2. The grid redraws with the forecast that heading gives.
3. The crew's commands are chosen as today, and the turn plays.
4. Holding the upper hand for several rounds running **earns a chance**, on top of the
   ones the script gives.

**What it uses.** The heading only edits values the rules already read: each round's
bars, its two damage factors and the manoeuvre contest. Resolution is untouched. The
script's own captain's choices do the same kind of thing by picking a different turn.

**What is new.** The helm row in the menu, a small table of what each heading does
(ours, so it can be in git), and a rule for how the enemy answers a heading.

**Risks.**

- **The film doesn't follow.** The lanes and cameras are baked per authored turn, so
  "Close" and "Stand off" look the same unless there is a turn template to match, and
  new lanes would have to be made by us.
- It is still turn-based, so it does not answer "slow" without concept 1.
- Bosses are authored around their forecast. A heading that removes a boss's dangerous
  round could flatten the fight, so each boss needs limits or a pin to classic.

**Effort: medium.** Needs the ship-battle menu and table consolidated (module 9 of the
[architecture plan](../architecture-plan.md)).

**With live battles.** The weakest link of the six: it shares the options table and
the pin list and nothing else. It is the answer to "what if ship battles stay
turn-based". Its heading idea is worth keeping inside concept 5.

### 3. The rolling grid

**Pitch.** The forecast grid stays, and it never stops. Rounds roll towards a "now"
line while the ships fight behind them, and you drop orders onto the rounds ahead. The
turn-based game's plan-then-watch becomes one continuous fight, and it is still
recognisably the same grid.

**Core loop.**

1. The grid becomes a strip: the current round at the "now" line, the next seven or so
   ahead of it, coloured as today, with the enemy's forecast and the chances marked.
2. A round lasts what it lasts now, about eight seconds in the first battle. The crew member whose round
   is coming up has until the line to be given a command. With no command they
   **Focus**, so doing nothing builds Spirit.
3. The ring opens over the fight and **slows battle time** while it is open, as in
   live battles. Orders can be placed several rounds ahead and changed until they reach
   the line.
4. A **timed brace**: Guard pressed just before a volley lands counts as a full Guard
   for that hit even if the crew member's command was something else, at a Spirit
   cost. It gives the hands something to do between orders.
5. Captain's choices and boss dialogue stop the clock and play as they do now.

**What it uses.** Nearly everything. The rules already commit and score one round at a
time, the script already supplies the rounds and the enemy's actions, and the classic
turn already plays at this pace. The whole change is that the clock does not stop at
the end of a turn, and the menu draws over a running battle.

**What is new.** The strip and the ring over a live scene, the default order, the
brace, and a time scale for the ship battle's tasks.

**Risks.**

- The classic menu assumes a stopped battle. How much of it can run over a moving one
  is the main unknown.
- One order every eight seconds may feel like watching with interruptions. The brace
  and placing orders ahead are the answer, and a prototype has to say whether they are
  enough.
- When the enemy's rules run relative to the party's orders is not traced. If they read
  the party's whole turn, committing a round at a time changes what they see.
- The scripted camera cuts to close-ups, and the strip has to stay readable over them.

**Effort: medium to large.** Needs module 9 consolidated, and the battle time scale
that live battles also needs.

**With live battles.** A close sibling. A round here is the "bell" there: the same
beat, the same Spirit arriving on it. The ring that slows time, the time scale and the
timed guard are the same pieces, built once. A player who learns one mode knows how the
other breathes.

### 4. Bridge command

**Pitch.** You are the captain, not the helmsman. The ship flies its authored course.
The four party members stand at stations, and the fight is about who is where and when
you give the word.

**Core loop.**

1. Four **stations**, one crew member each, changed at any time with a short delay
   while they cross the deck:
   - **Helm**: fights for the upper hand each round, with that character's Quick.
   - **Gun deck**: reloads and aims; that character's gunnery adds to every shot.
   - **Engine room**: channels Spirit, the way Focus does now.
   - **Watch**: shows further ahead on the forecast, and repairs a little each round.
2. Weapons reload on their own clocks. **Fire** is yours to call, per weapon, into the
   windows the forecast shows. Shots cost Spirit as now.
3. The ring slows time for Magic, Items, crew commands and Run.
4. The Delphinus's recruited crew already have posts in the game (helmsman, engineer,
   gunner, lookout and the rest). Here each strengthens their station, so who you
   recruited is felt in every fight.

**What it uses.** The forecast, the authored lanes and cameras (no new flight, no new
enemy movement), the same resolution for every shot, the crew command table, and the
per-character bonus the gun code already adds to a shot.

**What is new.** The station rules, reload times and a new HUD. All the numbers are
ours.

**Risks.**

- There are no deck animations for any of it, so the stations exist only in the HUD,
  and it could feel like a management screen laid over a film.
- Balance starts from nothing, and it is easy to land on "too much to juggle" or "the
  same assignment every fight".
- A second control scheme to learn, unlike on-foot battles in every way.

**Effort: large**, nearly all of it rules and HUD.

**With live battles.** It shares the beat, the slow-time ring and the Spirit rules. In
spirit it is the opposite: on foot you fight with your own hands, on the bridge you
give orders. That contrast could be a strength, or it could be one system too many.

### 5. The circling duel

**Pitch.** Real-time ship handling, on the terms the original's choreography sets: two
ships circling each other. You don't fly freely in three dimensions. You win range and
aspect, and the guns do the rest.

**Core loop.**

1. Both ships move on a ring around the middle of the arena. The stick does two things:
   **close or open the range** (long, medium, point-blank) and **gain or lose ground**
   around the circle, which turns a broadside into crossing the enemy's bow or showing
   them your stern.
2. The four kinds of cannon become four ways of shooting, keeping the timings they
   have today:
   - **Main cannons**: a heavy shot with a reload. They need a broadside and medium
     range or closer.
   - **Secondary cannons**: held to keep firing, short range, and they can shoot down
     incoming torpedoes.
   - **Torpedoes**: any range, slow, and they arrive later. You lead the target.
   - **The special cannon**: bow-on, during a chance. It stops the fight and plays in
     full, as an S-move does in live battles.
3. **Brace** on a button, with a timed brace for a hit you saw coming. Changing range
   band is the dodge.
4. **Spirit** arrives on the round's beat, and every shot costs what it costs now.
   Holding Focus channels more while the ship coasts, which is a risk you take by
   choosing where to coast.
5. **The forecast survives as a strip.** The enemy's scripted action for each coming
   round shows ahead of time, and in its round it becomes a wind-up you can see: a
   broadside lining up, a torpedo in the air, a special attack charging. Reading the
   forecast and being in the right place for it is the game.
6. The ring slows time for Magic, Items, crew commands and Run. Captain's choices and
   boss dialogue stop the clock.

**What it uses.** The hit and damage functions (so the numbers are provably the same),
the Spirit economy, the effect table, the enemy's stats, script and rules, and the
cannon and turret tasks, which hang off their ship and fire at the other ship actor
wherever it is (to confirm). The round's bars turn into the range band the enemy tries
to hold.

**What is new.** Ship movement on the ring (two numbers and a height, not a flight
model), the enemy's movement, arcs and ranges per kind of cannon, the wind-ups, a
chase camera, the HUD, and a table of our own values beside the game's data.

**Risks.**

- **The film is not used while you steer.** The baked lanes and scripted cameras only
  play for scenes, so the presentation of a normal exchange has to be rebuilt, and it
  has to look as good as the film it replaces.
- **Not every boss is a ship.** A Gigas doesn't circle. Those fights need their own
  entries, or a pin to the rolling grid or to classic.
- How far ships can move in a battle scene before the backdrop gives out is unknown.
- Whether the shot effects assume the baked distance between the ships is unknown.
- Dolphin can't play it, so balance and correctness need the tests live battles
  proposes: the same numbers proven, replays that repeat, an autopilot, telemetry.

**Effort: very large.** Needs module 9, and it is far cheaper after live battles have
built the time scale, the ring and the telegraph drawing.

**With live battles.** The twin. Position becomes yours, enemy attacks show before
they land, the round is the bell, the ring slows time, the big moves stop the fight,
and a small table of our own values sits beside untouched game data. The difficulty
presets (Wait, Standard, Rogue), the pin list and the testing plan carry over as they
are.

### 6. Open skies

**Pitch.** The world map's flight, with guns. Climb above the clouds, dive under the
enemy's keel, come about and rake them. The largest and loosest idea here.

**Core loop.** You fly as you do on the world map, with a lock on the enemy and guns
that bear by where they are mounted. Enemy ships fly the same sky. With
[roaming enemies](roaming-enemies.md), an enemy ship seen on the world map could be
fought where it is found, with no cut to a battle scene.

**What it uses.** The world map's ship movement and its sky test (where a ship may
fly), the port's sky pathfinding for enemy ships, and the ship's stats, weapons and
Spirit.

**What is new.** Everything else: enemy flight, gunnery in three dimensions, shells
and torpedoes as moving things, a combat camera, and battle-quality ship models in the
world map scene.

**Risks.**

- **Story battles don't fit.** They are scripted films with dialogue, phases and set
  pieces. Nearly all of them would stay classic, so this would cover random ship
  encounters and little else.
- The world map's flight is tuned for travel, not for turning fights.
- Memory and loading: the world map and a ship battle's models at once.
- None of the game's rules for range and advantage carry over, so the balance is new
  from the ground up.

**Effort: the largest.** Needs game/worldmap (module 8) and game/shipbattle (module 9)
consolidated, and roaming enemies working.

**With live battles.** It connects through roaming enemies more than through live
battles: both remove the cut between exploring and fighting. It shares the Spirit
gauge and the slow-time ring.

### An add-on for 3 to 6: boarding

When the enemy's hull is low, or on a chance, the captain may **board**: the fight
becomes a battle on the enemy's deck against its crew, classic or live, and winning it
ends the ship battle with a better prize or leaves the enemy without a weapon.

The game can already start a battle on demand with a chosen formation (the call that
scripts use, described in the roaming enemies design), and fights on a ship's deck are
already part of the game. What is new is going from a ship battle into an on-foot
battle and back with the ship battle's state intact, which nothing in the game does
today, and a table of which crew defends which ship.

This is the piece that would make the two redesigns one game: you break their ship in
a ship battle, then finish it in a live battle.

## Side by side

| | 1 Brisk | 2 Helm row | 3 Rolling grid | 4 Bridge | 5 Circling duel | 6 Open skies |
| --- | --- | --- | --- | --- | --- | --- |
| Answers "slow" | yes | no, needs 1 | yes | yes | yes | yes |
| Answers "repetitive" | partly | yes | partly | yes | yes | yes |
| Keeps the forecast | yes | yes, and you shape it | yes | yes | as a strip of wind-ups | no |
| Keeps the three gun timings | yes | yes | yes | yes | yes, as ways of shooting | loosely |
| Uses the scripted film | all of it | all of it | all of it | all of it | scenes only | none |
| Story bosses work as authored | yes | with limits | yes | mostly | case by case | no |
| Dolphin can check it | fully | effects only | effects and scripts | effects only | effects only | no |
| Shares with live battles | the cinematics switch | options, pin list | bell, ring, time scale, timed guard | bell, ring | nearly everything | ring, Spirit |
| Needs first | nothing | module 9 | module 9, time scale | module 9, time scale | module 9, live battles | modules 8 and 9, roaming enemies |

## My recommendation, and why

1. **Brisk broadsides first, on its own track.** It is the only concept that can land
   before the restructure reaches ship battles (module 9 is ninth of ten), and it makes
   every ship battle between now and the revamp shorter, including the ones in the
   playthrough.
2. **The circling duel as the revamp.** It matches the plan as it stood on 2026-10-23
   (real-time ship combat), it does for ships what live battles does on foot (position
   becomes the player's), and it keeps what is particular to Skies: the forecast, the
   three gun timings, the Spirit gauge and the chance.
3. **The rolling grid as its first stage.** It needs the same foundations and almost
   none of the risky parts (no new movement, no new camera, no new enemy behaviour), so
   it tells us early whether a ship battle that never stops is fun. It then stays in the
   game as a mode of its own and as the fallback for a Gigas or any boss that won't
   circle. The pin list gets three levels: classic, rolling, duel.
4. **Heading and stations as ingredients.** In the duel, the heading is what the stick
   does, and stations could be a quiet layer under it (who is at the helm sets how fast
   the ship answers) without a second control scheme.
5. **Boarding once live battles exist**, as the bridge between the two.
6. **Open skies only if roaming enemies proves out on the world map**, and then for
   random encounters.

The order relative to everything else is already set: the ship revamp comes after the
battle rework (2026-10-23), and nothing here changes that.

## A prototype battle

Whatever is chosen, the first battle to try it on is the Blackbeard, from the first menu
at frame 9000 of Endymion's save (`drive.txt`). It has a recording that reaches it, a
written procedure for driving it, both cheats, and a comparison with Dolphin of its
start. Under `--invincible` it runs its full length, with a chance turn and three
phases.

## Open questions

To answer from the code and from traces before any of these becomes a design. Answering
them would also fill out [game/ship-battles.md](../game/ship-battles.md).

| Question | Where to look | Matters for |
| --- | --- | --- |
| What draws a round's colour, and which of the round's values it reads | The grid's draw code, the round records (`fn_80148954`) | 2, 3, 5 |
| When the enemy's rules run, and whether they see the party's whole turn | `fn_80145844`'s callers | 3, 5 |
| What marks a round as a chance | The round records and the ring's S-Cannon entry | all |
| Which crew command, spell and item sets which of the 18 effects | The effect codes in the three tables, with a run | 2 to 5 |
| How a captain's choice reaches the script's pick of the next turn | The script commands around `fn_801486CC` | 2, 3, 5 |
| Whether the menu can run while the clock does | The menu tasks and the phase bytes | 3, 4, 5 |
| Whether shot effects follow the ship actors wherever they are | The cannon and turret tasks (`fn_8014B6F8`, `fn_8014BD90`) with a ship moved by hand | 5, 6 |
| How big a battle scene is, and what a Gigas fight is made of | A run of a later battle from one of Endymion's saves | 5 |
| Which task every ship-battle task hangs from, for a time scale | The scene reset (`fn_8012A634`) and the route owners | 1, 3, 4, 5 |
| Whether sound effects survive several steps per drawn frame | A fast-forward spike on the Blackbeard | 1 |

## What needs a decision

1. **Captain or helmsman.** Do you want to steer the ship (5, 6), or to command it (3,
   4)? This is the real fork.
2. **Is the forecast grid worth keeping** as the thing that makes these battles Skies,
   or is it part of what feels slow?
3. **Fast-forward now**, ahead of the restructure, as a flag-gated add-on (recommended),
   or with everything else later.
4. **Story bosses**: adapt each one to the new mode as the playthrough reaches it, or
   let the big set pieces stay on the classic or rolling system for good.
5. **Boarding**: wanted, or a distraction.
