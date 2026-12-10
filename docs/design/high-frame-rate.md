# High frame rate: 60, 120 and more frames a second (design)

Status: **design, prototype under way** (queued by Endymion 2026-11-14, started
2026-11-15 once engine/task and engine/render were consolidated). Optional, off by
default.

The goal is smooth motion on a high-refresh display while the game itself runs exactly
as it does now: the same ticks, the same random numbers, the same saves, so the replay
suite still matches. Dolphin stays the oracle for what a tick draws, not for timing.

## The short version

- **The game thinks 30 times a second, not 60.** `fn_801DC420`, the end of every frame,
  waits for the retrace count to move on and then calls `VIWaitForRetrace`, which waits
  for the next one: one frame per two fields, 29.97 a second (src/host/vi.c, from the
  decomp). A slow frame takes three fields, never one. So 60 fps is two pictures per game
  tick, 120 fps is four.
- **Running the game logic faster is out.** Everything in a tick (movement, timers,
  animation, the RNG) counts ticks, and the logic and the drawing are interleaved in the
  same task callbacks (docs/game/tasks-and-actors.md), so there is no separate "draw"
  step to call twice. Separating them by hand would touch hundreds of task functions.
- **So the extra pictures come from the renderer, not the game.** Aurora already turns
  the game's GX calls into a byte stream (its emulated FIFO) and decodes that stream
  into draws (lib/gx/command_processor.cpp). The plan: keep the bytes of tick N's stream,
  and while the game waits for its next tick, decode the same bytes again three or four
  times, each time with every draw's matrices blended between where they were in tick
  N-1 and where they are in tick N.
- **No game code changes, no game state touched.** A replay only re-reads what tick N
  drew; the game does not run, no callback fires, nothing is written back. With the
  option off nothing about the stream changes.
- **What moves smoothly:** anything the GPU positions with a matrix: the camera, models,
  characters' bones where they are skinned on the GPU (engine/render/chunk_gpu.c),
  ships, the world map.
  **What stays at 30:** anything the game positions on the CPU (particles and effects
  that write their vertices directly, the CPU-skinned chunks in engine/render/chunk_cpu.c),
  texture scrolling, 2D menus and text (which do not move between ticks anyway). How
  much of the screen that is, is the first thing to measure.
- **The cost is one tick of delay** (33 ms; a picture shows tick N only once tick N is
  done) and one extra render per tick.

## How a tick reaches the screen today

1. `pump_events` (src/host/vi.c) opens an aurora frame (`aurora_begin_frame`).
2. The game runs one tick: the task pass, the deferred sorted lists
   (`fn_801D0F80`), the 2D layers. Each GX call writes bytes into aurora's FIFO; a
   worker thread decodes them as they come and records draws into the frame
   (lib/gx/fifo.cpp, lib/gfx/recording.cpp).
3. `fn_801DC420` copies the EFB out (`GXCopyDisp`), sets a draw-sync token and waits for
   it (`fn_801D22CC`), pumps the disc loader until a field has passed, and calls
   `VIWaitForRetrace` (`fn_8023E460`, the port's own).
4. `fn_8023E460` ends the aurora frame, which draws and presents it, runs the port's
   per-frame hooks, opens the next frame and waits for the retrace.

Between the end of step 3's draw-sync wait and the retrace that ends step 4, the game
issues no GX calls: the window where extra pictures can be made. It is at least a
field long (16.7 ms) whenever the tick itself took less than a field.

## The design

### Keep the stream

Aurora's FIFO buffer is emptied at every drain (the end of the frame, and the port's
`skies_gx_drain` before a texture is freed). With the option on, each drain first
appends the bytes it consumed to a per-tick capture, so at the end of the tick the
capture holds the whole tick in order. Display lists are called by address and decoded
from game memory, as on the console; the game does not run during the replays, so the
memory is still what the tick drew from.

### Snapshot the decoder's state

The decoder carries GX state from one frame to the next (`g_gxState`: matrices, TEV,
vertex formats, loaded textures, copy textures). Replaying tick N's bytes must start
from the state tick N started from, or a register the tick reads before it sets would
take its end-of-tick value. Aurora copies `g_gxState` when the tick's frame opens and
again when it closes; each replay starts from the first copy, and after the last replay
the second copy goes back, so tick N+1 starts exactly where it would have without the
replays. Per-frame caches (the draw cache, array ranges pushed into the frame's storage
buffer) are reset for each replay as they are for each frame.

### Replays have no side effects

A replay decodes with a flag set that skips everything that reaches outside the
picture: draw-sync tokens and draw-done callbacks (the game's `fn_801D22CC` waits on
one), depth snapshots (`GXPeekZ`), and texture, TLUT and copy-texture evictions. EFB
copies to textures do happen again, since later draws in the same tick sample them
(screen filters, shadows); they replace the copy textures only inside the replay, and
the closing snapshot puts tick N's own copies back.

