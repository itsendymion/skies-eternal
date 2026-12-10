# Making the world map feel vast again (research and options)

Status: **research and proposal** (2026-11-15), from Endymion's note of the same day: the
world map felt massive back in the day and feels small now. Part of it is art (the
destinations are tiny replicas of the places they stand for), and once the ship has every
upgrade and can cross the whole world, the illusion of scale breaks.

**Decided (Endymion, 2026-11-15):** the smaller, slower ship is the way to make the world
feel big; no instant travel; the destinations get better replicas, leaning toward the
real town, on a model pipeline built first; and the prototype waits until after the
restructure. See [Decisions](#decisions).

Nothing here changes game code. This is what the world map is made of, why it reads as
small, and the options from cheap to ambitious, with what each does to discoveries,
encounters, story scripts and saves. How the world map draws itself is written up in
[docs/game/world-map.md](../game/world-map.md) ("How big the world is" holds this
investigation's measurements).

Everything below is read from the code and from the disc's files on the Mac (2026-11-15).
Nothing was watched in a run except where a run is cited.

## The short version

- **The world is 92 seconds across.** The map is 16,800 by 14,400 units and wraps on
  both axes, so no two places are more than 11,063 units apart. The Delphinus flies 4
  units a frame at 30 frames a second: 92 seconds between the two farthest points in the
  world, 20 seconds across one of the map's 42 cells, 1.4 seconds over a town.
- **You only ever see ten seconds ahead.** Fog starts 420 units from the camera and is
  total by 1,280, and islands are not drawn past 1,200. That is 2% of the world on
  screen at a time. The fog is what made it feel big: the game hides how close
  everything is.
- **Upgrades don't make the ship faster. They take the walls away.** The Little Jack's
  top speed is 3 and the Delphinus's is 4 from the day you get it. What the later
  upgrades change is which barriers stop the ship. With all six pass bits nothing does,
  the route between any two places is a straight line, and the 92 seconds show.
- **The cheapest real fix is a smaller, slower ship, not a bigger world.** Shrinking the
  ship, its speed and the camera's distance by the same factor draws exactly the picture
  a scaled-up world would, and leaves every coordinate where it is: discoveries, story
  scripts, the map screen and saves are untouched. Scaling the coordinates themselves
  means rewriting constants in at least 41 game functions, converting every map file and
  script, and breaking saves, for the same picture.
- **Longer trips need three companions**: encounters paced by distance and not by time,
  travel that gets faster as something earned (no instant travel), and a space between
  places worth crossing (clouds with depth, ship traffic, far silhouettes).
- **The replica towns are the expensive part.** Textures are already on their way (the
  HD pack covers these files). Better geometry needs a model pipeline the port doesn't
  have yet, and that pipeline is the first thing to build for the destinations. A
  shrunk ship makes this more urgent, because every island gets bigger on screen.

Recommended order, once the restructure is done: prototype the scale option at 2, 3 and
4 with the encounter pacing fix (small, host code only, behind a flag) and judge the
feel on the Mac; make the space between worth crossing (atmosphere, traffic); build the
model pipeline and try it on one town; then settle how travel speeds up.

## Decisions

Endymion's answers of 2026-11-15 to the questions this document first ended with.

| Question | Answer | What it changes here |
| --- | --- | --- |
| Is a smaller, slower ship the right reading of scaling up? | Yes. The goal is only that the world feels big. More ship traffic and a world that feels lived in are wanted too, and all of it helps the later online version. | Option 1 is the plan. Option 6 moves up from a nice extra to part of the plan. |
| How to get around a bigger world? | Not settled. He is against instant travel: it is too convenient (said as someone who misses the old FFXI days). Perhaps a progression item that makes the ship fly faster. Part of the answer should be making the space between more compelling. | Option 4c is dropped. A speed upgrade is added as 4d. 4a and 4b stay as candidates for him to weigh. |
| Better replicas, or the real town from the sky? | Better-looking replicas, maybe something closer to the real town. Either way a model pipeline is needed to experiment. | The model pipeline is option 7's first step, and 7e becomes something the pipeline bakes. |
| Prototype now or later? | Later, after the other queued work. | Nothing is built until the restructure is done. |

Still open: how long the longest trip in the world should be (which sets N), and which
of 4a, 4b and 4d to build.

## How big the world is today

| Thing | Size | Where it comes from |
| --- | --- | --- |
| World | 16,800 by 14,400 units, wrapping east-west and north-south. x runs from +8,400 to -8,400, z from -7,200 to +7,200. | `fn_800D1630` (the wrap), `fn_80090598` (shortest-way distance) |
| Cells | 7 by 6 cells of 2,400 units. Each is one terrain file, `fiel<row><column><version>.mld`: 42 cells in up to seven story versions, 94 files, 0.14 to 1.3 MB each, 56.9 MB in all. Only the ship's cell and its eight neighbours are loaded. | `fn_800C7F64`, `fn_800C8C54` (the threshold is 1 cell) |
| Flight band | -150 to +150 in height. Ships with the right bits climb to 400 and sink to -250. Cloud sheets lie at +150, -150 and -250. | `fn_800CF6A8`, `fn_80114B24`, `a099a.mld` |
| Ship speed | A top speed per ship class, in units a frame: 3.0 for classes 0 to 3 (the Little Jack is class 0), 4.0 for classes 4 to 16 (presumably the Delphinus at each upgrade; which class is which isn't traced). Whatever the wind adds, a frame's movement is cut to 4. The same number is the ship's reach in the collision tests, so the game already treats it as the ship's size. | `lbl_802E1154` (first float of each 0x20-byte record), `fn_800CFBF4`, `fn_800CFDF0`, `fn_8011513C` |
| Acceleration | 0.08 to 0.1 units a frame each frame at full stick: top speed in under two seconds. Turning is by angle, about 1.8 degrees a frame. | `fn_800CFBF4`, [autopilot](../autopilot.md) |
| Frame rate | 30 frames a second. | `fn_801DC420` waits two retraces a frame; the Mac run in [bump-mapping.md](../bump-mapping.md) held 30 fps |
| Camera | 15 units behind the ship, aimed 4 units above it, pitched 15 degrees down in the default view. Five views on the D-pad. | `fn_800C5940`, `fn_800C56AC`, `lbl_802E0F14` |
| Fog | GX's squared-exponential fog in the sky's colour, starting at 420 units and ending at 1,280: half fogged by about 720, nine tenths by 1,000. | `fn_8009A700` sets the range, `fn_800D2140` applies it |
| Draw distance | Islands, discoveries and the cloud walls draw with the far plane at 1,200. The sky dome draws to 25,000 and the moons have their own range. | `fn_800C79C4`, `fn_800DD5B4`, `fn_800DCB78`, `fn_8009A700` |
| Islands | 240 island pieces in the first story version. Median radius about 250 units, a quarter under 145. The islands that carry a name tag measure 50 to 270 units in radius. | the cells' `fldIsland` records, by their models' bounding spheres (rough) |
| Other ships | 6 to 12 units in radius. The player's ship is of that order: the camera sits 15 units behind it. | the cells' `fldManshipE` and `fldManshipF` models |

Flying times at 30 frames a second:

| Trip | Units | Little Jack (3) | Delphinus (4) |
| --- | --- | --- | --- |
| Over a town (about 170 across) | 170 | 1.9 s | 1.4 s |
| Out of the fog to arrival | 1,200 | 13 s | 10 s |
| One cell | 2,400 | 27 s | 20 s |
| Pirate Isle's dock approach to the dark sky's point toward Valua | about 6,290 | 1 min 10 s | 52 s |
| The two farthest points in the world | 11,063 | 2 min 3 s | 1 min 32 s |
| Once round the world, east-west | 16,800 | 3 min 7 s | 2 min 20 s |

A run in the port agrees with the Little Jack's figure: `skyto` flew 3,066 units with
five corners in 1,080 frames ([autopilot](../autopilot.md)).

For comparison, Pirate Isle on foot is about 640 by 470 units, and Vyse runs about 1.5
units a frame, so crossing the village takes around 14 seconds. Its replica on the world
map is passed in under two.

## Why it feels small

1. **Time.** Nothing is more than a minute and a half away. Memory says hours, because
   in a first playthrough the walls, the fog and a battle every few hundred frames of
   flying stretch every trip.
2. **The walls go.** A ship class is a speed and six pass bits (`lbl_802E1154`,
   `fn_80114B24`): bits 1, 2, 4 and 8 open the four kinds of barrier, 0x10 lets the ship
   above the upper clouds and 0x20 below the lower ones. Of the classes with
   speed 4, the first three have none, the next three 0x04, 0x05 and 0x0D, and the
   later ones 0x3F. The world is
   the same size all game. What the upgrades remove is the detours, and above the
   clouds there is little in the way at all.
3. **The fog stops working.** Fog at 1,280 units is a ten-second horizon. On a first
   trip the next island appears out of nothing, which reads as distance. Once the
   player knows the map, an island that pops up ten seconds after the last one reads as
   a small pond.
4. **The ship is drawn far out of scale.** A town is 100 to 500 units across and the
   ship is several units long with the camera 15 behind it, so Pirate Isle looks about
   ten ships wide. Next to the ship, the islands are models on a table. This is the
   part that is "art", but it is a ratio, and half of a ratio is the ship.
5. **Nothing in the middle distance.** The sky is a dome painted one blended colour, three
   flat cloud sheets and six moons that rise on approach
   ([the world map](../game/world-map.md)). Between the ship and the fog there are a few
   wisps (`fldFlycloud`), sky fish and the odd ship. There is no layer that moves slowly
   against a layer that moves quickly, which is what the eye uses to judge size.

## What the world map is made of

What an option has to keep working, and where each thing keeps its positions:

| Thing | Count (first version) | Positions live in | Notes |
| --- | --- | --- | --- |
| Islands and their collision | 240 `fldIsland`, 102 `fldGeneral` kinds | cell files, world units | One model each, drawn to 1,200 units |
| Sky surfaces and barrier walls | 3 `ground` records | `a099a.mld` collision | Say where the ship may fly; their surface kinds feed the encounter zones |
| Cloud walls, reefs, rocks | 75 `fldStorm1`, 39 `fldGansyo`, 37 `fldAster`, 38 `fldAsterWall` | cell files, plus offsets in the 2,400 grid | [The cloud walls are storms on a grid](../game/world-map.md) |
| Discoveries | 68 `fldHakken` boxes on the map, of the table's 89 | cell files | Half-width 100 and half-height 70 units; the compass spins inside the box (`fn_800DD5B4`) |
| Sky fish | 97 schools (`fldFish1`, `fldFish2`) | cell files | Wander, follow the ship's cell |
| Other ships | 41 (`fldManshipE`, `fldManshipF`) | cell files | What they do isn't traced |
| Name tags | 33 `fldName` | cell files | Presumably the place names shown on approach; not traced |
| Sky, fog, light, cloud tint | 7 sample points each | `a099a.mld` option lists | Blended by distance over the wrap |
| Moons | 6 `fldMoon2` | `a099a.mld` | Rise within a set distance of a point |
| Encounters | a 7 by 6 grid of zone bytes, by story stage, altitude band and surface kind | `fn_8009C518`'s table and `a099a.ect` | [Random encounters](../game/random-encounters.md). The roll is per frame of movement, not per unit flown |
| Map screen | explored bits on a 14 by 12 grid (1,200-unit squares) in the event flags | `fn_8016DBAC`, `wmaparea.bin`, `hrs_wmap.mll` | Saved with the flags |
| Flight HUD | compass, altitude panel, camera-angle panel | `fn_8016B4F0`, `fn_8016C2C0` | Headings and heights only |
| Story | 16 versions of the map (`a099a` to `a099q`) and 16 scripts (`me099a.sct` and on, about 220 KB unpacked each) | positions as plain numbers in the scripts, mixed with flag numbers | A script's numbers can't be told apart without decoding each command |
| Saves | the ship's position on the world map | the route-warp records (`lbl_8030A77C`) | World units |
| Grid arithmetic | 2,400, 1,200, 8,400, 7,200, 16,800 and 14,400 as constants | at least 41 game functions, each with its own copy | `fn_80090A7C`, `fn_80090BE4`, `fn_800C8C54`, every `fld*` handler |

## Options

Effort: S is days, M a week or two, L several weeks, XL more. Each option is a flag,
off by default, and with it off no code runs, so replays and Dolphin comparisons are
untouched.

### 1. A smaller, slower ship (`--world-scale N`)

The core option. Scaling the world up by N and scaling the player down by N are the same
picture. The second leaves the world's data alone.

With scale N:

- **Speed.** The ship's top speed becomes 3/N or 4/N. A cell takes N times as long.
- **Ship.** The ship's actor is drawn at 1/N (actor scale, `+0x50`), and its reach in
  the collision tests shrinks with it, since the game uses one number for both.
- **Camera.** Distance 15/N and aim height 4/N (camera state `+0xCC`, `+0x30` to
  `+0x38`, set once by `fn_800C5940`), so the ship fills the same part of the screen and
  nearby wisps pass at the same apparent speed. The sense of speed is unchanged. Only
  the islands slow down and grow.
- **Fog and draw distance stay where they are in world units.** The horizon becomes 10 x
  N seconds away with no change at all.

| N | One cell | Out of the fog to arrival | Farthest two points | A town looks |
| --- | --- | --- | --- | --- |
| 1 (retail) | 20 s | 10 s | 1.5 min | 10 ships wide |
| 2 | 40 s | 20 s | 3 min | 20 |
| 3 | 1 min | 30 s | 4.6 min | 30 |
| 4 | 1 min 20 s | 40 s | 6 min | 40 |

Everything that is the ship's size has to shrink with it, and this list is the real
work: sky fish (or a school looks like whales), other ships and their speeds, the wake
and ripple effects (`fldWave`, `fldRipple`, `fldTouch`), the wisps, the discovery
sparkle, and the wind that pushes the ship in the rifts (`fn_800CF554`,
`lbl_802E1118`, `lbl_802E1124`), which would overpower a ship a quarter as fast. Each is
its own handler with its own sizes and speeds.

| Effect on | |
| --- | --- |
| Discoveries | None in the data. A box takes N times as long to cross, so the compass gives more warning. Rewards are unchanged. |
| Encounters | Rolled per moving frame, so untouched they would be N times as many per trip. Fix: let the encounter clock tick on one frame in N, by holding the scheduler's off switch the other frames. Battles per distance are then exactly retail's. The grace period and the 480-frame jump stretch with it, which is right. |
| Story scripts | Coordinates are untouched, so every trigger and placement works. Scripted flights and cutscenes on the map are timed in world units and would show a small ship moving N times too fast: the option stands down while an event has the player (`lbl_80347408`), easing the ship and camera back to retail scale. Needs a look per scene. |
| Saves | Fully compatible both ways. A save made with the option loads without it and in Dolphin. |
| Recorded sessions | Pad recordings that cross the world map only replay with the option off. |

Effort: **S** for a prototype that scales speed, ship and camera and paces encounters,
in host code. **M** to shrink the ship-sized things properly. Risks: the near plane (1.1
units) against a camera 15/N away; parts of the ship that don't follow the actor's scale
(smoke, propellers, shadow); islands seen N times closer show their polygons and texels
(options 5 and 6); landing and A-button prompts are in world units and should just work,
but need a run.

Where the speed is applied matters. The prototype can shorten each frame's movement
after the game's ship update, with no game-code edit. The clean form is one factor on
the velocity inside `fn_800CFDF0`, behind the option, once the restructure reaches the
ship.

### 2. Camera and lens (no new art)

Small, and useful with or without option 1.

- A slightly wider lens and a lower camera put more sky and more parallax in frame. The
  field of view comes from the Ninja screen distance (`fn_802993C8`); its value on the
  world map isn't read yet and is the first thing to measure.
- Ease the camera back a little at full speed and in when stopped, so speed reads
  without the world passing faster.
- When an island is near, lift the look-at so the island towers over the ship and is not
  looked down on. Looking down on things is most of what makes them toys.

Effects on discoveries, encounters, scripts and saves: none. Effort **S**. Risk: the
game's five views and the forced view near landings (`fn_800C5530`) have to keep
working, and widescreen changes the lens too ([widescreen](../widescreen.md)).

### 3. Fog and far silhouettes

Fog and speed have to move together. Seeing farther in a world this small makes it
smaller: the next continent would be in view from the last one. With option 1 at N = 3
or 4 there is room to push the view out.

- **3a. Retune the fog** (S): start it later and end it at the same place, so islands
  hold their colour longer and fade faster, and tint by height so the lower sky is
  hazier than the upper. Two numbers in `fn_8009A700`'s call; the prototype can write
  the fog record after it.
- **3b. Draw islands to 2,400** (S to try): the nine loaded cells always cover 2,400
  units in every direction, so the far plane and the fog's end can double with no
  change to loading. Islands, discoveries and walls each set their own far plane, from
  shared constants loaded with the game's data.
- **3c. Far silhouettes** (L): beyond the loaded cells, draw every island as a
  low-detail shape faded almost to the sky's colour, out to a cell or two more. The
  eye then has a far layer that barely moves, a middle layer and the ship, and a
  continent can loom for a minute before it arrives. Either load 5 by 5 cells (the
  cells average about half a megabyte; roaming enemies' step 0 found 41 MB free in the
  main heap and 9 MB for textures on a dungeon map, and the world map needs its own
  measurement), or have the port read all 42 cells once and keep simplified copies of
  its own, outside the game's heap.

Effects: none on discoveries, encounters, scripts or saves. Risk for 3b and 3c: pop-in
at the cell edge if the range outruns the loading; the story versions swap cells
(`lbl_802E0F40`), so far copies must follow the same rule.

### 4. Getting around a bigger world

Longer trips are only welcome the first time. Endymion's steer (2026-11-15): no instant
travel, travel that gets faster as something earned, and above all a space between
places that is worth crossing (options 5 and 6). So the candidates are the ones where
the ship still flies the distance:

- **4a. High-altitude cruising** (S on top of option 1). Above the upper cloud sheet
  the scale eases back toward 1, so the ship crosses the world at retail speed or
  faster, with cloud under it and the land hidden. The game hands this out by itself:
  the ship can't climb there until the story gives it pass bit 0x10. Low and slow to
  explore, high and fast to travel. Encounters above the sheet stay as the game's own
  altitude bands have them.
- **4b. Set a course** (M). Pick a destination on the Map screen and the ship flies
  itself there. The planner exists: `src/devtools/skynav.c` plans on the ship's own sky
  test, around islands and the barriers the ship can't pass, and the autopilot's
  `skyto` already flies its paths. It needs a way to pick the target, the wrap (the
  planner doesn't cross it yet) and an optional fast-forward. Because it flies the real
  sky it can't skip a barrier or a story gate, and a battle on the way interrupts it as
  it would the player.
- **4c. Sail to a port: dropped.** An instant jump from the Z menu to a port already
  visited. Endymion ruled out instant travel, and it could also cross a barrier the
  current ship can't or reach a place the story has closed.
- **4d. A faster ship as progression** (S on top of option 1, plus design). Endymion's
  idea. The game never raises the ship's speed after the Delphinus arrives, so this is
  new: engine upgrades that are found, bought or earned, each raising the top speed a
  step. With option 1 the top speed is 4/N, and the upgrades give some of it back: at
  N = 3 the longest trip starts near five minutes and a fully upgraded ship might halve
  it. The world still has to be flown, early trips feel long in the way the first
  playthrough did, and late speed is something the player did. It is one number per
  ship class (`lbl_802E1154`'s first float, or the scale factor itself), so it costs
  little to build. What it needs is design: what the items are, where they come from,
  and how fast is too fast for the fog. 4a is the same idea given by altitude; the two
  can be one system, with cruising height as the last upgrade.

Effects: none beyond option 1's on discoveries, scripts or saves. 4d's upgrades need a
place in the save, which would be the port's own data beside the game's.

### 5. Atmosphere

What makes distance visible. All of these are looks only, and none affects
discoveries, encounters, scripts or saves.

- **Real clouds** (`--real-clouds`, a prototype on branch
  `claude/project-thread-mknp2g`): raymarched clouds in two slabs, a deck and cumulus
  above, fixed in the world, lit from the god rays' sun, about 0.3 ms a frame on the
  Mac. This is the biggest single help: cloud towers between the ship and an island
  are the middle distance the world map lacks, and their size is in world units, so
  with option 1 they get N times bigger beside the ship for free. To do: tune the
  slabs to the flight band (the game's own sheets are at +150, -150 and -250), and let
  the game's storm walls and the clouds agree where the barriers are.
- **Aerial perspective** (S): the fog already takes the sky's colour. Add a height
  term and a little desaturation with distance in the same pass, so far islands go
  blue and flat before they go.
- **Cloud shadows and god rays** (`--god-rays`, branch `claude/project-thread-kt34sc`):
  shadows of clouds crossing an island are a strong size cue. Rays exist; shadows on
  land are new (M).
- **A far horizon** (M): the dome is one blended colour. A ring of distant cloud bank
  drawn at the dome's range, lit by the region's light, gives a layer that never moves.

### 6. Filling the empty sky

Things between the islands, so a longer trip has something in it. Endymion asked for
this by name (2026-11-15): more ship traffic, and a world that feels lived in. With
instant travel ruled out, this is what makes a long trip welcome, so it is part of the
plan and not an extra.

- More of what exists: sky fish schools away from islands, wisps at more heights.
- **Ambient traffic** (M): merchant and patrol ships on lanes between ports, built on
  the game's own other-ship objects (41 are placed in the first version; what they do
  today isn't traced). Looks only at first. Lanes come from the planner's paths between
  ports, so traffic follows the routes a ship can really fly, and busier near towns.
  Later steps, each its own design: ships that can be hailed for trade or news, patrols
  that react, fishing boats at the schools, ships docked at the ports they serve.
- **Debris and rocks** near reefs and rifts, birds near land (M, needs small models).
- **Weather cells** (M): local rain and lightning that drift, from the game's own
  `fldRain`, to fly around or through.
- **Roaming enemies** on the world map fill the same space with something to do
  (below).

Effects: none on scripts or saves if they are looks only. Anything the ship can touch
(traffic that hails, rocks that block) changes play and belongs in its own design.

### 7. Destinations worth arriving at

The replica problem. Endymion's answer (2026-11-15): better-looking replicas, maybe
closer to the real town, and a model pipeline first so both can be tried.

**The model pipeline comes first.** Three pieces, the first two useful on their own:

1. *Export* (M). A tool that turns a model in a `.mld` file into an ordinary editable
   format (glTF) with its textures, from the user's own disc into `build/`. The format
   is already described in `src/formats/model_data.c`. Read-only, runs offline.
2. *Replace* (M to L). A loader that swaps one record's model for a replacement at draw
   time, keyed by file and record as the texture pack keys textures by content.
   Collision stays the original's, so landing and the barriers don't change. The open
   choice is whether a replacement is rebuilt into the game's own chunk format (the
   game draws it, lights it and fogs it like any island, and it fits the modding plan's
   round trip) or drawn by the port beside the game's draw (free of the format's
   limits, but it has to match the game's light and fog by hand). Rebuilding is the
   better first try.
3. *Experiment* (per island). With those two, 7d and 7e below are afternoon
   experiments and not designs: repaint and remodel a replica by hand, or bake the
   real town into one.

In order of cost:

- **7a. HD textures** (under way). The texture pack ([texture-packs](../texture-packs.md))
  replaces textures by content, and the cells are ordinary model files, so the islands
  are covered by the same job. With option 1 the islands are seen N times closer, so
  this stops being optional. To check: how many of the cells' textures the repaint has
  reached, and whether they hold up at that distance.
- **7b. Surface detail in the shader** (S to M). Bump mapping already gives the world
  map's islands relief ([bump-mapping](../bump-mapping.md)). A fine detail texture that
  fades in up close hides the texels of a rock face without new art.
- **7c. Smoother shapes** (M to L). Subdividing the island meshes at load, the wishlist
  item for the Dark Rift tunnel, rounds off the worst silhouettes. It can't add
  houses.
- **7d. Replacement models** (L for the pipeline, then per island). A loader that
  swaps an island's model for a detailed one, as the texture pack swaps textures. The
  port has none yet; it is the asset tooling the modding plan asks for anyway
  (round-trip export and rebuild of the game's model format). Only the 33 named places
  matter at first. Collision stays the original's, so nothing about landing changes.
- **7e. The real town, seen from outside** (an experiment on the pipeline). With option 1 at N = 4, a
  ship-sized view of Pirate Isle's replica is the same size on screen as its on-foot
  map at retail scale: the replica is about 170 units across and the village about 640.
  So the on-foot scene's own geometry, drawn at a quarter size where the replica
  stands, would be a destination with every house in place. With the pipeline this is
  a bake and not a second scene loaded at run time: export the town's on-foot models,
  merge and simplify them into one model offline, keep the replica's own rock
  underneath, and install the result as the replica's replacement. It is made on the
  user's machine from their own disc, like a texture pack. On-foot scenes aren't built
  to be seen from outside (no undersides, no backs, rooms kept apart), so it will work
  for some places and need hand repair for others.
- **7f. A closer approach** (M). Instead of landing from a distance with A, the last
  stretch is flown: the camera drops, the island fills the frame and the dock comes up.
  The game has docking motions for the ship (`fn_801117C4`, `fn_80112498`; where it
  plays them isn't traced). This is presentation around the same landing trigger.

Effects: none on discoveries, encounters, scripts or saves while collision is
untouched. 7d and 7e must follow the story versions of each cell.

### 8. Scaling the world's coordinates (not recommended)

The literal reading of "scale up the overworld": multiply every position by N.

What it takes: the grid and wrap constants in at least 41 game functions (each function
has its own copy, and 14,400 is also the encounter rate's divisor, so they can't be
changed in one place); every position, model, collision mesh and option list in 94
cell files and 16 map files, converted at load; the fog, the far planes and the
streaming; the encounter grid; the seven sky points; the map screen's 14 by 12 grid;
every position in 16 scripts, which can't be found without decoding the script
commands; and the ship's position in every save, which would no longer load in the
other scale or in Dolphin.

What it buys over option 1: nothing on screen. Its one advantage is that things the
ship's size (fish, other ships, effects) need no work, because the ship is unchanged.
That list is shorter and safer than this one. Effort **XL**, risk high, and it has to
wait for the restructure. Listed so it is on record as considered.

### 9. Walls that slow instead of stop (later)

The late game removes every barrier. A softer version of the same idea would keep some
geography after the last upgrade: rifts with headwinds and turbulence that cost time
(the game has wind that pushes the ship, `fn_800CF554`), reefs that must be threaded.
This changes play and the feel of the upgrades, so it is a design of its own. It is
here because it is the direct answer to "once I can fly anywhere the illusion breaks".

## Summary

| Option | Feels bigger by | Discoveries | Encounters | Scripts | Saves | Effort | Risk |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1. Smaller, slower ship | time and size, the most | unchanged | paced by distance | stand down in events | compatible | S, then M | medium: ship-sized things, cutscenes |
| 2. Camera and lens | framing | none | none | none | none | S | low |
| 3a, 3b. Fog and range | depth | none | none | none | none | S | low, only with 1 |
| 3c. Far silhouettes | depth, a lot | none | none | none | none | L | medium: memory, versions |
| 4a. High-altitude cruising | keeps 1 tolerable | none | as the game's bands | none | compatible | S | low |
| 4b. Set a course | keeps 1 tolerable | none | interrupt it | none | none | M | low |
| 4c. Sail to a port (dropped) | keeps 1 tolerable | none | none | sequence breaks unless ruled out | pose only | M | medium |
| 4d. Faster ship as progression | makes speed earned | none | none | none | upgrades in the port's save data | S, plus design | low |
| 5. Atmosphere | depth | none | none | none | none | S to M each | low |
| 6. Filling the sky | things to see | none | none | none | none | M each | low |
| 7a to 7c. Textures, detail, smoothing | closer looks hold up | none | none | none | none | S to L | low |
| 7. Model pipeline, then 7d and 7e | the replicas themselves | none | none | follow versions | none | M to L, then per island | medium |
| 8. Scale the coordinates | same as 1 | converted | grid rewritten | every script decoded | broken | XL | high |
| 9. Soft walls | geography that lasts | none | none | none | none | M, plus design | changes play |

## Recommendation

Revised after Endymion's answers (2026-11-15). All of it waits for the restructure; the
order is for when it starts.

1. **Prototype option 1 with 2 and 3a**, at N = 2, 3 and 4, with encounters paced by
   distance. A few days' work, host code, no game-code edits. My guess is that N = 3 is
   the answer: a minute a cell, half a minute from first sight to arrival, under five
   minutes for the longest trip in the world. How long that trip should be is still
   his to say.
2. **Make the space between worth crossing**: real clouds tuned to the scale, aerial
   perspective and the far horizon (option 5), then ambient traffic and the rest of
   option 6. With no instant travel this carries as much weight as the scale itself.
3. **Build the model pipeline** (export, then replace), and use it to try a hand-improved
   replica and a baked real town on one island. It is also the first asset tool the
   modding plan asks for, so it can start whenever a thread is free: its export half
   touches no game code and doesn't depend on the scale option.
4. **Decide how travel speeds up** once the prototype shows how the long trips feel:
   engine upgrades (4d), cruising height (4a), a course the ship flies itself (4b), or
   none.

Not recommended: option 8. Dropped: 4c. Option 9 and anything in 6 that the ship can
touch are separate designs.

## How it ties in

- **Day and night** ([day-night-cycle](day-night-cycle.md)): its proposed day is 24
  minutes. At retail scale that is ten trips round the world. At N = 3 the longest trip
  is a fifth of a day, so a flight can leave at noon and arrive at dusk, which is what
  a day-night cycle is for. Both features are host-side and rewrite or read the same
  objects (`fldColorsky`, the fog), so option 3a's fog and the cycle's fog colour must
  be applied in one place. Night also hides distance, so the far silhouettes should
  dim with it.
- **Roaming enemies** ([roaming-enemies](roaming-enemies.md)): its world-map section
  says sight and leash ranges scale with the ship's speed and depend on the draw
  distance. With option 1 the ship is slower and the horizon further in time, so
  roamers can be seen and steered around, which that design wants. Roamers are
  ship-sized things: they shrink with the ship, like the sky fish they are modelled on.
  The two features share the encounter scheduler's off switch (so does the cheats
  menu), so one owner has to hold it for all three. With roamers on, option 1's
  encounter pacing isn't needed.
- **Ship combat** ([ship-combat-concepts](ship-combat-concepts.md)): concept 6, open
  skies, is free flight on the world map. It needs the world map to have room, and
  this is where the room comes from.
- **Graphics add-ons**: real clouds and god rays are covered above. Bloom and cel
  shading work on the finished frame and don't care. Bump mapping matters more as
  islands get closer.
- **Widescreen and 120 fps** (queued for after the restructure): a wider frame shows
  more sky, which helps. Higher frame rates must keep the ship's speed per second, and
  the scale factor is the same kind of change, so the two should share the place where
  the ship's step is scaled.
- **The online version** (plan only): Endymion pointed out this helps it. A shared sky
  needs room, and 92 seconds across is not room for many ships. Because option 1
  leaves every coordinate alone, a server that owns positions in world units doesn't
  care about the scale; it only has to be one value for everyone in a sky and not a
  per-player flag. Ambient traffic is the same machinery as other players' ships:
  ship-sized things drawn at the ship's scale, moving on lanes or on the network's
  word. No instant travel suits a world where meeting other ships on the way is the
  point, and a ship that gets faster as it is upgraded matches the online plan's
  climb from a Little Jack class to a Delphinus class.
- **Modding** (the long-term plan): a bigger-feeling world has room for added islands,
  and 7d's model loader and the cell format notes here are the first pieces of "easy
  additions to the world map".
- **The restructure** (decision 0021): the prototype is host code in a feature folder
  (`src/features/worldmap/`, the folder the day-night design also proposes). The clean
  hooks (the ship's step in `fn_800CFDF0`, the camera's distance) wait for
  `game/worldmap` and the ship's part of `game/field` to be consolidated.

## Prototype scope

Queued until the restructure is done (Endymion, 2026-11-15), alongside widescreen, 120
fps and lip sync. Each step needs the Mac, in its own worktree.

**Step 0: measurements.** The world map's field of view; free heap on the world map;
whether the ship's actor scale shrinks the whole ship (sails, propellers, smoke,
shadow); what the near plane does with the camera at 15/4 units; the fog record's
values in a run against the numbers above; a timed flight across one cell to confirm
20 seconds.

**Step 1: the scale option, host code only.** `--world-scale N`: shorten the ship's
step, scale the ship and the camera's distance and aim height, pace the encounter
clock. Fly Pirate Isle's sky and a late save with the Delphinus at N = 2, 3 and 4, with
captures beside retail and Dolphin. Check a landing, a discovery, a sky fish catch, a
random battle and a scripted scene on the map.

**Step 2: what the first step shows is wrong.** Shrink the ship-sized things, scale
the wind, stand down in events, try 3a and 3b, try 4a.

**Step 3**, after the restructure reaches the world map: the clean hooks, set a course,
the far silhouettes, and real clouds tuned to the scale.

## Risks

- **Slower may just feel slow.** The bet is that keeping the near-field speed cues
  (camera, wisps) while the far field slows reads as size and not as sluggishness. Step
  1 exists to test exactly this, and it is cheap to be wrong.
- **Ship-sized things** are a long tail: each fish, ship and effect has its own sizes.
  Left at retail size they look wrong beside a small ship.
- **Close-up islands** show low-polygon shapes and stretched textures. N = 4 without
  7a and 7b may look worse, not better.
- **Scripted scenes on the map** assume retail scale. Standing down hides it, but the
  ship visibly changes size when an event starts unless the ease is well hidden.
- **Encounter pacing** by the off switch has three would-be owners. If it is wrong,
  trips become N times as dangerous.
- **Frame rate.** The 30 frames a second above is from the pacing code and one Mac
  measurement. If the world map steps differently, every time in this document scales
  with it, and none of the conclusions change.

## Questions for Endymion

Answered on 2026-11-15: see [Decisions](#decisions). Still open:

1. How long should the longest trip in the world be: three minutes, five, or more? It
   sets N. The prototype can answer it by feel.
2. How should travel get faster: engine upgrades as progression (4d), cruising height
   (4a), a course the ship flies itself (4b), or none? Not instant travel.

## Sources

- Size, wrap and grid: `fn_800D1630`, `fn_80090598`, `fn_80090A7C`, `fn_80090BE4`,
  `fn_800C8C54`, `fn_800C7F64` and its version rules `lbl_802E0F40`.
- The ship: `fn_800CFDF0`, `fn_800CFBF4`, `fn_800CFAB8`, `fn_800CF988`, `fn_800CF554`,
  `fn_800CF6A8`, `fn_80114B24`, the class records `lbl_802E1154`.
- Camera, fog and range: `fn_800C5940`, `fn_800C56AC`, `fn_800C5530`, `fn_8009A700`,
  `fn_800D2140`, `fn_800C79C4`, `fn_800DD5B4`, `fn_800DCB78`, `fn_80299188`.
- Frame pacing: `fn_801DC420`.
- Objects and counts: the record lists of `a099a.mld` and the 42 first-version cells
  on the disc, by the object names in `lbl_802E2888`; sizes from the models' bounding
  spheres, which ignores rotation and is rough.
- Encounters, discoveries, map screen: [random encounters](../game/random-encounters.md),
  [the world map](../game/world-map.md), `fn_8016DBAC`, `fn_8016E1D8`.
- The planner and flying times in the port: [autopilot](../autopilot.md),
  `src/devtools/skynav.c`.
