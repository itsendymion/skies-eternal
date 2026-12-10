# Game logic at 60 and 120: what it would take (research)

Status: **steps 0 to 2 built and measured (2026-11-15)**: `--fps-lead` (option B) and the
renderer pieces for C (view and task markers, drawing under a supplied camera, the step
clock), described with their results in
[high-frame-rate.md](high-frame-rate.md#lead-views-and-tasks-2026-11-15). Step 3 is next.
The research below was read from the port's code in a cloud session (asked for by
Endymion, 2026-11-15, as the stretch goal after `--fps`).

`--fps` ([high-frame-rate.md](high-frame-rate.md), [the player's page](../fps.md))
already shows 60 or 120 pictures a second by redrawing each game tick with everything
moved part of the way from the tick before. The game still thinks 30 times a second.
This document asks what it would take for the game itself to think faster, what that
would buy over the blend, and in what order to try it.

## The short version

- **The game has no time step anywhere.** Nothing reads how long a tick took. Every
  movement is "add this much per tick", every timer is "count one per tick", and the
  amounts are constants in the code, in the game's data tables and in its scripts.
- **Time is scattered, not central.** About 1,200 of the 5,772 game and engine functions
  step some lasting state, at about 4,000 places; half of those places are in 176
  functions, mostly effects, particles and battle commands. There are a few central
  players (model animation, the script's wait, keyframes, springs), but they cover the
  animation of bodies, not where things go.
- **Drawing and logic are the same call.** A task moves its thing and draws it in one
  function, straight to the graphics pipe. There is no "draw the scene again" to call
  between logic steps. So running every task four times a tick means converting every
  task, and skipping a task means it is not drawn.
- **One random stream feeds both dice and sparks.** Battle rolls, enemy AI, encounters
  and particles all draw from the same `rand` (415 calls in 171 functions). Anything
  that draws more often changes every battle that follows.
- **So "the whole game at 120" is not a realistic project**, and most of it would buy
  nothing: a blended particle and a truly 120 Hz particle look the same.
- **What true logic buys is response, and only for what the player steers.** That is
  three things: Vyse on foot, the ship on the world map, and the camera. Their movement
  code is about 60 functions with no random draws, and each is already a separate
  function from its drawing.
- **Recommended target:** run those three at the display's rate, sampled from the pad
  every picture, and keep everything else at 30 with the blend. The pictures still come
  from redrawing the tick; the redraw takes the live camera and moves the player's
  draws to the live position.
- **Recommended first step is cheaper still:** show the in-between pictures ahead of the
  latest tick instead of behind it (extrapolate rather than interpolate). No game code
  changes, and it removes the tick of delay `--fps` adds. If that feels right, the
  remaining gain from true logic is small and may not be worth its cost.

## How the game keeps time today

### The loop

`skies_game_main` (src/game/system/main.c) runs one tick per pass: read the pads
(`fn_801D6E58`, `fn_801D74FC`), run the main mode (`fn_801DC288`, which for the field
calls `fn_80101828` and through it the task pass `fn_8022642C`), draw the sorted
translucent lists (`fn_801D0F80`), the text and the fades, then `fn_801DC420`.

`fn_801DC420` (src/game/system/boot.c) waits until the retrace count has moved on since
the tick began and then waits for the next retrace: two fields a tick, 29.97 ticks a
second. It reads the clock only to measure its own rate once in a while
(`lbl_803475B8`, ticks in the last half second, doubled), and nothing else in the port
reads that number. A slow tick takes three fields and the game simply runs slower.

The only things on real time are the play-time clock (a one-second OS alarm,
src/game/system/play_time.c), the audio (MusyX runs on its own clock) and the disc
(decision 0015).

### Where time lives

`tools/research/time_survey.py` counts, per function, the statements that add to, scale
or count a struct field or a global, and the calls of `rand`. It is a text match: it
also counts cursors that are not time (most of engine/render's are vertex cursors) and
misses steps made through a local, so read it as an order of magnitude.

| Module | Functions | That step state | Places | Call `rand` | `rand` calls |
| --- | --- | --- | --- | --- | --- |
| game/field | 1,550 | 460 | 1,738 | 74 | 203 |
| game/battle | 1,443 | 358 | 1,378 | 74 | 131 |
| game/shipbattle | 703 | 92 | 306 | 19 | 73 |
| game/menus | 754 | 75 | 267 | 0 | 0 |
| game/system, game/worldmap | 139 | 19 | 57 | 3 | 7 |
| engine (all) | 1,183 | 223 | 436 | 1 | 1 |
| **Total** | **5,772** | **1,227** | **4,182** | **171** | **415** |

Half of the places are in 176 functions. The sources with the most are effects and
battle commands: battle/effect_render.c (203), field/effect_mesh.c (165),
field/particles.c (155), battle/command_fades.c (140), battle/command_actions.c (128),
field/effect_children.c (117), battle/overlays_trails.c (115).

On top of the code, about 840 functions are task callbacks (316 installed by name, 525
through tables in the game's data, [tasks-and-actors.md](../game/tasks-and-actors.md)),
and the amounts they step by often come from data: script arguments, motion records,
effect tables.

### The forms time takes

| Form | Example | At k steps a tick it needs |
| --- | --- | --- |
| A float frame plus a float step | Field actors: frame +0x18C, step +0x190, advanced in `fn_801E583C` and `fn_801E5F8C` (src/engine/graphics/actor_draw.c). Battle characters: frame +0x68, the record's step, in `fn_80017CB8` and `fn_80018CBC` | step / k at the advance. The motion samplers already take a fractional frame |
| A linear add | Vyse's turn easing by `lbl_80349D50` a tick (`fn_80111318`) | amount / k |
| An ease by a factor | The ship's `lbl_802E1118` eased by 0.9 (`fn_800D1630`); the spring `fn_802282BC` (velocity times damping) | factor to the power 1/k, and the pull scaled to match |
| A count of ticks | Script command 0x10 "wait N ticks" (`fn_801F570C`); the field-of-view ease over N frames (`fn_8022D34C`); keyframe delays from data (`fn_801DD7D8`); pad repeats; one letter of text a tick | count only on the tick's first step, or N times k |
| A count that is a rule | Encounters: one roll per moving frame (`fn_800C1C24`); Vyse stops after 5 still frames (`lbl_8034743C`) | count only on the tick's first step |
| A clock with a rate | The ship battle's clock `lbl_803472E0` plus rate `lbl_803472DC` (`fn_801299B4`) | rate / k. The one place the game already has a time step |
| Art drawn per tick | Flipbooks, textures that hold 2 to 4 ticks | nothing to gain: there is no in-between drawing |

### Drawing is not separate

A task's callback moves its object and draws it. Opaque models go to the pipe at once,
already turned into view space on the CPU (src/engine/render/chunk_cpu.c); translucent
ones are recorded as finished display lists and replayed in depth order
(`fn_801D0F80`). Even the animation players above draw the model and advance its frame
in the same function. Nothing keeps a scene that could be drawn again from another
camera. This is why `--fps` works on the graphics stream, and it shapes every option
below.

### Random numbers

One generator (`fn_8025ECC4`, state `lbl_803469A8`) serves everything. Of its 415
calls, the effects are the largest group (shipbattle/shot_effects.c 50,
battle/effect_render.c 29, field/particles.c 26) next to the ones that matter
(battle/board_ai.c 28, field/spawner.c 27, battle/status_rolls.c 8). The replay suite's
main check is this stream, tick by tick ([regress.md](../regress.md)).

## What true logic would buy

Against `--fps` as it is, in order of weight:

1. **Response.** The pad is read once a tick, so an input waits up to 33 ms to be read,
   and `--fps` shows each tick about a tick late (the player's page says 33 ms; not
   measured with a camera). Logic at 120 would read the pad every 8 ms and show it in
   the next picture.
2. **Exact in-betweens.** No pairing mistakes (the few dozen stray pixels), and things
   that curve between ticks follow the curve.
3. **Things the blend cannot do**, such as texture coordinates written fresh each tick.

It would not change flipbooks or drawn art, and it should not change text speed, timers
or anything a player would call the game's pace.

In the classic game, response matters while walking, sailing and turning the camera.
Classic battles, menus and cutscenes are turn-based or scripted, and the blend already
gives them everything true logic would.

The planned optional revamps change that (Endymion, 2026-11-15): live battles
([realtime-combat.md](realtime-combat.md)) put a leader the player moves, strikes and
guards with into the fight, and ship combat may go real-time too
([ship-combat-concepts.md](ship-combat-concepts.md), undecided). Dodging a marked
attack and timing a guard are exactly where a late picture and a 33 ms pad read are
felt. So battles belong in the target, in the form described under
[Live battles and ship combat](#live-battles-and-ship-combat).

## Options

### A. Everything at k steps a tick

Give the game a global step of 1/k and convert every stepping function: scale adds,
root the factors, gate the counts, and split the random stream so effects do not
disturb dice. About 1,200 functions and 840 callbacks, plus the amounts that live in
data and scripts. Each needs a judgment (is this count a duration or a rule?), and there
is no oracle: Dolphin runs at 30.

Not recommended. Most of the work would go into effects and battle commands, where the
result looks the same as the blend.

### B. Lead instead of lag (render only)

Today a picture at fraction a shows `previous + a x (current - previous)`: between the
last two ticks, so a tick behind. Show `current + a x (current - previous)` instead:
the same pairing and the same blend code, pointed forward. Tick N appears as soon as it
is computed, and the pictures after it predict where things are going.

- No game code, no change to ticks, random numbers or the replay suite.
- Removes the delay `--fps` adds. The pad is still read 30 times a second.
- Cost: a prediction is wrong for one tick when something stops, starts or turns
  sharply (a walker overshoots by up to three quarters of a tick's step and snaps
  back). Cuts and unpaired draws are shown as they are, as now. Colours and fades
  should keep lagging; a fade that overshoots is worse than one that is late.
- It is its own option, separate from `--fps` (Endymion, 2026-11-15): `--fps` keeps
  showing pictures behind the tick as it does now, and the new option shows them ahead.
  A dial between the two (0 to 1) lets Endymion feel the trade.

### C. The player and the camera at the display's rate (recommended target)

Keep the 30 Hz tick for everything. Between ticks, at each picture, run only the
movement of what the player steers and the camera that follows it, from a fresh pad
read, with their per-tick amounts divided by k. Then make the picture from the tick's
stream as `--fps` does, with two changes:

- **The camera is replaced, not blended.** Models reach the pipe in the view space of
  the tick's camera. Multiplying by `live view x inverse(tick view)` puts the same
  geometry in front of the live camera, exactly, for everything that did not move.
- **The player's draws ride along.** The draws of the player's task (and what is
  attached: shadow, the ship's wake and propellers) are moved by the change of the
  player's position and heading since the tick. The body's pose keeps coming from the
  blend.

Everything else that moves (people, enemies, effects) is paired as now and shown with
lead or lag in world space, once the camera's own motion is taken out.

What makes this tractable:

- **The movement is already its own function.** `fn_80111318` (Vyse on foot,
  src/game/field/field_scripts.c) and `fn_800D1630` (the ship,
  src/game/field/player_ship.c) move and test collision and do not draw. The camera's
  placement and view (`fn_8022D384`, src/engine/graphics/camera.c, and the field's
  modes in src/game/field/field_camera.c) likewise.
- **It is small.** By the survey: field_camera.c 16 stepping functions, engine camera.c
  5, player_ship.c 12, the on-foot movement about 20 between field_scripts.c and
  player_change.c. About 60 functions and 300 places, against 1,200 and 4,000.
- **No random draws.** Those sources hold two `rand` calls between them, neither in the
  movement path (to confirm when converting). The stream stays one draw sequence per
  tick.
- **The rest of the game sees one tick.** The steps between ticks only move the player
  and the camera. Triggers, doors, encounters, scripts and the "moving frames" counter
  still run once a tick, on the tick's own pass.

What it costs, and where it can go wrong:

- **Not tick-identical.** k steps of v/k is not v in the last bits, and collision is
  tested four times as often, so a wall slide or a floor edge can differ. With the
  option off the conversion must be exact (k = 1 multiplies by 1.0, which changes no
  bit, also under fused multiply-add); the replay suite proves that. With it on, runs
  are compared within a tolerance.
- **Attachments.** 46 sources read the player actor (`lbl_80347450`, about 600 places)
  and 15 read the camera record (`lbl_80311970`). Most only look once a tick, which is
  fine. Anything drawn relative to the player by another task (a shadow, dust, the
  wake) lags unless it is on the ride-along list. Each scene needs that list made by
  looking.
- **Who is steering.** In a cutscene a script moves Vyse and the camera at 30. The live
  path applies only while the player's own movement function runs and the camera is in
  a converted mode; otherwise the picture falls back to plain `--fps`. Changing over
  shifts what is shown by up to a tick, which wants to happen on a cut or while still.
- **Button edges.** "Pressed this tick" must stay a per-tick fact, or a press between
  ticks is seen twice or lost. The live steps read sticks and held buttons only.
- **Recordings.** Pad recordings hold one sample a tick. A session played with live
  steps needs the samples between ticks recorded too, or it cannot be replayed as
  played. Frame numbers everywhere (captures, traces, `--frames`) stay ticks.
- **Aurora work.** Each draw needs to know which camera it was drawn under (a marker
  when the game loads its view), and which task drew it (a marker around the player's
  callback). 2D layers and the HUD are left alone.

### D. More things live, one module at a time

Once C exists, another object can go live the same way if its movement is separable.
It is worth it only where the blend visibly fails or response matters: roaming enemies
the player reacts to, for one. Not NPCs, particles or battle effects.

## Live battles and ship combat

The real-time revamps are the strongest reason to build option C, and they are also
the easiest place to apply it, because what the player steers there is new code.

- **The leader and the follow camera are written by the feature, not converted.** Live
  battles move the leader's piece and place a new follow camera with their own code
  (the design already keeps its cameras out of the random stream). Written from the
  start to take a fraction of a tick, they run at the display's rate with nothing in
  the classic battle code touched. The leader's body is drawn by its classic battle
  task and rides along, as Vyse's does in the field.
- **Enemies, allies, hits and effects stay at 30 and blended.** The battle module has
  358 stepping functions and 131 `rand` calls; none of it needs converting. A hit still
  lands on a tick. Many action games judge hits at 30 or 60 steps a second.
- **Button presses get a time stamp.** A timed guard is judged against the tick a hit
  lands on. If the port records in which picture of the tick the button went down, the
  window can be judged to 8 ms while the logic stays at 30. The same stamp serves
  recorded sessions (step 5 of the plan).
- **Lead matters more here.** A marked attack should be seen as early as the game knows
  it, so battles want the pictures ahead of the tick (option B), not behind.
- **Slow motion needs the same aurora work, and the live battles design assumes
  something that is not true.** It says the 120 fps work "separates the simulation step
  from drawing", so a scaled step is drawn smoothly for free. `--fps` did not separate
  them; it redraws the graphics stream. Two consequences. First, the stopgap in that
  design (step the battle's tasks one tick in ten while the ring is open) cannot simply
  skip the tasks, because a task that is not called draws nothing: the battle would
  vanish for nine ticks in ten. The skipped tasks' last draws have to be kept and
  replayed. Second, that is the answer for smooth slow motion too: mark which task
  drew what (the task markers option C needs anyway), keep the battle tasks' draws
  from their last two steps, and blend between them across ten ticks while the ring's
  own tasks draw fresh on top. The battle's logic still runs whole steps, so its
  timing and random draws are those of full speed.
- **Ship combat** is undecided, so nothing is planned for it here. Two notes for
  whichever concept is chosen: the ship battle's clock already advances by a rate
  (`lbl_803472DC`), the one built-in time scale in the game, which a fast-forward or a
  slow-down can use directly; and a helm the player steers in real time is the same
  case as the ship on the world map.

## Recommendation

Do B first. It is a small change to code that exists, it cannot disturb the game, and
it shows how much of the feel is the delay and how much is the 30 Hz pad read. Then
build C's parts in aurora (view markers and task markers), since the live player, the
live battle leader and smooth slow motion all stand on them. Then C on the world map,
where the scene is simplest (one ship, one camera, static islands), and on foot after
that. Live battles write their leader and camera on the same step clock when their
prototype starts. Do not do A.

## Staged plan

0. **Measure.** Input to picture, in milliseconds, without `--fps`, with it, and with
   lead: a pad edge logged against the first presented picture whose player position
   changed (the port can log both; a phone's slow-motion camera on the Mac confirms).
   Endymion plays each and says what he feels. One Mac session. **Done 2026-11-15**
   (`SKIES_LATENCY`): 34.6 ms without an option, 13.2 ms to a first blended picture but
   34.1 to the whole tick with `--fps`, 12.4 ms with `--fps-lead`. Endymion's feel: open.
1. **Lead (option B).** Approved 2026-11-15, with step 2, as an option of its own
   beside `--fps`. A lead factor in aurora's replay blend; colours stay lagging;
   measure the overshoot's stray pixels on the hideout walk, a sail and a battle with
   the method in high-frame-rate.md. Opus thread, small. **Done 2026-11-15**:
   `--fps-lead <n>`, with `SKIES_FPS=lead=<0..1>`. Walking and sailing overshoot
   little; a battle's strays go from 2,625 to 9,130 a picture (3,568 at lead 0.5).
2. **The parts C needs, with no game change yet** (approved 2026-11-15). In aurora: view markers, task
   markers (which task drew what, so one task's draws can be moved, kept or replayed
   on their own), taking the tick camera out of paired draws, drawing under a supplied
   camera. In the port: a
   step clock (k, the step number, 1/k) and a hook that runs between ticks where the
   pictures are made (src/host/vi.c). Proof: supplying the tick's own camera gives
   today's pictures exactly. **Done 2026-11-15**: the tick's own camera gives `--fps`'s
   pictures to GPU noise, the replay suite is unchanged with the options off, and hiding
   Vyse's task (`fn_80119FF4`) removes only him.
3. **World map: ship and camera live** (`--fps-live`, off by default). Convert
   `fn_800D1630` and the world map camera mode; ride-along list for the ship. Checks:
   option off, the replay suite is unchanged; option on, the ship's traced position at
   each tick stays within a tolerance of the 30 Hz run on a recorded sail, and the
   random stream is identical until a battle starts.
4. **On foot: Vyse and the field camera.** Convert `fn_80111318` and its callees and
   the field camera modes in use while walking; fall back to plain `--fps` for any
   other mode. Same checks on town and dungeon routes, plus a soak with battles on.
5. **Recording between ticks**, so sessions played live replay as played.
6. **Live battles** (when their prototype starts, after the battle module's seams
   exist): the leader's movement and the follow camera on the step clock; time-stamped
   presses for the timed guard; slow motion by keeping and blending the battle tasks'
   draws. Steps 1, 2 and 5 are what it needs from here; it does not wait for 3 or 4.
7. **Decide on D** per feature (roaming enemies, a real-time ship helm) when one asks.

Each converted function gets its doc comment and a line saying what was divided, what
was rooted and what was left per tick, and steps 3 and 4 get a decision record for how
port options edit game functions.

## Risks

| Risk | Why | Answer |
| --- | --- | --- |
| Runs stop matching the 30 Hz game | Finer steps round and collide differently | Exact with the option off, proved by the replay suite; tolerance checks with it on; never used for Dolphin comparisons |
| Random stream drifts | A converted function draws `rand` per step | Convert nothing that draws; the stream check in step 3 catches a miss at its first tick |
| Script timing | Scripts wait in ticks and move things over N ticks | Scripts and their moves stay per tick; the live path is off while a script steers |
| Things attached to the player wobble | Drawn by other tasks from the tick's position | Ride-along list per scene, found by looking at slow-motion captures |
| Prediction overshoot (B, and C's other objects) | Lead guesses the next tick | Lead only small, steady motion; hold on a pairing that is unsure; keep the dial |
| A slow tick | The tick's own work takes over a picture's time (loads) | Steps between ticks are skipped; the tick's first step still moves the full tick's worth |
| Scope creep toward A | Each conversion invites the next | D only on a named need |

## Open questions

- How much delay does `--fps` add on Endymion's display in practice, and does he feel
  it? (Step 0.)
- Does the on-foot collision behave when stepped four times a tick? The floor test is
  the wall ([field-collision.md](../game/field-collision.md)), and a refusal puts the
  player back; smaller steps should only get closer to an edge, but this is read, not
  run.
- Which field camera modes are in use while the player walks? field_camera.c has 84
  functions; the plan assumes a handful matter.
- Should the body's animation speed follow the live speed between ticks, or is the
  blended pose enough? It is the float frame and step above, so it can be made live
  cheaply if the blend looks wrong.