A tick that freed a texture (a `skies_gx_drain` from the texture heap) may have drawn
from memory that is gone by the time of the replay. Such a tick is shown as it is
today, presented at once, with no extra pictures: a single 30 fps step, during loads
and scene changes where nobody will notice.

### Blend the matrices per draw

Aurora builds each draw's uniform block from `g_gxState` when the state is dirty
(`build_uniform`, lib/gx/shader_info.cpp): the ten position and normal matrices, the
projection, lights, texture matrices. That is where the blend goes.

- **During tick N's own decode**, every uniform build is recorded: a key for what it
  draws, and its matrices and projection.
- **The key** is what the draw is, not where it is: the position array's address (a
  model's vertex data does not move between ticks), the vertex format, primitive and
  vertex count, and the display list being decoded, if any. Two pirates of the same
  model have the same key, so matching takes the nearest: among tick N-1's records with
  the same key, the one whose position is closest and not taken yet. Deferred lists are
  sorted by depth, so the order of identical models can change from tick to tick; the
  nearest match does not care.
- **When tick N closes**, its records are matched against tick N-1's once, so every
  replay blends the same pairs.
- **During a replay** at blend factor `a`, the k-th uniform build takes tick N's k-th
  record and writes `lerp(previous, current, a)` for each matrix in place of the current
  one. A record with no match, or whose match moved too far (a rotation of more than
  about 45 degrees or a jump much larger than its distance from the camera), is drawn
  where it is in tick N.
- **A camera cut** (most matched draws jumping at once) turns blending off for the whole
  tick.

Matrices are blended element by element. Between two ticks 33 ms apart a rotation is a
few degrees, where that is indistinguishable from a proper rotation blend; if fast
spins show shrinking, the 3x3 part can be blended as a rotation instead.

### When the pictures are shown

`a` comes from the time since the tick began, over the nominal tick of two fields:
`a = clamp((now - tick_start) / 33.4 ms, 0, 1)`. With four pictures a tick:

| Picture | Shown at | Blend |
| --- | --- | --- |
| 1 | 8.3 ms into the tick, or as soon as the tick's stream is done | 0.25 (or the time) |
| 2 | 16.7 ms | 0.5 |
| 3 | 25.0 ms | 0.75 |
| 4 | just before the retrace that starts the next tick | 1.0, tick N exactly |

Tick N's own decode is rendered but not presented (a fork option on
`aurora_end_frame`), so its captures (`--capture`), traces and the port's per-frame hooks
are the ones they are today. The pictures are made where the game already waits: in
the retrace polls of `fn_801DC420`'s loader loop once the tick's draw sync is done, and in
`fn_8023E460`'s wait for the retrace. A slow tick (three fields) holds at blend 1 for its
last field. The cheats menu and the shader notice are drawn over every picture.

## The option

`--fps=<n>`: the pictures per second to aim for (60, 120, 144; four pictures a tick at
120). Off by default. Under `--fast` it works only while `--pace` (or `--pace-from`)
holds the virtual clock to real time, which is how Endymion plays; the pictures fill the
wait `--pace` makes. Tunables (the match thresholds, the cut test) through
`SKIES_FPS=<name>=<value>,...` while the prototype is tuned.

## Where the code goes

- **Aurora fork** (decision 0019): the capture of drained bytes, the state snapshots,
  the side-effect-free replay, the record and blend in `build_uniform`, and ending a
  frame without presenting it. Everything off by default and identical to upstream when
  off.
- **The port**: `src/features/graphics/frame_rate.c` for the option and the schedule;
  `src/host/vi.c` calls it from the retrace poll and the retrace wait.

## Steps

1. **Replay without blending.** Capture the stream, close tick N unpresented, present
   four replays at blend 1. Proves the replay has no side effects and costs what it
   should: the pictures must be identical to today's frame, and the RNG trace and the
   replay suite must not change.
2. **Blend.** Record, match and blend; tune the thresholds on the world map, in a town
   walk, a battle and a cutscene with cuts. Side-by-side slow-motion captures of 30 and
   120.
3. **Measure what stays at 30** (CPU-placed effects, texture scrolls) and decide which
   are worth a targeted fix: a CPU-transformed effect can be tagged and blended the same
   way if its vertices are keyed.

## Prototype results (2026-11-15)

The prototype is on `claude/project-thread-ie9tvl` in both repositories. What the
runs found, and what changed from the design above:

- **Most of the game's geometry is transformed on the CPU.** The Ninja chunk models
  (`src/engine/render/chunk_cpu.c`) send positions directly, already in view space,
  with identity matrices. Blending matrices alone moved almost nothing; the replay now
  blends positions too. Each tick records every draw's direct positions (big-endian in
  the stream) with its centroid and a hash of its texture coordinates, and a replay
  writes `lerp(previous, current, a)` positions into the stream in their place.
