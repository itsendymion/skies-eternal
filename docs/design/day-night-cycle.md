# Day and night on the world map (design)

Status: **prototype approved** (Endymion, 2026-11-15, the day he asked for a look at a
day-night cycle in the overworld). Optional, off by default. Step 0, the test in Dolphin,
is done and the reading below held ([Step 0 results](#step-0-results), at the end). Step 1,
the cycle behind `--day-night`, is built ([Step 1 results](#step-1-results)).

Nothing here changes game code. This is the investigation, a design, and a prototype
scope. How the world map draws its sky today is written up, with the fun parts, in
[docs/game/world-map.md](../game/world-map.md#the-sky-is-seven-skies-blended); this file
repeats only what the design leans on.

## The short version

- **The world map's sky is arithmetic, not a picture.** One object recolours the sky
  dome every frame from seven regional colours, and hands the same colour to the fog.
  Three cloud layers and the scene's light are blended from tables of the same shape.
  Everything a time of day would change is already a number in a small table.
- **The game already has a night and a sunset, as places.** One of the seven regions has
  a nearly black sky and dim grey light; another has an orange sky, orange light and
  blue shadows. The title screen cycles day, sunset, night and dawn through four light
  presets. Both give tested starting values for the cycle's looks.
- **The game keeps no time of day.** The only clock is play time. As far as I read,
  a story scene is night because its map's own light data and scripts make it so.
- **So a cycle is one more multiplier on tables the game already blends.** A first
  prototype can do it without editing a single game function, by rewriting the loaded
  tables each frame from untouched copies. The islands are lit models, so they follow
  the light on their own.
- **Step 0 confirmed it in Dolphin.** Writing night and dusk values into those tables
  changed the sky, fog, clouds and light on the next frame, the islands and the ship
  followed, and the game never wrote the tables back. Two things ignore them: the storm
  walls and one strip of mist.
- **The unknowns left are about looks:** how dark a night can be before the sky stops
  being readable, and what to do about towns and battles, which are all built for one
  fixed time.

## How the world map makes its sky today

The world map is map 99, and its map file lists the objects that make its sky
(`a099a.mld` on the disc; read on the Mac, 2026-11-15). The names are the game's own,
from the route object table `lbl_802E2888`:

| Object | Count | Handler | What it does |
| --- | --- | --- | --- |
| `fldColorsky` | 1 | `fn_8009A700` | Recolours the sky dome every frame and sets the fog colour. |
| `fldCloud2` | 3 | `fn_800998F4` | A flat cloud layer that follows the ship, at heights +150, -150 and -250, tinted by region and scrolled by the ship's movement. |
| `fldLightch` | 1 | `fn_800F0A18` | Blends the scene's ambient tint and its main light by region. |
| `fldFogch` | 1 | `fn_800D5348` | Blends a fog colour and range by region. It retires itself on the world map (`fn_800C8D90`), where `fldColorsky` owns the fog. |
| `fldMoon2` | 6 | `fn_8010A834` | A moon that rises and fades in as the ship nears its point. |
| `fldRain` | 2 | `fn_8011A2D4` | A zone that darkens the screen and flashes lightning. |
| `fldSfilter` | 8 or 9 | `fn_80169608` | A gradient strip along a screen edge that turns with the camera. Step 0 saw two of them: the mist near the upper and lower cloud layers. The others were not seen. |
| `fldFlycloud` | 4 | `fn_800D4984` | Trail particles spawned as the ship moves: cloud wisps, going by the name. |

The storms, sky fish and discoveries of [world-map.md](../game/world-map.md) come from
other files of the map. There is no sun object.

### The sky dome and the fog (`fldColorsky`)

The dome is one model, scaled 6 and centred on the ship, whose vertices carry a
position, a normal and a colour. Every frame `fn_8009A700` writes those colours:

1. For five points round the ship it weighs seven **sample points** by distance
   (`fn_80090598`: one million over the squared distance, the short way round the
   16,800 by 14,400 wrap). On the world map the weights are raised to the fourth power,
   so regions keep fairly crisp borders. Each sample point has a sky colour.
2. Altitude bends the result. Between -150 and +150 (the ship's normal band) the colour
   is used as is. Below -150 it is scaled by `0.008 × height + 2`, which reaches black
   at -250. Above +150 it blends toward one fixed **base colour**, a deep blue, by
   0.003 per unit.
3. The five colours are averaged, leaning slightly toward the direction the camera
   faces (a factor of `1 ± 0.17`). The average becomes **the fog colour**
   (`fn_800D2C74`) and the colour of the whole dome, and the fog's two range values are
   set to -420 and -1280 (`fn_801006E0`).
4. Each dome vertex gets that colour, with every channel kept at 30 or above. That
   floor does not show on screen: in Dolphin a night sky read red 22, and 1, 3, 7 at
   height -240. Presumably the dome is far enough away to be nearly all fog, and the fog
   colour has no floor.

The fog itself is applied by `fn_800D2140` from the fog record (`lbl_80305BE8`): an
exponential-squared fog on the world map (GX mode 5), in the colour from step 3.

So the sky colour, the horizon haze and the lower sky's darkness are all one small
computation from 24 numbers: seven sample colours and one base colour.

### The cloud layers (`fldCloud2`)

Each of the three layers has its own seven samples (a point, then alpha, red, green
and blue as floats).
`fn_800998F4` blends them at the ship's position into the layer's vertex colours and
scrolls its texture by the ship's movement. A trace on the real clouds branch saw the
same three layers as the frame's flat sky models, 100 and 300 units apart
(`docs/game/skies.md` on `claude/project-thread-mknp2g`).

### The light (`fldLightch`)

A scene's light is twelve 40-byte records (`lbl_8030E830`; reset by `fn_801DA1C0`,
applied by `fn_801D9D2C`). The ones that matter here:

| Record | Holds | Goes to |
| --- | --- | --- |
| 2 (and its copy, 7) | a tint, RGB | the global light tint that scales every model's ambient colour (`fn_802871D8`) |
| 3 (and 8) | a direction and a colour | hardware light 0, the one directional light most models are lit by (`fn_8028708C`, `fn_80287124`) |
| 0 and 1 | a direction, a diffuse gain, an ambient gain, a colour | the two lighting banks the title screen and battles use (`fn_802A210C`, `fn_802A75C8` and their siblings) |
| 4 to 6 (and 9 to 11) | position, range, colour | point lights |

On the world map `fn_800F0A18` rewrites records 2 and 3 every frame from seven samples
of nine numbers each: the tint, the light's colour and the light's direction, weighed
by plain inverse-square distance. Scripts write the same records (`fn_80200CE4`,
`fn_80200DF4`) and can run them along keyframed tracks (`fn_802001F8`).

### The land is lit

Every vertex of the world map's 42 terrain cells (`fiel00a.mld` to `fiel56a.mld`) carries
a normal: 77,773 vertices in format `0x29` and 21,620 in `0x2A` (counted from the disc
files, 2026-11-15). Those are the formats the engine lights with light 0 over the
ambient colour ([lighting.md](../game/lighting.md)). So the islands are not painted
with fixed light: they take whatever records 2 and 3 say. The ship's own model was not
checked; a character-like model with normals would behave the same way.

### The seven skies

The sample points of `fldColorsky` and `fldLightch`, read from the map file. The place
names are my guesses from the positions and the look; the numbers are the game's.

| Near | Sky colour | Light | Reads as |
| --- | --- | --- | --- |
| (1200, 600), the Mid Ocean, where the game starts | 120, 170, 200 | white, tint about 0.5 | a clear day |
| (600, 5400), with a `fldRain` lightning zone beside it: presumably Valua | 12, 8, 4 | grey at 0.6, tint about 0.36 | night under a storm |
| (-1500, -1800): presumably Nasr, under the Red Moon | 130, 60, 30 | orange (1.0, 0.7, 0.3) from low in the sky, tint (0.24, 0.26, 0.40) | a permanent sunset |
| four more | blues and a blue-grey, and one dark slate | white to pale blue | days, and one gloom |

The base colour of the upper sky is 15, 40, 110.

### Story versions

The world map has 16 versions on the disc (`a099a` to `a099q`, no `n`), swapped as the
story moves. Thirteen share one sky table. The last three (`o`, `p`, `q`) change it:
the Mid Ocean's sky goes from 120, 170, 200 to a grey 70, 72, 75, and the dark region
gets darker, with the light table changed to match. The story does change the sky, by
loading another version of the map.

## Night and dusk the game already has

- **The title screen's cycle.** `fn_80229BEC` steps through four presets with holds of
  780, 240, 780 and 270 frames (day, sunset, night, dawn), tweening over 200 frames.
  Each preset (`lbl_802F915C`) is five numbers that `fn_802297C4` hands to one lighting
  bank: an ambient gain, a light colour and a diffuse gain. The sky behind the logo is
  drawn as models that fade from one phase to the next; they belong to the title screen
  and don't fit the world map's dome (and which model is which was not checked). The
  presets do fit:

  | Phase | Light colour | Diffuse gain | Ambient gain |
  | --- | --- | --- | --- |
  | Day | 1.0, 1.0, 1.0 | 1.0 | 1.0 |
  | Sunset | 0.9, 0.5, 0.3 | 1.0 | 1.0 |
  | Night | 0.7, 0.6, 1.0 | 0.57 | 0.6 |
  | Dawn | 1.0, 0.8, 0.7 | 0.8 | 0.8 |

- **The regions above.** Nasr's values are a sunset authored for the world map itself,
  and Valua's are how dark the artists were willing to make it.
- **Story scenes.** Night scenes are separate maps or map versions with their own light
  data, plus script commands that set or animate the light and fog records. At least
  fifteen maps also carry `eff_motLight` objects (`fn_800C0ACC`) that animate a light. I
  did not go through which maps are night.
- **No clock.** I found no time-of-day variable in the decomp's notes or the code read
  here. The only running clock is play time: `lbl_803474A0`, in seconds, advanced by a
  one-second alarm (`fn_80228948`) while the game is in the field or on the world map
  and the field menu is shut, saved and restored with the game (`fn_801A038C`,
  `fn_801A4354`).

## What expects a fixed time

| What | Why it matters | In this design |
| --- | --- | --- |
| Towns, dungeons and their skies | Each is built for one time of day. Sail in at midnight and the town is still in daylight. | Left alone. The cycle is the world map's. See the questions at the end. |
| Battles started from the world map | Deck battles and ship battles have their own stages and light. Whether their sky follows the world map's region is not known yet. | Check in the prototype; tint the battle's light if the jump is jarring. |
| The endgame's grey sky | The last three versions of the map are darker on purpose. | The cycle multiplies whatever table is loaded, so the mood survives: a grey day, a darker night. |
| Valua's dark, Nasr's red | The sky's colour tells the player which moon they are under. | Multiplying keeps each region's hue. Night squeezes the differences, so night is short and never fully dark. |
| Scripted scenes on the world map (discoveries, the lookout's ship sightings) | A scene staged for daylight could play at night. | The clock stops while a script holds the ship, and the look at that moment stays. Scenes are still lit, only tinted. |
| The lower and upper sky | The game darkens the sky itself below -150 and shifts it above +150. | Untouched: that step runs after the tables. |
| Lightning zones | `fldRain` lays a dark quad over the screen. Night under it could go black. | The night look is brighter inside a rain zone's radius. |
| Replays, Dolphin comparisons | Frames must match with the option off. | Off means no code runs and no table is touched. On, the cycle uses no game random numbers. |

## Design

### Turning it on

One option, `--day-night`, and a line in the cheats menu so it can be switched while
sailing. A second line holds the time at dawn, day, dusk or night, for players who want
a permanent sunset and for tests that need the same frame twice. With the option off
nothing runs, so every frame is the retail one.

### The clock

Time of day comes from play time, not from a new counter:

    time of day = ((play seconds + offset) mod day length) / day length

- **Nothing new to save.** Play time is already in the save file, so the hour survives
  a save and a reload, and every existing save works.
- **Time passes in towns and dungeons.** Coming back out to a different sky is the
  point of a cycle. A clock that only ran while sailing would barely move in a normal
  session, where most of the time is spent on foot.
- **A new game starts in the morning.** The offset puts play time zero just after dawn.
- Play time ticks once a second, so the feature counts frames between ticks to move
  the sky smoothly.

The alternative is a sailing-only clock kept beside the save. It makes "towns are
frozen moments" consistent, at the cost of a side file and a cycle the player seldom
sees turn. I recommend play time.

### Length

A day of **24 minutes**: 2 of dawn, 13 of day, 2 of dusk, 7 of night. A sailing leg is
short next to that, so a leg usually sits in one phase and a play session sees them
all. Night is shorter than day because it costs visibility. `--day-night=12` and
`--day-night=48` (minutes) for a faster or slower sky, and the four lengths are
tunables.

### The four looks

Each phase is a set of multipliers on what the game already blends. Between phases the
values ease from one set to the next across the whole dawn or dusk, the way the title
screen tweens its presets. Starting values, to be tuned by eye on the Mac:

| Phase | Sky, fog and cloud colour | Ambient tint | Light 0 colour | Light 0 direction |
| --- | --- | --- | --- | --- |
| Day | × 1 | × 1 | × 1 | as authored |
| Dusk | × (1.0, 0.62, 0.42) | × 1.0 | × (0.9, 0.5, 0.3) | lowered toward the western horizon |
| Night | × (0.20, 0.24, 0.42) | × 0.6 × (0.7, 0.6, 1.0) | × 0.57 × (0.7, 0.6, 1.0) | from high up (later: from the nearest moon) |
| Dawn | × (0.85, 0.70, 0.66) | × 0.8 × (1.0, 0.8, 0.7) | × 0.8 × (1.0, 0.8, 0.7) | low, from the east |

The light columns are the title screen's presets. The sky column has no retail source
(the title's skies are models, not numbers), so it is a first guess, checked against how
the game itself colours Nasr and Valua.

Step 0 tried the night and dusk rows as written. Dusk reads well. Night is too dark:
a far island came out at 21, 32, 62 against haze of 22, 37, 77, and with the sky's
multiplier the upper clouds vanish into the sky. Nothing in the game stops the sky going
black either. So step 1 starts night brighter, about × (0.30, 0.36, 0.55), gives the
cloud layers their own lighter multiplier, about × (0.42, 0.48, 0.66), and keeps a floor
of its own under both.

### How it is applied

**Rewrite the tables, let the game do the rest.** Once a frame, before the field's
tasks run, the feature finds the loaded option lists of `fldColorsky`, the three
`fldCloud2` layers and `fldLightch` (through each object's record, actor `+0x1C8`, then
`+0x10`), and writes them as the untouched copy times the current look:

- the seven sky colours and the base colour (24 numbers);
- each cloud layer's seven colours;
- the seven tints, light colours and light directions.

The game then does what it always does. The dome and the fog take the new sky colour,
the altitude rules still apply, the cloud layers tint themselves, and the islands (and
the ship, if it is lit as expected) are relit by the new tint and light. It is the edit
the game's artists would have made, seven regions at a time, which is also why it should
compose with whatever version of the map the story has loaded.

The field is rebuilt after every battle and map change, so the feature takes a fresh
copy whenever it finds a list it hasn't seen.

Two other ways were considered:

| Approach | For | Against |
| --- | --- | --- |
| A colour grade over the finished 3D frame (a pass like bloom's) | No knowledge of the game needed; catches everything | Flat: it dims the moons, lightning and glows along with the rest, can't move the light, and has to be ordered against bloom, god rays and real clouds |
| Hooks inside the three functions | The cleanest end state | Edits game code that is mid-restructure |

The table rewrite is the prototype, as a feature under `src/features/`. Its walk
through actor offsets is the kind of direct wire the architecture plan wants gone, so
when `game/field` is consolidated (decision 0021) it becomes one accessor in the
game-state interface ("the world map's sky tables"), which is also a natural thing for
a mod to edit. The colour grade stays in reserve for whatever the tables can't reach.

### What the tables don't reach

From step 0 in Dolphin:

- **The storm walls** (`fldStorm1`) are lit by their own two white lights
  ([world-map.md](../game/world-map.md)), and they do glow at night: 151, 155, 167 close
  up against a sky of 22, 37, 78. They need their own handling: their lights' colour,
  or the colour grade. (Step 2 tints their vertex colour.)
- **The lower mist strip** (`fldSfilter` kind 101) is fixed white, so at the bottom of
  the ship's band at night the lower third of the screen stays white. Its colour is in
  its own option list (step 2 gives it a colour the feature sets). The upper strip (kind 100) already takes the +150 cloud layer's
  blended colour (`lbl_80346C34`), so it follows the cloud table, except while the
  camera is inside that layer's band (step 1, follow-up checks).
- **Small pebbles in the rock fields** take the light's direction but not its colour or
  tint, so they stay bright beside big rocks that go dark. (Step 3: they are the
  fldAsterWall objects, drawn with a fixed ambient of 1.0; a hook now tints it.)
- **The moons** (`fldMoon2`) ignore the light and stand out more at night. Welcome.
- **Sky fish, another ship, the ship's wake and big rocks** all follow the light.
- **Not seen yet:** the `fldFlycloud` wisps, the `fldRain` zones, the other
  `fldSfilter` strips and discoveries' landmarks.

### Sun, moons and stars

- **The sun's path.** There is no sun object, only light 0's direction, which the game
  blends by region. The cycle turns that direction: authored at midday, low in the east
  at dawn, low in the west at dusk. The god rays' sun already sits at light 0's heading,
  so it would rise and set with it.
- **Moonlight.** At night, light 0 becomes moonlight. A step further, and very Skies:
  take its colour and direction from the nearest of the six moons, whose points are in
  the map file, so the night is faintly red near one moon and green near another.
- **Stars.** New drawing, since the game has none on the world map: points on the dome
  that fade in as the sky darkens, strongest in the upper sky. Not in the first
  prototype.

### Encounters, ships and NPCs

None. The cycle is looks only: encounter rates, enemy lists, the other ships on the map
and the fish are untouched, so balance and recorded sessions are unaffected. Random
battles on the world map keep their own rules
([random-encounters.md](../game/random-encounters.md)).

Ideas for later, each behind its own switch and none proposed now: different encounter
weights at night, discoveries that only show at night, an inn stay that sets the clock
to morning, time of day exposed to mods through the game-state interface.

## The graphics add-ons

| Add-on | Where it is | With the cycle |
| --- | --- | --- |
| Bloom (`--bloom`) | on main | Works on the finished frame, and its threshold rises with the surroundings' brightness, so at night the moons and any glow stand out more. That is the wanted effect. To check: a bright, saturated dusk sky may pass the threshold, as the blue sky nearly did; the fix is the same distance fade and adapt terms. |
| God rays (`--god-rays`) | on main (2026-11-24) | Its sun sits at a fixed height (about 14 degrees) at light 0's heading. With the cycle the height and colour come from the clock: long warm shafts at dawn and dusk, short ones at midday, none once the sun is down. Its sky mask already reads dark sky as cloud, so night switches the rays off by itself; dusk will need its exposure raised. It latches world up when the scene's lights change, and the cycle changes them every frame, so that latch needs a look. |
| Real clouds (`--real-clouds`) | on main (2026-11-24; it draws before the stars) | It measures the sky's colour from the frame and lights the clouds from the god rays' sun, so recoloured tables flow through for free. Two gaps: its sun colour is light 0's colour normalised to full strength and mixed with gold, so night clouds would still be sunlit, and it paints its own gradient over open sky, so stars have to be drawn by it or before it. |
| Cel shading (`--cel-shade`) | on main | Bands follow light 0, so band edges drift slowly as the sun moves. Fine. |
| Bump mapping (`--bump-map`) | on main | Uses its own fixed light. Scale its shading by the light's strength so relief doesn't pop at night. |

Because the cycle changes the game's inputs and is not a pass, there is nothing to
order against these: clouds, rays, bloom and ink keep their order.

## Prototype scope

Each step needs the Mac.

**Step 0: prove the reading in Dolphin, with no port code (done, 2026-11-15).** With
the dolphin-ai build and `tools/oracle`, find the loaded tables in Dolphin's memory and
write night and dusk values into them. It confirmed that the tables drive what the code
says they drive, showed what does not follow, and left Dolphin frames of the target
looks and a save state for step 1's comparison. See
[Step 0 results](#step-0-results).

**Step 1: the cycle (done, 2026-11-15; [Step 1 results](#step-1-results)).** A new feature folder (`src/features/worldmap/`) and one flag:
the clock from play time, the four looks, the table rewrite for the five objects,
`SKIES_DAY_NIGHT="name=value,..."` for the tunables and a hold. No edits under
`src/game` or `src/engine`. Captures of dawn, day, dusk and night in the Mid Ocean,
near Valua and near Nasr, at the three altitudes. Checks:

- off: frames byte for byte main's;
- on: the game's random-number trace equals a run with it off (the replay suite,
  [regress.md](../regress.md)), which also covers `fn_801DA0AC`, which derives a value
  from the light record and schedules a callback when it changes;
- the port's frame with a held look matches Dolphin's frame from step 0 with the same
  numbers written.

**Step 2: what step 0 found.** The storm walls, the lower mist strip and the pebbles;
the sun's path; moonlight from the nearest moon; Valua, Nasr and the rain zones at
night; a look at battles started at night.

**Step 3, when the branches land.** The god rays' sun height and colour and the real
clouds' sun strength from the clock; stars; the cheats-menu lines.

**Not in the prototype:** towns and dungeons, anything that changes gameplay, a
settings screen.

This is a flag-gated add-on that edits no game code, the kind the architecture plan
says can land at any time. It does read actor fields by offset, so it should move
behind the game-state interface when its modules are consolidated.

## Risks

1. **Something visible ignores the tables.** Step 0 found three things: the storm
   walls, the lower mist strip and the rock fields' pebbles. Each has its own input to
   scale; the colour grade is the fallback.
2. **Night hides the game.** Barrier walls, discoveries and far islands must stay
   readable. Night is short, has a floor, and can be held off.
3. **Dusk in a region that is already a sunset** may clip to plain orange. The looks
   may need to ease off where the region is already warm or already dark.
4. **The jump at a town's door, or into a battle.** Unavoidable while only the world
   map has a clock; how much it grates is something to see, not to argue.
5. **Play time's tick comes from an alarm**, not from frames, so under `--fast` the
   hour moves differently against the frame count. Looks only, and a held time gives
   repeatable captures.

## Questions for Endymion

1. **The clock.** Play time, so time passes in towns too (recommended), or a clock that
   runs only while sailing?
2. **Length.** 24 minutes with a short night (recommended), or longer, slower days?
3. **Towns.** Leave them at their fixed time (recommended for now), or look at tinting
   the open-air ones later?
4. **Timing.** Prototype now, since it edits no game code, or queue it with widescreen,
   120 fps and lip sync after the restructure?

## Sources

Read from the code, in the port's copies under `src/` (names as in the decomp), and
from the decompiled source:

- Sky and fog: `fn_8009A700`, `fn_80099F28`, `fn_800998F4`, `fn_80090598`,
  `fn_800C8D90`, `fn_800D2140`, `fn_800D2C74`, `fn_800D2C60`, `fn_800D2E60`,
  `fn_800D5348`, and the fog lesson in [lessons-learned.md](../lessons-learned.md).
- Light: `fn_800F0A18`, `fn_801D9D2C`, `fn_801DA1C0`, `fn_801DA0AC`, `fn_801D995C`,
  `fn_801D9864`, `fn_802A7D74`, `fn_802A70B0`, `fn_802A75C8`, `fn_802A75B0`,
  `fn_802A7598`, and [lighting.md](../game/lighting.md).
- Title cycle: `fn_80229BEC`, `fn_802297C4`, [title-logo.md](../title-logo.md).
- Other world map objects: `fn_8010A834`, `fn_8011A2D4`, `fn_80169608`, `fn_800D4984`,
  `fn_800DCB78`.
- Play time: `fn_80228948`, `fn_80228928`, `fn_801A038C`, `fn_801A4354`.
- Add-ons: [bloom.md](../bloom.md); `god_rays.cpp`, `real_clouds.cpp`,
  `docs/real-clouds.md` and `docs/game/skies.md` on their branches (under
  `src/platform/` there, from before the host code was split).

Read from the disc on the Mac (the decomp checkout's extracted files, 2026-11-15), with
throwaway scripts that were not committed: the object names (`main.dol`, the table at
`lbl_802E2888`: 16-byte name, then handler), the title presets (`lbl_802F915C`), the
world map's objects and their option lists (`a099a.mld` to `a099q.mld`, AKLZ
compressed; an object record is 0x68 bytes: index, id, seven offsets, a 32-byte name,
position, rotation, scale, and the third offset is the option list), and the terrain
cells' vertex formats (`fiel*a.mld`).

The doc comments above `fn_8009A700`, `fn_80099F28` and `fn_800998F4` still say their
scene is not recorded. They should take the object names (`fldColorsky`, `fldColorsky2`,
`fldCloud2`) when `game/field` is consolidated; this change leaves `src/` alone, and
[docs/functions/README.md](../functions/README.md) has the names meanwhile.

Seen in a run: what [Step 0 results](#step-0-results) lists, in Dolphin, in the Mid
Ocean on the first version of the map. The three cloud layers and the dome's scale also
match a trace made for the real clouds prototype. The rest is a reading of the code and
the disc's data: the other regions, the late-story versions, the title presets' use, and
all of the design.

## Step 0 results

Dolphin (the dolphin-ai build through `tools/oracle`), 2026-11-15. Card `card-start4`,
file 1 "Mid Ocean", the ship at (3227, -3, 1127) on map 0x63, encounters held off.
Every capture starts from one save state and is frame-stepped, so frames compare pixel
for pixel: two baselines differed by 0.

**The tables are where the code says.** The chain actor `+0x1C8`, then `+0x10`, leads to
the option list for all five objects. The first word of a list is its length in words
(77 for `fldLightch`: seven records of eleven floats). `fldColorsky`'s colours are at
`+0x2C`, the base colour at `+0x80`, then 600, then the points. The loaded floats are
not exact (600.00012, 0.51999), so search for them with a tolerance.

**They drive what the design says.** Mean colours of a patch, baseline and after each
write (the multipliers are the night and dusk rows of [The four looks](#the-four-looks)):

| | Sky | Far haze | Upper clouds | Cloud floor | Island rock | Ship hull |
| --- | --- | --- | --- | --- | --- | --- |
| Baseline | 120, 161, 188 | 119, 159, 184 | 178, 198, 211 | 121, 138, 151 | 99, 116, 122 | 63, 42, 32 |
| Night: sky colours only | 22, 37, 78 | 23, 37, 77 | 163, 179, 194 | 84, 91, 110 | 52, 57, 70 | 63, 42, 32 |
| Night: plus the cloud layers | 22, 37, 78 | 23, 37, 77 | 23, 37, 75 | 22, 31, 61 | 52, 57, 70 | 63, 42, 32 |
| Night: plus the light | 22, 37, 78 | 22, 37, 77 | 23, 37, 75 | 22, 31, 61 | 35, 40, 62 | 24, 14, 18 |
| Dusk: all three | 120, 99, 78 | 118, 98, 77 | 178, 115, 76 | 121, 85, 61 | 90, 78, 64 | 53, 32, 25 |

- The sky colours move the dome and the fog and nothing else. Distant islands darken
  with them only because they are seen through the fog.
- The cloud tables move only the cloud layers.
- The light table darkens the islands, the ship and its wake, big rocks, another ship
  and sky fish, with the blue cast asked for.
- The light's direction moves the shading: three directions changed 20,000 to 36,000
  pixels, all on islands and the ship.
- A write shows on the next game frame.
- **The game never writes the lists back.** The bytes were unchanged after 120 frames
  and after sailing, turning, climbing, diving and moving the ship 2,200 units.
  Restoring the original bytes gave a frame identical to the baseline.
- **The altitude rules still apply to written values.** With the ship's height written
  (this save's ship can't pass ±150), night fog of 23, 38, 79 became 9, 15, 31 at -200,
  1, 2, 5 at -240 and 17, 30, 68 at +250, each as the rule gives.
- The HUD did not change by a pixel.

What did not follow is under [What the tables don't reach](#what-the-tables-dont-reach).
Not covered: Valua and Nasr, the rain zones, the late-story versions of the map, and
battles started at night.

The captures, ten labelled contact sheets, the original bytes, a `results.md` and the
Dolphin save state (`wm0.sav`) are on the Mac under
`~/projects/skies-eternal/build/day-night-step0/` (ignored by git).

## Step 1 results

The Mac, 2026-11-15. `--day-night` is on main: `src/features/worldmap/day_night.c`,
called once a frame from the VI frame boundary (`src/host/vi.c`), with no edit under
`src/game`, `src/engine` or `src/musyx`.

    tools/run/play.sh --save-anywhere --day-night
    SKIES_DAY_NIGHT=hold=dusk tools/run/play.sh --save-anywhere --day-night

### What was built

- **Finding the lists.** Each frame the feature walks the scheduler's task list
  (`lbl_80311A78`) for tasks whose callback is `fn_8009A700` (fldColorsky),
  `fn_800998F4` (fldCloud2), `fn_800F0A18` (fldLightch) or `fn_80169608` (fldSfilter).
  The task's slot 0 (host +0x28) is the actor, which keeps retail's layout, so the chain
  is the one step 0 used: actor +0x1C8 is the route record's guest address, record
  +0x10 the list's. A list is used only if its first word is the length step 0 read
  (0x31, 0x34, 77) or, for a strip, its kind is 101. In the Mid Ocean save the five
  lists and the lower strip's were found on the first world-map frame.
- **The rewrite.** A list not seen before is copied; each frame the feature writes the
  copy times the current look, before the next frame's tasks run. A list found again
  holding exactly what the feature last wrote (the map's data kept across a battle)
  keeps its first copy, so the look never compounds. Off the world map
  (`fn_800C8D90` is 0) the lists still loaded get their untouched values back. Day
  writes the untouched values, bit for bit.
- **The clock.** Play time (`lbl_803474A0`) plus the frames since its last tick, as the
  design says. The world map presents 30 frames a second, so play time ticks every 30
  presented frames there; the feature measures the gap between ticks rather than
  assuming 60. While play time stops (the field menu) the sky stops too. Play time 0 is
  the end of dawn, so a new game starts in the morning.
- **The day.** 24 minutes: dawn 2, day 13, dusk 2, night 7. Dawn and dusk are the
  transitions: across dawn the look eases (smoothstep) from night to the dawn look at
  its middle and on to day; across dusk from day to the dusk look and on to night.
  `--day-night=12` sets the length in minutes.
- **The lower mist strip**, a step 2 item, turned out cheap: its colour is fixed white in
  `fn_80169608`, but its target alpha is in its option list (+0x20) and is read every
  frame, so the strip thins at dusk and night instead of glowing. The kind-100 strip
  already follows the +150 cloud layer.
- **Tunables**, in `SKIES_DAY_NIGHT` as `name=value,...`: `hold=dawn|day|dusk|night`,
  `time=<minutes into the day, 0 at the start of dawn>`, `length=`, `start=<minutes or a
  phase>` (time of day at play time 0), `dawn=`, `day=`, `dusk=`, `night=` (relative
  lengths), `sky.<phase>=r:g:b`, `cloud.<phase>=`, `tint.<phase>=`, `light.<phase>=`,
  `dir.<phase>=x:y:z:w`, `mist.<phase>=a`, `floor.sky=r:g:b`, `floor.cloud=`,
  `warm=<0 to 1>`, `rain=<0 to 1>` and `rain.ramp=<units>` (the rain zones, below),
  `ceiling=0|1` (the upper strip's colour, below) and `log=1` (the look once a second
  of play time). Every look value below can be changed without a build.

### The looks

Tuned by eye from the captures. Multipliers on the untouched lists:

| Phase | Sky colours and base colour | Cloud colours | Ambient tint | Light 0 colour | Light 0 direction | Lower mist alpha |
| --- | --- | --- | --- | --- | --- | --- |
| Dawn | 1.25, 0.90, 0.85 | 1.20, 0.90, 0.88 | 0.80, 0.64, 0.56 | 0.80, 0.64, 0.56 | (0.8, -0.3, -0.2) | × 0.8 |
| Day | 1 | 1 | 1 | 1 | as authored | × 1 |
| Dusk | 1.45, 0.80, 0.50 | 1.15, 0.70, 0.45 | 1 | 0.9, 0.5, 0.3 | (-0.8, -0.3, 0.2) | × 0.6 |
| Night | 0.30, 0.36, 0.55 | 0.42, 0.48, 0.66 | 0.42, 0.36, 0.60 | 0.399, 0.342, 0.57 | 40% authored + (0, -0.6, 0) | × 0.3 |

- **Dawn and dusk push red above 1.** The design's dawn and dusk rows are all at or
  below 1, and on the Mid Ocean's blue sky (120, 170, 200) they gave a grey dawn and a
  brown dusk: a multiplier no greater than 1 cannot turn blue toward pink or orange.
  The rows above give a lavender dawn with pink clouds and a peach-orange dusk.
- **Night** is the step 0 request: the sky × (0.30, 0.36, 0.55), the clouds lighter at
  × (0.42, 0.48, 0.66) so the upper layer stays visible against the sky, and the title
  screen's night light.
- **Floors.** The feature never takes a sky colour below (18, 24, 40) or a cloud colour
  below (34, 42, 66); a colour authored darker than that (Valua's 12, 8, 4) is left as
  it is. The game's own altitude rule can still darken the sky below that near -250.
- **Warm regions ease off** (design risk 3). With the dusk row as is, Nasr's permanent
  sunset (130, 60, 30) went to plain red. A warm look's multiplier (red above blue) is
  now eased toward 1 on colours that are already warm: by `warm` (0.75) times how warm
  the colour is (0 for blues, 1 for Nasr's orange) times how warm the look is (1 at
  dusk, 0.8 at dawn, 0 at night and day). Nasr at dusk now looks like Nasr; at night it
  goes dark purple-brown.
- **The light's direction** at dawn and dusk is step 0's low direction and its mirror.
  Which of them is east was not checked against the moons or the map; swap them with
  `dir.dawn` and `dir.dusk` if the shading reads wrong.

### What follows the cycle, and what doesn't

Follows: the sky dome, the fog and far haze, the three cloud layers, both mist strips
(the upper one in colour, through the +150 layer; the lower one in alpha, and since
step 2 in colour), the storm walls (step 2), the islands, the ship and its wake, other
ships, sky fish and the big rocks.

Doesn't:

- **The rock fields' small pebbles**, which take the light's direction but not its
  colour or tint (step 0; what step 2 found is under [Step 2 results](#step-2-results)).
- **The moons** ignore the light and stand out at night, as wanted.

(The storm walls and the lower strip's colour were here until step 2: each needed a
hook in game or engine code.)

Not looked at yet (at first; the follow-up checks below took the rain and battles):
the late-story versions of the map, the routes other than 99 that `fn_800C8D90` accepts, the sun's path
(only the direction pulls above), moonlight from the nearest moon, and stars.

### The checks

1. **Off: the same frames as main.** The Mid Ocean run's four captures were byte-identical
   to main's build (64aae896), and the replay suite recorded on both passed
   (`regress.py compare dn-main dn-off`: every RNG trace and card file identical, every
   capture identical except the three frames the suite already knows as GPU noise:
   opening 21500, s35-sail 16500 and 18000).
2. **On: the game's state unchanged.** The replay suite recorded with the flag on twice, with a
   4-minute day (`--extra-args=--day-night=4`, so every phase passed during the
   sessions) and with night held, and compared with main's record by `compare
   --state-only`: every RNG trace, every card file and every battle and ship-battle
   frame identical in all four sessions, in both. Only the captures on the world map
   differ (opening 34600, s35 900, s35-sail 900); every other capture is identical
   (apart from the known noise frames). The suite reaches the world map after battles
   and map changes: the lists were found again each time at the same addresses, with
   the game's fresh data in them (copied again, never compounded).
3. **Port against Dolphin.** The port, from the same card and save, reaches the same
   spot and view as step 0's `wm0.sav`. Holding exactly the numbers step 0 wrote (night
   sky only; plus clouds; plus light; dusk with the low direction; `warm=0`, no floors
   and the mist untouched, so nothing of step 1's own was added), every patch of step
   0's view 1 changed in the port as in Dolphin to within 2 levels a channel, and 5 on
   the ship's sails, whose baseline already differs between the port and Dolphin (68,
   71, 75 against 70, 77, 87). For example the sky went 121, 162, 188 to 23, 38, 79 in
   the port and 120, 161, 188 to 22, 37, 78 in Dolphin; the island rock to 35, 40, 63
   and 35, 40, 62 with the light.

Captures (git-ignored), in `~/projects/skies-eternal/build/day-night-step1/`:
`sheet_mid.jpg`, `sheet_valua.jpg` and `sheet_nasr.jpg` (each look held, at +140, 0
and -140, beside the flag off), `sheet_check3_dolphin_vs_port.jpg` and
`sheet_cycle_2min_day.jpg` (a 2-minute day, a frame every 400). The ship was placed by
a debug cheat on the player pointer (`work/places.cheat`; lessons-learned, "Place the
ship"). The Valua stop is the approach at (1500, 4200): Valua's own sample point is
storm dark at every height and in every look.

### Follow-up checks (2026-11-15)

Three short checks of the prototype as built, on the release build of 8b2b7bf.

- **Night inside a rain zone.** The ship held at (-800, 60, 5600), inside a099a's rain
  zone there, with night held. The rain's dark quad goes on top of the night, so the
  screen is very dark (a mean level of 27 against 33 with the flag off between
  flashes) and the ship is barely visible. The flashes fall on the same frames as with
  the flag off (the same RNG) and read well against the night. The quad's colour
  (0x202020) and the flash's (white) are constants in `fldRain` (`fn_8011A2D4`), not
  table values, so the feature cannot soften them through the lists. A lighter night
  inside a zone could be done from the feature by reading the rain list's centre and
  radius; not built.
- **A random battle at night.** Sailing from card-start4 with encounters on, once with
  the flag off and once with night held: the same encounter on the same frame. The cut
  into the battle shows the night sky on every frame until black. The battle and its
  results screen are identical with and without the flag (the battle keeps its own
  light). Back on the world map, the night look is there from the first visible frame
  of the fade-in: no frame of the day sky, and the lists were found again and copied
  fresh. One flaw: the ship comes back at the +150 ceiling, and there the upper mist
  strip (`fldSfilter` kind 100) stays the game's default grey, 0xC4C8CD, with or without
  the flag, because `fldCloud2` (`fn_800998F4`) sets that colour only in its first state
  and doesn't update it while the camera is inside the layer's band. At night that is a
  bright band until the ship leaves the ceiling. The cheap fix is for the feature to
  write the colour (`lbl_80346C34`) itself; not done.
- **A late-story world map (a099o, p or q).** Skipped: none of Endymion's saves is that
  late, and setting the route letter by cheat (`0x80311AC8`) did not load another
  version (the sky stayed blue). It waits for a save from the late story.

Sheets (git-ignored), in the same folder: `sheet_check_a_rain_zone_night.jpg` and
`sheet_check_b_battle_at_night.jpg` (each the flag off beside night held).

### Two fixes from the follow-up checks (2026-11-15)

Both in the feature, only with `--day-night` on; no game or engine code changed.

- **The upper strip at the ceiling.** The feature now writes `lbl_80346C34` itself
  every frame on the world map: the same blend `fn_800998F4` makes (the +150 layer's
  seven samples, as the feature last wrote them, weighted by `fn_80090598` at the
  ship's position, the multiply-adds fused as the game's source is built). Where the
  game refreshes it, it writes the same value, so only the frames the game leaves at its
  default grey change. Off the world map the feature puts back the game's own last value.
  `ceiling=0` turns it off. The same holds by day: with the flag on, the strip at the
  ceiling takes the layer's blended colour instead of the default grey there too.
- **Rain zones at night.** Inside a `fldRain` zone the look eases toward the day look:
  by how far the ship is inside the zone's square (centre and half-width from the
  zone's list, the handler's own wrapped distances), over `rain.ramp` units from the
  edge (300 by default; a099a's zone is 1,200 from centre to edge), times how far the
  dark quad has faded in (its alpha against the list's maximum; held through flashes and
  the dips after them), times `rain` (0.8 by default). The rain's state is only read.
  Tuned by eye at the rain stop: 0.6 left the screen at a mean level of 31.0, 0.8 at
  32.2 and 1.0 at 33.4, which is exactly the flag off (the storm is the day look under
  the quad), against 27.2 before the fix. 0.8 keeps a hint of night with the ship easy
  to read.

The same proof as step 1, on main at 8170bea and the feature on it:

1. **Off: the same frames as main.** The Mid Ocean run's four captures and its RNG trace
   were byte-identical to main's build, and `regress.py compare` of the replay suite
   recorded on both passed (every RNG trace, card file and capture the same, apart from
   s35-sail 18000, known GPU noise).
2. **On: the game's state unchanged.** Recorded with a 4-minute day and with night held,
   `compare --state-only` against main passed in all four sessions: every RNG trace, card
   file and battle frame identical; only the world-map captures differ (opening 34600,
   s35 900, s35-sail 900), plus the known noise frames. At the rain stop and through the
   battle the RNG traces match the flag off frame for frame (the rain's flashes and the
   encounter fall on the same frames).

What the sheets show (git-ignored, in `~/projects/skies-eternal/build/day-night-step1/`):

- `sheet_fix1_ceiling_colour.jpg`: back from a battle at night, the flag off, night
  before the fix and night after. Before, the upper strip at the ceiling is the
  default grey with or without the night (a bright band, mean level 166 to 181 while
  the ship sits in the layer's band); after, it is the night's cloud blue from the first
  frame of the fade-in (mean 120 to 145), and lower down, still in the band, a dark
  blue sky where the band was grey (73 against 128).
- `sheet_fix2_rain_zone_night.jpg`: the rain stop, the same three columns. After the
  fix the ship reads as well as with the flag off, with a hint of night: mean 32.2
  steady against 33.4 off and 27.2 before; 28.9 just after a flash against 31.5 off and
  17.5 before (the dip after each flash no longer goes nearly black). The flashes are on
  the same frames in all three.

## Step 2 results

**Endymion's decision (2026-11-15):** the two small game-code hooks go in once their
modules are consolidated, which they now are. Both are a value with retail's default,
declared in `src/game/include/look_hooks.h` and set only by `--day-night` on the world
map; with the flag off nothing sets them and every frame is the retail one.

- **The storm walls.** `skies_lit_model_tint` (white) multiplies the vertex colour's RGB
  in `fn_80231360` (`src/engine/graphics/chunk_draw.c`), which sends the strips of the
  translucent lit models drawn through `fn_80230F6C` (render flag 0x400000), the walls
  among them. A wall's colour is its cloud texture times that vertex colour
  (`fn_80231688`: stage 0 is the texture times a constant 1.0, stage 1 times the
  unlit colour channel, which is the vertex colour), so the tint colours the wall and
  leaves its alpha, the soft edges and the lit fade toward edge-on, alone. Anything else
  drawn through that path takes the tint too; none was seen on the world map. The
  feature sets it to white times the cloud look's multiplier, `wall` of the way (0.7
  by default; 1 for all of it, 0 for none).
- **The lower mist strip.** `skies_lower_mist_colour` (0xFFFFFF) is kind 101's colour in
  `fn_80169608` (`src/game/field/sound_emitters.c`), where retail wrote white. The
  feature sets it to white times the cloud look's multiplier, `lowmist` of the way (1
  by default), so by day it stays white and at dusk and night it takes the clouds'
  colour; the alpha still thins as in step 1. (The -150 layer's blended colour, the
  other choice, would also change the strip by day.)
- Both are put back to white off the world map.

Tuning, with the ship placed by a debug cheat at the Mid Ocean start (3227, 1127),
facing a wall up close (heading 0x2000; 0x6000 shows one edge-on) and at the bottom of the ship's band (-140):

- **Walls at night.** The full cloud multiplier (0.42, 0.48, 0.66) made a close wall
  one flat blue (a mean of 76, 89, 127 with a spread of 7 levels over the top half of
  the screen, against 171, 175, 183 and 23 before): the cloud texture's light and dark
  patches went, and with them the sense of a wall. 0.5 kept them but still read pale
  (123, 132, 156, spread 15). 0.7 reads as a darker storm and keeps the texture: 104,
  115, 144, spread 11.
- **Walls at dusk.** The fog already carries most of dusk's orange; 0.7 gives a warm
  wall (197, 153, 118) that still shows its texture, where 1 is plain orange.
- **The lower strip at -140, night.** The bottom fifth of the screen went from 82, 85,
  97 (the thinned white of step 1) to 56, 61, 81: a blue mist that matches the cloud
  floor instead of a pale wash. At dusk it is the clouds' orange.

The walls have no lightning of their own; what reads as their glow is the texture's
light patches, which 0.7 keeps.

**The pebbles: traced, not hooked.** They are part of the islands' terrain models
(`fiel*a.mld`), not a route object of their own (a099a's objects are fldSfilter,
fldMoon2, fldFlycloud, fldTouch, fldCloud2, fldRain, fldShip, fldEfcontrol, fldFogch,
fldLightch, fldWave and fldColorsky). The lit-model channel set-up (`fn_8029D8B0`) takes
its ambient from the register the light blend sets (`fn_801D995C`), so the tint should
reach them by that path; step 0 measured that it does not (146, 142, 121 with only the
tint and light colour written). So they are drawn by another set-up, which the static
read did not find; finding it needs a trace of their draw while the game runs (which
material selector and channel controls the pebble strips use). Left for later.
(Step 3's trace showed this was wrong: the pebbles are the fldAsterWall route objects,
not terrain. See Step 3 results.)

**The proof**, on the final tree (main at ff4274c9 with these two commits):

1. **Off: the same frames as main.** The Mid Ocean run's four captures and its RNG trace
   were byte-identical to main's build, and `regress.py compare` of the replay suite
   recorded on both passed (every RNG trace, card file and capture the same, apart from
   s35-sail 18000, known GPU noise).
2. **On: the game's state unchanged.** With a 4-minute day and with night held,
   `compare --state-only` against main passed in all four sessions; only the world-map
   captures differ (opening 34600, s35 900, s35-sail 900), plus the known noise frames.
   The five sheet runs (off, night and dusk with and without the hooks) share one RNG
   trace.

**The sheets** (git-ignored, in `~/projects/skies-eternal/build/day-night-step1/`; the
flag off, night before, night after, dusk before, dusk after; "before" is `wall=0,
lowmist=0`):

- `sheet_step2_storm_wall.jpg`: a wall filling the view, top half 187, 194, 199 off;
  at night 171, 175, 183 before (the pale wall step 0 saw) and 104, 115, 144 after, a
  darker blue storm with its texture; at dusk 197, 188, 181 before and 197, 153, 118
  after. Edge-on, 147, 153, 167 before and 92, 104, 135 after at night.
- `sheet_step2_lower_strip.jpg`: at -140, the bottom fifth 177, 175, 174 off; at night
  82, 85, 97 before and 56, 61, 81 after; at dusk 147, 132, 121 before and 147, 104, 69
  after.

**What is left:** the pebbles (above); the sun's path, moonlight and stars (step 3 with
the god rays and real clouds); the late-story versions of the map, untested for want of
a save there.

## Step 3 results

Endymion asked for step 3 on 2026-11-15: the sun's path, moonlight, stars, and a fix for
the pebbles. Each part is behind `--day-night` alone, and each was proven on its own
before it was pushed.

### The pebbles

**What they are.** The small pebbles in the rock fields are the **fldAsterWall** route
objects (`fn_800DC828`, `src/game/field/storm.c`), not part of the islands' terrain as
step 2 had read. Each frame, the draw does four things:

1. saves the light set (`fn_801D9BFC`);
2. sets the first renderer's ambient to a constant 1.0 a channel
   (`fn_801D9CF0(lbl_80349604, ...)`, which is bank ambient byte 0x80);
3. draws its models through `fn_801E66E0` and `fn_801E5DF0`;
4. restores the light set (`fn_801D9B34`).

So the light's direction and colour reach the pebbles, but the scene's ambient tint
never does. At night the tint is most of the look, which is why the pebbles stayed
bright beside the big rocks.

**How it was found.** With the ship placed by a cheat in the Mid Ocean rock field
(1745, 40, 1746):

- **Skip probes.** Skipping `fn_802A49F4` (the direct strip draw) or `fn_80287610` (the
  bank-1 lit walker) removed the pebbles. Skipping `fn_802873BC`, the terrain's path,
  had not removed them in step 0.
- **A per-strip state log.** It showed the pebble strips drawn with bank ambient
  808080 and attribute 0x0A, while the big rocks were drawn with the tinted ambient.
- **Coverage.** `fn_800DC828` was in the rock field's coverage trace. The world-map
  page already knew fldAsterWall as an object "that sits in the same scene" as the storm
  walls, without saying what it draws.

**The hook.** `skies_aster_wall_ambient` (`look_hooks.h`, retail's white 0xFFFFFF)
scales the 1.0 in `fn_800DC828`. At white, the code takes retail's exact call. The
feature sets the hook to the scene tint, `pebbles` of the way (1 by default). Off the
world map, and with the flag off, it stays white.

Other draws that fix the ambient the same way, which the hook leaves alone:

- `fn_800C6E68` and `fn_800C7398` in `map_cells.c` (1.0);
- `fn_800C7230` (it uses the light colour as the ambient);
- `fn_800DCB78`, the storm walls, which step 2's tint already covers.

**Results.** The brightest 5% of the rock field's pixels, which are the pebbles:

| look | before | after |
|---|---|---|
| flag off | 172, 194, 207 | |
| night | 117, 113, 110 | 62, 81, 126 |
| dusk | 206, 159, 110 | 206, 159, 110 |

At night, before the fix, the pebbles were warm grey and brighter than the rocks around
them. After it, they are the same blue as the rocks. Dusk is unchanged, because dusk's
tint is white: its orange is in the light and fog, which already reached the pebbles.
With the flag off, the port matches Dolphin's retail capture of the same view.

The sheet is `sheet_step3_pebbles.jpg`. It shows the port with the flag off, Dolphin
retail, Dolphin with step 0's night lists, the port at night and dusk before and after
the fix, and crops.

**Proof.** With the flag off, `regress.py compare` of the replay suite against main
passed: every RNG trace, card file and capture was the same, apart from the known GPU
noise in s35-sail at frames 16500 and 18000.

### The sun's path

Light 0's direction now follows an arc over the day. Step 1 had a fixed east pull at dawn
and a fixed west pull at dusk, with the regions' own directions in between.

**How it works** (`sun_path_at` in `day_night.c`):
- The sun rises at the middle of dawn and sets at the middle of dusk.
- Along the arc, it is low in the dawn look's quarter (light travelling +x), high and a
  little to one side at noon, and low in the dusk look's quarter at sunset.
- The arc's direction is blended with each region's own direction. The arc's weight is
  `sun.low` (0.9) with the sun on the horizon and `sun.noon` (0.5) at noon, so Valua and
  Nasr keep their character through the middle of the day.
- Across the first half of dawn and the second half of dusk it eases to and from the
  night look's direction (or the moon's).
- The light always falls at least 0.3 of its length downward, so no island is lit flat
  or from below.
- `sun=0` puts back step 1's fixed pulls.

**Measured on a rock beside the ship** at the Mid Ocean start: its right side's
brightness minus its left side's, through the day.

| time | 1.0 (sunrise) | 3.0 | 5.5 | 8.5 | 11.5 | 14.0 | 16.0 (sunset) | 20.0 (night) |
|---|---|---|---|---|---|---|---|---|
| sun on | −16.4 | −16.2 | −8.0 | −2.9 | +2.7 | +12.1 | +12.0 | −0.6 |
| `sun=0` | −16.7 | | | +0.7 | | | +12.1 | |

So the lit side moves from left to right across the day, where step 1 held it fixed
through the whole of the day phase. Sunrise and sunset are where step 1's fixed pulls
already put them. The sheet is `sheet_step3_sun_day.jpg`: eight times of day, and three
with `sun=0`.

### Moonlight

At night, light comes from the moons. For each fldMoon2 in reach (`moonlight` in
`day_night.c`):

- **Weight.** It is weighted by how near the ship is, out to the handler's own range
  (the moon is drawn within range / 1.04 of its point).
- **Direction.** Light 0 is pulled toward the way the moon's light would fall on the
  ship, from where its handler draws it (height `2000·sin(quarter turn × (range −
  d) / range)`, spread out from its point). The pull is `moon` (0.35).
- **Colour.** The light and the ambient take `moon.tint` (0.3) of the moon's colour.
  That colour is the mean of its texture, decoded from the route record's texture list.
  The six moons:

  | moon | colour |
  |---|---|
  | (1800, 600) | pale blue, 0.84 0.93 1.00 |
  | (−3100, 2400) | red, 1.00 0.26 0.26 |

- **Brightness.** Light 0 is `moon.lift` (0.6) brighter under a risen moon, and the
  ambient `moon.glow` (0.15) brighter.
- **Easing.** Moons in reach together are blended by weight, and the strength,
  direction and colour ease 4% of the way each frame, so passing from one moon to the
  next never snaps.
- **Base.** The night look stays the base; with all four at 0 it is step 1's night.

**What a wrong turn taught here.** Light 0 hardly matters at night. Lit models at night
are carried by the ambient and the fog: tripling light 0 (`moon.lift=2`) moved the rock
field by about one level. The first version, which changed only light 0, made no visible
difference. The ambient lift, `moon.glow`, is what makes a moonlit night show.

**Results** (night held, moonlight off against on):

- **Near the red moon** (ship at (−2200, 40, 2700), four headings): lit rock and hills
  gain 11 to 21 levels of red (a rock 89, 73, 66 → 100, 74, 67; a hillside 120, 98, 93 →
  141, 101, 98). The night turns warm without losing its blue sky.
- **Near the pale moon** (the rock field, (1745, 40, 1746)): the ship is about a tenth
  brighter (34, 39, 64 → 38, 42, 68). The distant rocks move by a level, because fog
  carries them.

The sheet is `sheet_step3_moonlight.jpg`. Retail has no moonlight to compare with.

### Stars

A procedural star field, drawn from the host side (`src/features/worldmap/stars.cpp`)
with no game hook and no retail art.

**Where it is drawn.** In the post pass in `cel_shade.cpp`, over the 3D scene and before
the 2D overlay, as one full-screen draw.

**The field.** A cube of 192 × 192 cells a face around the viewer. A cell holds a star
when a hash of the fixed seed (1994), the face and the cell says so (2.2% of cells).
The hash also sets the star's place in the cell, its brightness (mostly faint, a few
bright) and a colour between blue-white and warm white. A star is a small round dot about
a console pixel across.

**Fixed to the sky.** Each pixel's view ray is turned into a world direction using the
projection the game loaded and the camera's view, which is the base of the Ninja matrix
stack (`lbl_80347EB0`).

**Hidden by what is in front.**

- **The sky mask.** The sky dome and the cloud layers write depth: a far-plane test
  found only a thin band at the horizon. The debug view (`stars.debug=1`) showed the
  rest of the sky as solid. So the shader rebuilds each pixel's point from its depth,
  and counts as sky:
  - where nothing was drawn;
  - a level surface: the points two pixels each way agree in height with this one to
    a fifth of their spread, `stars.sheet` (20 units) or more above the camera.

  The cloud layers (fldCloud2) are such sheets. Islands, rocks, pebbles, the ship and
  the sea are not.
- **Brightness against the fog colour.** The fog colour is the dome's colour, read
  from the fog record (`lbl_80305BE8` +0x10). A star fades out where the pixel is
  0.01 to 0.06 brighter than that colour, so it shows in the gaps between clouds and not
  through them. A fixed threshold, as first written, hid almost every star: night gaps
  read 0.21 to 0.24 luma and clouds 0.31 to 0.43.
- **The level from `day_night.c`.** It rises with the night: it is 0 while the sun is
  up, and eases in from sunset to the end of dusk and out across the first half of dawn.
- **Storm-dark regions.** Where the region's own sky is darker than `stars.clear` (50),
  there are no stars, and they come in over 40 above that. Valua and its storm show
  none.
- **Rain zones** hide the stars.
- **The horizon.** Stars fade near it, where haze would be.

**Results** (`sheet_step3_stars.jpg`): dusk at 16.6, night, and dawn at 0.6, at three
heights in the Mid Ocean and near Valua.
- At 0 and −140, the night shows a scatter of faint stars in the cloud gaps. Dusk and
  dawn show fewer and dimmer.
- At +140 the ship is inside the cloud band and sees none.
- Near Valua there are none at any height or time.

**Fixed to the sky, checked.** `stars.debug=3` draws the field alone, with no mask. I
turned the ship's heading by 0x400 (5.6 degrees) in the rock field. The field moved 242
pixels on a 2560-wide frame, and the distant rock field 238, both by image
correlation.

**A known limit.** A rock far enough off that the game draws it faded and see-through
writes no depth, so a star can show through it: one did through a fogged rock at the
rock field's edge. The level test now looks eight pixels each way (at 1920 lines), so
a solid rock's flat top doesn't count as sky. The faded rocks are the exception.

**Tunables** are in the header of `day_night.c`: `stars`, `stars.clear`,
`stars.density`, `stars.size`, `stars.dark`, `stars.bright`, `stars.sheet`,
`stars.seed`, and `stars.debug` (1: the masks; 2: the depth, packed into the colour; 3: the field alone on black).

**What the prototypes would need.** Neither is on main, and I did not pull either
branch.
- **God rays** (`claude/project-thread-kt34sc`): the sun's direction, which is light 0's
  direction from `sun_path_at` by day, and a night flag (`1 − daylight`) to switch the
  rays off rather than leaving that to its sky mask.
- **Real clouds** (`claude/project-thread-mknp2g`): the same sun direction and night
  flag, so night clouds aren't lit gold. It also paints its own gradient over open sky,
  so it must draw before the stars, or draw them itself with this mask.

### The proof (final tree)

Run on main at 111fba97 with the step 3 commit on top:

1. **Off: the same frames as main.** The Mid Ocean run's four captures and its RNG
   trace (3,610 lines) were byte-identical to main's build. `regress.py compare` of the
   replay suite passed: every RNG trace, card file and capture the same, apart from
   known GPU noise (opening 21500, s35-sail 16500 and 18000).
2. **On: the game's state unchanged.** With a 4-minute day and with night held,
   `compare --state-only` against main passed in all four sessions. Only the world-map
   captures differ (opening 34600, s35 900, s35-sail 900), plus the known noise frames.

**Left untested:** the late-story versions of the map, for want of a save there.