- **Pairing draws.** A draw's key is its vertex format, primitive, vertex count and
  size (its shape) plus the texture-coordinate hash. Taking the nearest draw of the
  same key made seams and swaps (the world map's vortex, a battle door that swung or
  vanished, wall panels that hopped between twins). The pairing is now an alignment like
  a diff's: keys unique in both ticks anchor runs, which grow forward and backward, first
  by the full key, then by shape alone. Leftovers take the nearest draw of the same
  shape, preferring the same texture coordinates. A pair whose centroid jumps too far
  (`jumprel`, `jumpabs`), or whose size changes by more than half, is drawn where it is.
  Pixels far from both neighbouring ticks fell from 134 to 64 a picture on the world map
  (what is left is mostly the fast-moving ground at the screen's bottom edge; this was first
  put down to the ship's propellers, which the colour and rotation pass below ruled out), from 321 to
  45 in a Noxus battle, and from 916 to 34 in the hideout.
- **Nearest pairs first, and the camera's move (2026-12-07).** Three faults of the pairing
  showed as flicker in the pictures between ticks; the full case is in
  [lessons-learned.md](../lessons-learned.md#host-runtime-and-aurora). Leftovers (records,
  and draws the runs left) took the nearest in draw order, so a thing new this tick, drawn
  first, took the previous draw its neighbour needed: the boot intro's cloud field adds a far
  row of alike quads about a tick's move beyond the next, and each row was drawn half way to
  its neighbour (984_1). Now each offers its four nearest and the offers are taken nearest
  first. Nearness was measured on screen, and a camera that turns or flies further in a tick
  than alike things stand apart makes a neighbour the nearest (Nasrad's plaza benches folded
  flat, session 30, 5090_1): it is now the nearer of on screen and where the previous one
  would stand had it stood still in the world while the camera moved (`paircamera`). And a run
  ended at the first draw inserted ahead of it, so a character drawn after a few new draws got
  no run at all and the nearest of its shape shredded it (Vyse, 5034_1): a run of at least 4
  now picks up again past up to 32 draws inserted or gone (`resync`), where the 4 draws it
  picks up on are not all alike: in a strip of alike quads every skip agrees, and the title
  logo's light ribbons (quads 1.3 units apart, the ribbons changing length every other tick)
  resumed 16 units off and flashed (1046-1058).
  Records under one key offer partners with the same textures first: a glow quad appearing
  where the title logo stood (tick 1054) took the logo's previous record. A record that two
  previous ones are equally near (drawn with the same matrices: the logo's letters and their
  fading trail) is left to the old draw-order pass, which pairs by colour. `pairorder=1`,
  `paircamera=0` and `resync=0` give the old pairing back, for comparing.
- **Pairs that agree on how they look, and the tick's pose when unsure (2026-12-08).** A
  second round of stepping through the landing clips picture by picture found pairs that
  were near but wrong; the cases are in
  [lessons-learned.md](../lessons-learned.md#host-runtime-and-aurora). Scenery that stood
  still in the world pairs first, exactly, with the camera's move taken out (`stillworld`);
  among alike sheets at one place (a fountain's jet: one shape, a texture a layer, session
  30, tick 5131) it takes the one with the same textures and vertex colours, and on a tie
  keeps the draw-order offset the pass last used. Records pair with the same textures
  first, and a fog switch keeps its range rather than blending it. A pair must agree on
  its material, the number of TEV stages and additive blending (`samematerial`: a dark
  red five-stage strip paired with an additive spark, live battle, tick 13138). A
  screen-space draw pairs only with a screen-space draw of the same glyph (texture
  coordinates and texture) at most `screenjump` (32 units of the 640x480 screen) away
  (`screenpairs`); one that moved keeps its pair only when its glyph is unique in both
  ticks (a cursor) or a draw-order neighbour moved with it (a window's text), and not when
  the previous tick's draw at its place in the order is the same glyph too far to pair, or
  when a draw within 8 places of it in the order went unpaired though the previous tick had
  its glyph (its box's end pieces moved too far): a row of alike tiles that slid further
  than they stand apart pairs each with another
  (SP 16 to 17 drew both digits, 12884; HP 1953 to 325 slid digits across each other,
  13140; the title's load box and save bars tore, 4856, 5419, 5428, 5433). Neither of the
  last two applies to a run of two or more alike tiles that pairs, tile for tile, with one
  run of the previous tick's whose ends agree, every tile moved the same, when the draw
  beside the run paired as many places on: the order shifted under it (the save list
  scrolling with a draw fewer before it, 5222), nor to a draw that moved as its partner
  moved the tick before, within a unit (the list losing a slot's 74 draws as it scrolls,
  5226). A stray must have a previous draw of its look that nothing took within four jumps,
  and pieces drawn on top of each other within two places in the order go to the tick's
  place together (a portrait's face, frame and shadow, 5223). A changed
  number or a sliding box therefore draws as its tick has it. In the world, a pair the
  nearest found after the runs must lie within `worldjump` (0.15) of its distance from the
  camera, or `worldjumpradius` (8) of its size, once the camera's move is known: a shop
  sign's panel new in view took another sign's 105 units away and hung between them (Nasrad,
  5020). A model that turned round in a tick (its strips swapped sides; drawn half way they
  squash flat on the turning axis) is drawn as the tick has it: over each window of 25 draws
  in the order the best rotation of the previous centres onto the current ones, the camera's
  move taken out, turns more than `snapturn` (100) degrees and leaves under half the
  window's spread (Vyse turning to face the camera, session 31, 4403: 175 to 180 degrees,
  a tenth of the spread left; a far soldier's swing moves its strips as far but fits no such
  turn). Only the window's draws its turn explains snap (not another model's it reaches
  into); draws elsewhere in the order that lie where it lies and turned with it snap with it,
  a model's strips coming in runs by material; and where draws that moved without that turn
  lie round it, a quarter as many as its own, the window is a limb swung round, not a model
  turned, and blends (`snapjoin`; Aika's arm as she swung into her attack, session 35,
  12422, drawn as the tick had it while her body stood half way in front of her forearm). A run of alike draws checks each pair it grows against its last pair's motion, the
  camera's move taken out: a pair off by more than half its size (`runmotion`, 0.5), where a
  skip of one or two draws in either tick gives two pairs in a row that move with the run,
  skips, since keys cannot tell where in a stretch of alike draws one was inserted (a docked
  ship's cabin, one face new in view, drawn as a skewed panel: Nasrad, session 30, 6107).
  A run counts the pairs in a row it ends, whichever pass took them (`runfromstill`): grown
  from a still pair with a length of one, it never reached the four pairs needed to pick up
  again past draws new in view, and the nearest pairs took a save point's rings, alike and
  sharing one centre at two sizes, each by the other's centre (Port Britain, roaming, 862).
  Only world draws count so, and a run picks up again only among draws of its own kind:
  a still menu's pairs carried a run into a sliding window's ruled lines, each paired with
  the next (the title's "Loading completed." window, 5428 to 5430).
  A pair is near enough as drawn or with the camera's move taken out (`farcamera`): a battle
  camera drawing back 20 units in a tick turned away half a character's strips (Aika in
  pieces, session 35, 12392); the cut test still judges as drawn. Strips that each turned as
  a rigid body but share a vertex in both ticks (a skinned character's seams, a sail's
  panels) would part it half way: where two strips' half-way positions for a shared vertex
  lie further apart than in either tick (plus a ten-thousandth of the distance, about a tenth
  of a pixel), the rigid ones blend straight, until no seam parts
  (`seams`; Fina 12383 and 12388, Vyse 5032 and 5037, the intro flyby's sails). A draw that
  stood still in the world turns by the camera's move, not its own fit (`camerascrew`):
  each strip's own fit differs from its neighbour's by rounding, far scenery's seams then
  parted, and the deck blended straight (its chord nearer the camera than the arc) covered
  a moth's shadow drawn on it (ship battle, session 35, 31322).
  Two pairs whose textures crossed swap partners when that costs nothing
  (`texswap`), and a quad's texture coordinates that move by half its extent or more step
  rather than slide (a glyph of another width).
- **Frees.** The extra pictures decode the tick's stream after the game has run on, so
  a block it freed (and maybe reused) may be read again. The heap free
  (`fn_80005AD8`) copies each freed block; aurora records the ranges of game memory the
  stream read (arrays, indexed loads, textures, palettes); a picture is made only while
  the freed blocks the stream read are unchanged (`SKIES_FPS=frees=check`, the
  default). Of the hundreds of blocks freed a tick, 0 to 10 are ones the stream read.
  At real time on the sail-and-battle route, 1 to 2% of ticks are shown unreplayed for
  it. The GX drain `--fast` makes at a tick's end is not a free.
- **Camera cuts** are found from matrix and position pairs together. Through the
  opening cutscene, 7 ticks of 961 were cuts, each on a real cut (one a run of three
  across a fade to black); no picture smears across one.
  A cut that keeps enough draws near their partners (a battle camera that jumps to the
  far side of the same deck) is found from the camera's turn instead: a view that turns
  more than `cutturn` (20) degrees in a tick, and `cutturnratio` (3) times its last tick's
  turn or more than `cutturnmax` (30) degrees, is a cut (live battle, 13028 and 13030: 135
  and 42 degrees after none; the battle start's spin round Vyse gathers to 32 degrees a
  tick, session 31, 1249). Walking turns the camera at most 16.5 degrees a tick, a battle's
  sweeps 17.7, never three times the tick before.
- **Drawing outside the stream.** A replay decodes only the tick's GX stream. The
  battle-start swirl copies the frame with the port's own padded texture copy
  (`skies_gx_copy_short`, `src/sdk/gx_copy.cpp`), which draws through the renderer
  directly and ends its pass from the stream; its replay ended a pass it never opened
  and stopped the game (frame 8854 of the opening). That tick is now shown as it is
  (`aurora_replay_skip_tick`, counted in the stats line), and a replay that meets an
  unopened offscreen end fails only itself.
- **Blend 0** pictures are pixel-identical to the tick in a town and a battle. A sailing
  battle replayed with `frees=replay` differs by up to 24 edge pixels (unexplained,
  negligible). The RNG traces with `--fps` are those of the replay suite.
- **Cost.** A picture costs the host 0.9 to 1.7 ms before its present (sailing and
  battles on Endymion's M5 Pro), against the 8.3 ms a 120 Hz refresh allows; at real
  time, 1198 of 1200 pictures are shown each 300 ticks. The display is ProMotion,
  24 to 120 Hz.
- **What stays at 30.** Colour and alpha (fades, material colour, fog) are registers,
  not positions, so a fade steps once a tick: in the opening's sky shot the fade's whole
  step lands in a tick's first picture. Spell effects whose motion is a texture or UV
  animation (Noxus) also step at 30. Text appears on its tick.

`SKIES_FPS=fixed=1` makes every picture at blend k/n however late the tick is, for
`--capture` runs (captures make ticks late); `debug=1` logs each tick's pairing,
`vertices=0` blends matrices only.

### Colour and rotation (2026-11-15)

The second pass blends what the first left at 30:

- **Colours.** Each uniform build records its colour state with its matrices: the TEV
  and konst colours, the channels' material and ambient colours, the fog's colour and
  range, and the texture matrices. A replay blends them from the paired record. A
  channel that changes by more than `colormax` (0.25 of full intensity) is a switch (a
  flash, a value used as a flag) and is shown as it is. A texture matrix's translation
  is taken the short way round a wrap, and one that moves more than `texjump` (a quarter
  of the texture) is a flipbook's jump and is shown as it is. Records with the same
  matrices (one model's materials) pair by their colours. Paired position draws blend
  their direct vertex colours too: the screen fade is a quad with four vertex colours
  (`lbl_802F6620`, drawn from `src/game/system/main.c`).
- **Rotation of matrices.** A matrix's 3x3 part blends as the rotation of its polar
  decomposition (quaternion slerp) times the remaining stretch (lerp), exact at both
  ends.
- **Rotation of CPU-transformed draws.** For each paired position draw, the best
  rotation of its positions about their centre is fitted (Horn's quaternion method). When
  it turned at least `rigidmin` (3 degrees) and the fit leaves at most `rigid` (10%) of
  the draw's spread unexplained, the draw moves along the screw that turn makes (a
  rotation about an axis through a point, and a slide along it), with the residual
  added in proportion; otherwise it blends straight across as before, which covers
  skinned and deforming meshes. On the world map about 290 of 2,070 position draws a
  tick turn rigidly, in the opening about 110 of 4,200. The ship's propellers turn only
  about 15 degrees a tick, where a straight blend shrinks a blade by about 1%: the pictures
  in the propellers' area differ from a straight blend's by about 100 pixels, and their
  stray pixels did not change (634 and 640 a picture in a 650 by 300 crop at 2560 by 1920).
- **Draws that did not move pair first.** Text is drawn as quads alike in shape and
  coordinates (each glyph its own texture), so a letter typed into a line shifted every
  later glyph's pair by one and the letters slid into each other. Draws whose positions
  are the same in both ticks now pair with each other before anything else, and are left
  out of the cut test (the HUD stays put across a cut). Stray pixels while text types out
  in the opening fell from 783 to 12 a picture.
- **Cuts.** Through the opening and the s35 sail and battles, real cuts turned 35 to 98%
  of their pairs away, two of them only 47 and 48% (the old threshold was 50%, so their
  first pictures smeared the old scene into the new); the fastest battle-start sweep
  turned away 26%. The threshold is now 30%: a missed cut shows garbage, a false one only
  a tick at 30.
- **Blend 1** draws the tick exactly (a blend there added rounding: one pixel of 4.9
  million differed).
- **Cost.** About the same as before: in the opening from 8000 to 8850 a picture took
  2.3 to 2.6 ms on average (5.3 at most) against main's 2.2 to 2.9 (15.7 at most) on the
  same route, run alongside other runs. Scenes differ more than builds do: a sail took
  0.9 to 1.7 ms, a battle-heavy stretch 3.3.

Measured as before (largest step's share of a tick's motion, 0.25 even; stray pixels a
picture). "Before" is the same build with `rotation=0,rigid=0,colors=0` for the sky shot
and the world map, the first prototype (aurora 3eb208a) for the others, and the build
before draws that did not move paired first for the typed text:

| Scene | Even (before, now) | Stray pixels (before, now) |
| --- | --- | --- |
| Opening sky shot, fading from white (6740-6768) | 0.60, 0.28 | 0.7, 0.7 |
| Opening, text typing out (6195-6224) | | 783, 12 |
| World map, sailing (14000-14048) | 0.38, 0.38 | 55, 55 |
| Battle, Noxus (15580-15628) | 0.91, 0.75 | 45, 45 |
| Battle start sweep (15080-15128) | 0.25, 0.25 | about 3000, 2883 |
| Hideout walk (2200-2248) | 0.38, 0.38 | 34, 34 |

Blend 0 stays pixel-identical to the tick. What still stepped at 30 after this pass:
texture coordinates the game rewrites each tick (Noxus's effects), flipbook animation,
and text, which appears a letter a tick. The next pass takes the first two.

### Texture coordinates and flipbooks (2026-11-15)

- **Measured first.** Noxus's vortex was taken for direct texture coordinates in the
  stream. It is not: of the paired position draws with coordinates in the stream, at most
  about 21 a tick move a little and about 51 step by a cell or more, anywhere in the
  opening, the s35 sail and its battles, and none of them is Noxus's. Noxus's draws are
  indexed: matched records whose TEX0 array (S16 with 8 fraction bits, stride 6, 5, 34
  and 66 entries) the game rewrites every tick, each coordinate by exactly one step
  (1/256).
- **Indexed coordinate arrays.** For each draw from an indexed TEX array, the replay
  keeps the array's bytes (arrays up to 256 KB) and the previous tick's. When the array at
  the same address and of the same size changed between ticks, the replay blends it
  element by element, the short way round a wrap; if any coordinate jumped by more than
  `texjump`, the whole array is shown as it is. So is an array that stepped a flipbook
  cell: every coordinate of a component moved by the same amount, at least half the span
  the array's coordinates cover (2026-12-07). Crescent Isle's shore water is four cells
  of one texture, a quarter apart, and the game moves to the next cell every 4 ticks (as
  on the console: Dolphin's frames change on the same ticks); blended, the picture
  between two cells showed half of each, a smear unlike either, once every 4 ticks. The blended array is pushed as 32-bit floats with
  the pipeline's attribute format overridden for that draw (`AttrArray::replayType`):
  blended back into 8-bit fixed point, a one-step change can only round to one of its
  ends, which left Noxus at 0.61.
- **Coordinates in the stream.** A paired position draw's direct texture coordinates
  are classed as the same, moved (blended, the short way round), stepped (every vertex
  moved by the same whole cell, half the draw's coordinate extent or more: a flipbook
  cell) or swapped (another texture bound: a flipbook of textures), and one that jumps
  by more than `texjump` is shown as it is. Texture identity is the renderer's
  content-shared texture handle, taken after the draw: the address of a `GXTexObj`'s
  data is no identity, since the game rebuilds its text glyphs at a new address every
  tick.
- **Most flipbooks are textures, not cells.** A flame or sparkle is a still quad with
  fixed coordinates, moved by its matrices, whose texture cycles (one effect cycles 6).
  Up to 84 draws a tick swap texture additively in the s35 battles; a flipbook stepped
  by coordinates is rare.
- **Cross-fade (experiment, `crossfade=1`, off by default).** A replay draws an
  additive (destination factor one) draw whose paired draw had another texture twice:
  this tick's texture weighted by the blend, the previous tick's by one minus it. The
  weight is a shader multiply on the draw's colour output (`DrawImmediateData::fade`,
  used by pipelines built with `ShaderConfig::fade`, which only exist with `crossfade=1`),
  and the previous textures are rebound for the second draw. Additive only, because a
  sum of two weighted additive draws is the blend of their pictures, and an alpha-blended
  or opaque draw drawn twice is not. Judged by eye in slowed 30 vs 120 clips: the
  opening's sparkles fade between frames instead of popping, and so does the smoke of
  Noxus's cast. The ship's engine jets and the spores in s35 count crossfades but look
  the same (their textures swap between near-identical frames). The opening's dark smoke
  is alpha-blended and stays at 30. No session reaches a torch or Daccat's island's fire,
  so fire is untested. Identical particle quads pair in draw order, so a cross-fade can
  fade one particle's frame into its neighbour's; that is why it stays off by default.
- **Cost.** No more than before: on the s35 sail paced from 15300 at 120 fps, a picture
  took 2.4 to 3.4 ms on average per 100 ticks (8.1 at most) against main's 2.9 to 3.8
  (12.8 at most), and 2.5 to 3.5 with `crossfade=1` (2,864 draws cross-faded in that
  stretch). 48,794 coordinate arrays were blended there.
- **`fixed=1` keeps `--fps` under `--fast`.** Full-speed scans with `--fps` now replay
  every tick at blend k/n, so a scan can measure the replay; without `fixed=1`, `--fast`
  still turns `--fps` off.

| Scene | Even (before, now) | Stray pixels (before, now) |
| --- | --- | --- |
| Battle, Noxus (15580-15628) | 0.75 (worst 1.00), 0.25 (worst 0.48) | 44.4, 44.4 |

Blend 0 stays pixel-identical to the tick (49 of 49 Noxus ticks), and `crossfade=1`
leaves the ticks themselves unchanged (48 of 48 opening ticks). Text still appears a letter a
tick, which is the game's typing speed.

### Bloom and outlines (2026-11-15)

`--bloom` and `--cel-shade`'s outlines are drawn outside the GX stream: at the scene's
first switch to a 2D projection (or before a frame-sized copy, or at `GXCopyDisp`),
`src/features/graphics/cel_shade.cpp` snapshots the scene's depth, normals or colour
with `aurora::gfx::resolve_pass` and pushes a custom draw (and, for the bloom, an encoder
task for the blur). A replay decodes only the stream, so until now `--fps` turned itself
off with either.

Now each pass marks its place in the kept stream (`aurora_replay_mark`, in the fork):
the mark drains the FIFO, so the kept bytes end exactly where the pass runs, and keeps
the callback and a copy of its payload (the perspective projection's depth row, the
only game state the pass reads). A replay decodes the stream up to each mark, calls the
callback, and carries on. The callback runs the same pass over the replay's own picture
(its own depth, normals and colour, so the lines and the glow follow the blended
geometry), skipped where the replay is in an offscreen pass. Both passes' snapshot rings
grew from 4 to 16 slots, since a tick now makes several frames. The stats line counts
the marks replayed.

Checked on the Mac at 120 with captures (`SKIES_FPS=fixed=1`) on the world map (s35 sail
14000-14048), Noxus's battle (15580-15628) and the Pirate Isle hideout (shop session
2200-2248, the field's display-list pass), and paced at real time on the s35 sail
(15300-15700):

| Scene | Even (no options, `--cel-shade`) | Stray pixels (no options, `--cel-shade`, `--bloom`) |
| --- | --- | --- |
| World map (14000-14048) | 0.38, 0.34 | 55, 57.5, 55.8 |
| Battle, Noxus (15580-15628) | 0.25, 0.25 | 44.4, 44.9, 53.9 |
| Hideout (2200-2248) | 0.26, 0.26 | 90.6, 102.9, 91.5 (both: 104.4) |

- **Blend 0:** with `--cel-shade` every picture is pixel-identical to its tick (392 of
  392). With `--bloom`, 4 of 392 differ by one pixel by one level on the world map, and
  in the hideout 31 of 196 differ by up to 10 pixels by up to 4 levels. That is the
  bloom itself, not the replay: two replays of the same tick at blend 0 differ from each
  other in 10 of 98 pairs by the same amounts.
- **Stray pixels** were mapped over the hideout run: the torches' flames, the save
  point's sparkles (flipbooks) and the sweeping deckhand's broom and arms. The outlines
  add about 12 a picture there, on limbs that swing further than a line's width in a
  tick. No line was left at the tick's place or drawn twice.
- **Cost:** each picture redraws the passes (1,199 a hundred ticks with one, 2,398 with
  both). A picture's own time before its present stayed 2.1 to 3.8 ms on average in
  every combination (5.7 at most), and all 399 pictures a hundred ticks were shown at
  real time with both on, on Endymion's M5 Pro.

## Lead, views and tasks (2026-11-15)

Steps 1 and 2 of [true-high-fps.md](true-high-fps.md): pictures ahead of the tick, and the
renderer pieces that moving the player and camera at the display's rate will need. Player
side: [`--fps-lead`](../fps.md#--fps-lead-pictures-ahead-of-the-tick).

### Lead

Each picture now has two parameters. **Motion** (matrices, positions, texture matrices)
can go past 1; **looks** (colours, fog, the cross-fade) stay in 0..1. `--fps` shows
picture k of n at motion = looks = k/n and the tick itself at the retrace. `--fps-lead`
replays the tick at once, at motion = lead + elapsed/tick (held below lead + (n-1)/n) and
looks = elapsed/tick, so with lead=1 a picture k/n into the tick shows
`current + k/n x (current - previous)`. `aurora_replay_draw_at(motion, looks)` takes both;
`aurora_replay_draw(blend)` is `draw_at(blend, blend)`. Turns (the slerped rotations)
extrapolate by angle; rigid fits by their fitted motion; plain lerps by the line. At
motion and looks both 1 the draw is the tick's own, exactly.

Pictures are scheduled from the tick's start (`vi.c`, show_due_lead_picture): one at a
time, each when its slot comes, a late one still shown rather than skipped, up to n. The
first is the tick itself (motion = lead), as soon as it is drawn.

### View markers

The game's camera call (`fn_8028BAEC`, in `src/engine/render/camera.c`) reports the
world-to-view matrix it loads (`skies_frame_rate_view`, then `aurora_replay_view`). Each
perspective draw after it is recorded as under that view; orthographic draws never are.
A tick on foot has one view; battles and some menus have several.

### Task markers

The scheduler's two loops (`fn_8022642C`, `fn_80226984` in `src/engine/task/task.c`) mark
each callback with its task (`skies_frame_rate_task`, `aurora_replay_task`), and a display
list called from `fn_80251F1C` is marked with the task that built it
(`fn_80251D80` notes which task began each list). So every draw knows which task drew it.
`SKIES_FPS=tasks=<ticks>` logs the tasks that drew; `hidetask=<callback>` leaves one task's
draws out of every picture (Vyse is `fn_80119FF4` on foot; a red piece of his
neckerchief rides along on another task).

Both markers are aurora subcommands in the stream (`GX_AURORA_REPLAY_VIEW`,
`GX_AURORA_REPLAY_TASK`), so the live tick and its replays read them in order with the
draws. A first version drained the FIFO at each marker instead, and that changed what the
live tick read from texture memory ([lessons](../lessons-learned.md)).

### Drawing under a supplied camera

A replay can put the draws under a view somewhere else: for each draw under view V, its
position and normal matrices (and the lights, which the game loads in view space) are
multiplied by `camera x inverse(V)`. `aurora_replay_set_camera` supplies the camera for
the tick's last view; `aurora_replay_move_task` moves one task's draws by a world-space matrix;
`aurora_replay_hide_task` leaves one out. With the camera set to the tick's own view, nothing
is moved, and the pictures are the tick's (checked with `viewtest=0`: equal to plain
`--fps` to GPU noise). `viewtest=<degrees>` turns the camera about its up axis to show it
working (the whole scene turns; the minimap stays).

### The tick camera out of paired draws (`camera=1`)

With `camera=1`, a paired draw's matrices are taken into world space (by the inverse of
its view) before they are blended, and put back under a camera blended on its own
(position by line, rotation by slerp). So the scene blends where it is, and the camera
where it is, rather than everything blended as the camera saw it. This is what a live
camera needs: the scene from the ticks, the camera from the step clock.

Two rules came from the first Mac run, where the world map's ship was drawn far behind
and its upper deck twice:

- A record whose positions are in the stream (GX_DIRECT: the CPU already moved them,
  under the view) is not taken into world space; its positions are. Only draws drawn
  with the identity have their positions taken to world space, since only there are they
  in view space.
- World data is kept relative to the tick's camera position (the anchor, worked in
  double), and the previous tick's is shifted to this tick's anchor. The world map's
  coordinates are large enough that a float world-space round trip moved the ship's
  edges by a fraction of a pixel (about 64,000 pixels a picture off by a level or more
  with `forceview=1`, which places every draw under its own view).

Results on the Mac after both fixes (sail 14000-14048 and battle 15580-15628, stray pixels
a picture as on [the player's page](../fps.md#what-it-costs-and-buys-measured); evenness
is the largest step's share of a tick, 0.25 even):

| run | sail strays | sail evenness (mean/worst) | battle strays |
|---|---|---|---|
| `--fps` | 1,487 | 0.32 / 0.48 | 2,625 |
| `--fps`, camera=1 | 1,621 | 0.31 / 0.36 | 2,865 |
| lead=1 | 1,837 | 0.33 / 0.48 | 9,130 |
| lead=1, camera=1 | 2,537 | 0.32 / 0.36 | 9,813 |
| lead=0.5, camera=1 | 1,690 | 0.32 / 0.36 | 3,622 |

- The ship is in its place under camera=1, with one upper deck. The worst step evens out
  (0.48 to 0.36): the camera's turn round the ship is now spread over the pictures.
- At sail tick 14028 the camera turns sharply in one tick; camera=1 and camera=0 then
  differ by up to 513,000 pixels, mostly clouds. Both look plausible and neither adds
  strays.
- At the battle start (15580) camera=1 leaves 150,000 stray pixels against 1.2 million
  (left out of the table, with 15579).
- `forceview=1` at blend 0 now differs from the tick by 325 pixels a picture, 2.3 of them
  by more than 8 levels (was about 64,000 and 890).
- The hidden tick equals main's (12 of 51 tick frames differ by one pixel, 3 to 4 levels,
  always the same pixel); the replay suite with no options is unchanged.
- Open: with `hidetask=fn_80119FF4` (Vyse) the hideout's two torch flames were drawn
  clipped and shifted in pictures 1 to 3 of ticks 2290 and 2291 (8,000 to 12,500 pixels),
  though those tick frames matched. Under load these torches can show another flipbook
  cell ([regress.md](../regress.md)), so it may be timing; not yet explained.

camera=1 stays off by default: it is what a live camera needs, not yet better for the
blend on its own.

### The step clock

`skies_frame_rate_step_clock()` gives the picture being made (step k of n, and its
motion), and `skies_frame_rate_before_picture` runs before each one, between ticks: the
place where step 3 will move the player and the camera.

## Open questions

- Cross-fading additive flipbooks: pair identical particle quads by their own history
  rather than draw order, then judge on fire (Daccat's island, a town torch) before
  turning it on by default.
- Screen effects that read the EFB (`fn_8024F2F0` copies) are redone in each replay.
  One that feeds on the previous frame's copy (a motion-blur trail) reads tick N-1's
  copy in every replay, because each replay starts from the tick's opening state, so it
  does not run four times as fast; it does stay a 30 fps trail. To check in a run.
