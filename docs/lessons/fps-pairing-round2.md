# --fps 60: the second round of pairing faults (2026-12-08)

The landing clips (field walk, dusk on the world map, boot intro, title and load menu, a
live battle, roaming enemies) were stepped through picture by picture after the first
round of pairing fixes ([lessons-learned.md](../lessons-learned.md#host-runtime-and-aurora),
"A greedy match must go nearest-first"). Every fault below was in a picture between two
ticks (`<tick>_1`); the tick pictures were right. Each was found by the motion-compensated
blink scan (pixels far from both neighbouring pictures once the neighbours' motion is taken
out), cropped, and read by eye beside its neighbours, then explained with a `debug=3` dump of
the one tick (`SKIES_FPS=debug=3,debugfrom=<t-1>,debugto=<t>`) and, where the dump did not
say which pair was wrong, by turning tunables off one at a time on that picture.

The common thread: the pairing took the nearest partner it could find, and in each case
the nearest was another thing that happened to look alike (a digit, a tile, a strip, a
sheet) or was alike only in shape. A pair has to agree on what it draws, and where the
motion is ambiguous, the picture between ticks has to show the tick as it is.

## Cases

- **Parapet slabs and the world map's scenery (field walk 4690-4801, the clip's 3-4 s; dusk
  on the world map, session 23, the clip's 11-17 s).** A wall-top slab repeated along
  Nasrad's upper plaza, and on the world map hanging roots, drifting rocks and far islands:
  stretches of alike quads. The runs lined them up one or two quads off wherever the
  camera's turn culled some ahead of them, and each was drawn half way to its neighbour.
  Scenery that stood still in the world now pairs first and exactly: a draw in view space
  under a view the previous tick had pairs with the previous draw of its key whose every
  vertex, after the camera's move, lies within `stillworldtol` of its own (`stillworld`).
- **Fogged black (field walk, 4661_1).** A material new this tick took the previous record
  (a matrix and colour set) of another texture whose fog was another colour, and every strip
  drawn under it was fogged dark half way. Records with the same matrices now pair by their
  textures first, then by colour; a record paired with other textures shows its colours and
  fog as the tick has them, and a fog colour that switches takes its range with it.
- **Digits (live battle, session 35).** SP 16 to 17 drew 6 and 7 on top of each other at
  12884_1; HP 1953 to 325 slid the 3 and the 5 across their neighbours at 13140_1, and a
  damage number lost digits at 13182_1. Screen-space draws (positions sent already on the
  640x480 screen, view -1) paired with any draw of the same shape: a quad of another glyph.
  Now a screen-space draw pairs only with a screen-space draw of the same glyph (texture
  coordinates and texture) at most 32 units away (`screenpairs`, `screenjump`), and one that
  moved keeps its pair only when its glyph is unique in both ticks or a neighbour in the draw
  order moved the same way with it. A number that changed draws as its tick has it.
- **Camera cuts the rejected-pair count missed (live battle).** 13028 and 13030 cut to
  another view of the same deck: enough draws stayed near alike ones that the fraction
  turned away stayed under `cutfraction`, and 13030_1 showed a third view between the two.
  The camera's turn tells: 135 and 42 degrees after none. A view that turns more than 20
  degrees in a tick and three times the last tick's, or more than 30 degrees at all, is a cut
  (`cutturn`, `cutturnratio`, `cutturnmax`). The 30 came from the roaming clip's battle
  start (session 31, 1249_1): the camera spins round Vyse gathering from 1 to 32 degrees a
  tick (each tick about 1.6 times the last, under the ratio), and at 32 the deck's slabs
  paired with others and lay tilted. Walking turns at most 16.5 degrees a tick and battle
  sweeps 17.7, never three times the tick before (measured over the field walk and the
  battle).
- **A dark red shard (live battle, 13138_1).** A five-stage strip of an effect paired with an
  additive spark of the same shape. Pairs must now agree on the number of TEV stages and
  additive blending (`samematerial`).
- **Fountain jet (Nasrad, session 30, 5131_1 and 5132_1).** The jet is sheets of one shape at
  one place, a texture each; every distance ties and the passes paired each sheet with
  another layer's, which `stillworld=0` (the still-in-the-world pass off) made go away.
  Neither swapping crossed textures (`texswap`) nor preferring the same texture or vertex
  colours fixed it alone: the tie was among sheets of the same look too. The still pass now
  takes up to 8 candidates within its tolerance, prefers the same textures and vertex
  colours, and among near ties keeps the draw-order offset its last pair used.
- **Title and load menu (4856_1, 5419_1, 5428_1, 5433_1).** The load box closing, the save
  slot bars sliding and the "completed" window opening each tore: the middle of a box drawn
  part way back while its end piece sat at the tick's place with a dark seam between. The
  box is a row of alike 32-unit tiles that slid 110 units in a tick (5433): too far for the
  end pieces (one of a kind) to pair, so they were drawn as the tick has them, but each tile
  found another tile 8.6 units off and every neighbour agreed, so the neighbour check kept
  them all. The tell is in the draw order: the previous tick's draw at the same place in the
  order is the same glyph and too far to pair. Such a tile is now drawn as its tick has it.
  The "completed" window (5428) is a grid of five glyphs a column moving 145 units, whose
  corners paired with the next column's; the same check catches it.
  The save slot bar at 4856 slipped past that check: the previous tick's draws stood 282
  places earlier in the order, so the draw at the same place was something else, and the
  bar's 32-unit body tiles paired 14 units one way while its 64-unit edge tiles paired 18 the
  other (the bar moved 50). Its end pieces had gone unpaired though the previous tick had
  their glyphs; a moved tile with such a draw within 8 places of it in the order is now drawn
  as its tick has it too.
  Those two rules then tore the save list as it scrolled (5222_1): a box's first tile moved
  with the list and the rest of its row was drawn where the tick has it. One draw fewer
  before the list put every slot box one place later in the order, so the draw at the same
  place was the box's own previous first tile, 60 units off. A run of alike tiles whose
  every tile pairs one run of the previous tick's, the two runs' ends agreeing and every tile
  moved the same, is a shift of the order, not aliasing, and keeps its pairs. The first cut
  of that exception let a single draw count as a run, and a slot name's letters (4875_1,
  "Grand Fortress Gate" drawn "Grand Fp t ess Gae") each paired with another letter: one
  draw's ends agree with any partner. A run now needs two tiles or more, and the draw just
  before or after it must have paired the same number of places on, which is what an order
  shift looks like.
  Two more tears in the same scroll: at 5223_1 a slot new at the top of the list (its tiles
  alike to the previous tick's, all of which had paired) counted as a stray, and the
  portraits beside it in the order were drawn as the tick has them while their faces (one of
  a kind, so kept) slid: a face half way inside its frame. A stray now needs a previous draw
  of its look that nothing took, within four jumps, and pieces drawn on top of each other
  (face, frame, shadow) go to the tick's place together. At 5226_1 a slot left the bottom of
  the list and the order lost 74 draws: every piece paired 74 places on, 18 units off, and the
  same-place check, finding the next slot's like piece there, dropped the slot's tab and end
  pieces while its tiles slid ("#0 6"). The scroll's own history settles it: a draw that moved
  as its partner moved the tick before (within a unit) is carried on by its motion and keeps
  its pair. Aliasing has no such history, since its pairs are new each tick or were drawn as
  the tick had them. The `debug=3` log now names each screen-space draw these rules put back
  at the tick's place, and the rule that did.
- **Vyse turning round (Grand Fortress walkway, session 31, 4403_1).** In the roaming clip
  Vyse vanished for a picture but for one sleeve. He turned to face the camera in one tick;
  every strip paired with itself (the pairing was right), but the strips swapped sides of
  his body, 6 to 8 units across a body 4 wide, and drawn half way each lay on the turning
  axis: the body squashed flat, edge on. A first rule (strips that moved further than the
  window of draws round them stands apart) caught it but also fired on 4% of ticks, on far
  soldiers swinging their arms, which would have drawn parts of a body at the tick's pose
  and the rest half way. The rule kept fits a rotation instead: over each window of 25
  draws in the order, the best rotation of the previous centres (the camera's move taken
  out) onto the current ones, by Horn's method as `fit_rigid` uses for one draw. Vyse's
  windows turned 175 to 180 degrees leaving a tenth of their spread; a turn over 100 degrees
  that leaves under half is drawn as the tick has it (`snapturn`). On the walkway replay it
  fires on 2% of ticks (enemies that turn round on their patrol, a save point's ring).
- **A shop sign's panel (Nasrad, 5020_1).** A small brown square hung on a wall between two
  shop signs. The panel (4 vertices, 5 across) was new in view; its true partner did not
  exist, and the last pass took the nearest of its shape, another sign's panel 105 units
  away: inside `jumprel` (half of its 320 from the camera, allowed because a turning camera
  sweeps things that far), though with the camera's 8-degree turn taken out it was 145 off.
  `pairs.py` (a rigid fit of the tick's pairs, listing the ones that disagree) found it as the
  only pair with a residual over 2. Where the camera's move is known, a pair the nearest
  found after the runs must now lie within 0.15 of its distance from the camera or 8 times
  its size (`worldjump`, `worldjumpradius`), as drawn or with the move taken out.
- **A ship's cabin drawn as a skewed panel (Nasrad's harbour, session 30, 6107_1).** Found
  after the landing clips, stepping through gameplay stretches from the saves. A docked
  ship drifted 3 units a tick with the camera still; at 6107_1 its cabin at the left edge
  was a flat panel leaning out of the hull, whole again at 6107_2. Main before this round
  showed the same picture, so the fault was older than these fixes. `pairs.py` listed the
  cabin's faces (draws 902 to 906, one key: four vertices, one set of texture coordinates)
  as each paired with itself by index but 11 to 16 units off, where the previous draw one
  place earlier had moved the hull's 3 units to within 0.3. One face had come into view at 902 and moved the rest one
  place on; the run that grew forward from the hull's draws before it went on through, since
  the keys still agreed one place off, and each face was drawn half way to its neighbour.
  Keys cannot tell where in a stretch of alike draws one was inserted; the motion can. A
  run now checks each pair it grows against its last pair's motion (the camera's move taken
  out): one off by more than half its size, where skipping one or two draws in either tick
  gives two pairs in a row that move with the run (within a quarter of the miss), skips
  (`runmotion`). Each of the cabin's faces now pairs with the face it was, and the new one
  is drawn as the tick has it. The debug log
  (`debug=1` or more) names each such skip ("run realigned at draw ...").
- **Aika in pieces as a battle camera pulled back (session 35's random battle, 12392_1).**
  Found in the gameplay stretches. The camera drew back 20 units in the tick; as drawn, Aika's
  strips stood 20 to 40 units from their last places, half her distance from the camera, and
  `draw_close_enough` (a fixed jump plus half the distance) turned some away and kept others.
  The picture between ticks drew her half at her last place and half at this one, with a
  piece of the wall behind her across the corner as a pale wedge. With the camera's move taken
  out, every strip stood about a unit from where it was. A pair is now near enough as drawn
  or with the camera's move taken out (`farcamera`); the cut test still counts a pair as too
  far as drawn, so a real cut is still a cut.
- **Seam cracks on skinned characters and the flyby's sails (Fina, live battle 12383_1 and
  12388_1; Vyse, field walk 5032_1 and 5037_1; the title intro's ship, 1243_1 to 1276_1).**
  Reported from the landing clips' step-through. A thin light or dark line ran across Fina's
  dress, arms and back, across Vyse's sleeve under its red band, and along the seams of the
  flyby ship's sails and flag, only in pictures between ticks. A model's strips that each
  moved as a rigid body turn along their own screw (`fit_rigid`); strips that bend with the
  skin share vertices along a seam, and two strips with different turns put a shared vertex
  in two places half way. With `rigid=0` the cracks went, which named the rule. Each tick, the
  vertices of paired view-space draws that sit within 0.002 of another draw's in both ticks
  are found by a grid; where a rigid draw's half-way position for one of them lies further
  from its neighbour's than the two copies lie apart in either tick (plus a ten-thousandth of
  the distance, about a tenth of a pixel), the rigid draws on both sides blend straight, and
  the check runs again until nothing changes (`settle_seams`, `seams`). Straight blending
  keeps a shared vertex shared. The first cut allowed a fixed 0.004 and left one hairline:
  the flyby's sail at 1243_1, 3.5 units from the camera, where 0.004 is a pixel and a half.
  Logging the rigid draws' seams on that picture (after a bisection of draw indices with
  rigid turned off had narrowed it to draws 0 to 600) showed seams parting by 0.003 to 0.004. About 200 draws a tick give up the turn in a busy scene; scenery that
  stands still is unaffected (still pairs are not rigid).
- **The save point's anchor between ticks (Port Britain, roaming clip, 862_1).** Reported
  from the landing clips' step-through: the anchor was drawn lower and further left than in
  861_2 and 862_2, its blue ground glow missing, a stray cyan arc across it. Turning tunables
  off one at a time on that picture, `stillworld=0` mended it. Diffing the `debug=3` dumps of
  both runs tick by tick found the save point's rings (one key, 34 vertices, drawn twice at
  each of two sizes at one centre) paired with the other size's ring (largest vertex miss 8.8
  against 0.6) only where the still-world pass ran. That pass had taken the scenery drawn
  before the save point, and 16 draws just come into view sat between them. The runs that
  would have carried the order across started from each still pair with a length of one,
  never reached the four pairs a run needs before it may pick up again past inserted draws,
  and stopped; the nearest pairs then took the rings by their centres, which are the same for
  both sizes. A run now counts the pairs in a row it ends, whichever pass took them
  (`runfromstill`), so the still scenery's run picks up again past the new draws and pairs the
  save point in draw order. 862_1 now lies between its neighbours and matches the
  `stillworld=0` picture but for 493 pixels.
- **The title's "Loading completed." window jumping as it slid (title load menu, 5428_1 to
  5430_1), a regression of `runfromstill`.** Reported from the clips' step-through after the
  save point's fix went out: as the window slid up, its ruled lines jumped about 18 pixels
  every other picture, with a dark bar near its right edge; v7 was steady there. The
  window's lines are alike quads a line apart. Turning tunables off one at a time on that
  stretch, `runfromstill=0` mended it. The still menu behind the window paired in the
  still passes; counted toward a run, those pairs carried the run on into the window, and once
  it was four long it picked up again past the window's new lines, pairing each line with the
  next.
  Runs now count still pairs only among world draws, and a run picks up again only among
  draws of its own kind (world or screen); 5427_2 to 5430_1 are steady again and the save
  point's 862_1 keeps its fix.
- **The moth's shadow missing in the ship battle (session 35, 31322_1), a regression of
  `seams`.** Found stepping through the ship stretch on the build with the seam fix: the
  moth's soft shadow on the deck was gone from the picture between ticks and back at
  31322_2; `seams=0` and the build before showed it. The `debug=3` log of that picture
  listed 1131 strips blended straight, most of them the deck and the sky, all turned 6.2
  degrees: the camera's turn in that tick (the ship battle draws its scenery in view space).
  Each strip had its own rigid fit, and neighbouring fits differ by their rounding, so a
  hundred to a thousand units out their half-way places for a shared vertex parted by 0.04 to
  1.3, enough for the seam rule. A straight blend's chord passes nearer the camera than the
  arc, so the deck blended straight rose over the shadow drawn on it. A bisection by draw
  index (keeping one range rigid at a time) restored the shadow with either of the deck's
  ranges kept rigid, 0 to 46 or 47 to 202. A draw that stood still in the world now takes
  the camera's move as its turn (`camera_screw`, `camerascrew`), the same for every such
  draw, so still scenery's seams agree and nothing blends straight for them: 323 strips blend
  straight in that tick, not 1131, and the shadow is back.
- **Aika's hand floating without its forearm as she swung into her attack (session 35's
  live battle, 12422_1 and eight more: 12452, 12512, 12542, 12711, 12741, 12831, 12894,
  12924).** Reported from the clips' step-through; already in v7. Turning tunables off one
  at a time, `snapturn=0` mended it. The `debug=3` log showed a window of 25 draws snapped as
  a model turned round (108 degrees, a quarter of the spread left), 1116 to 1155. Logging
  every draw's place before and now showed three things: 1116 to 1123 were another model's,
  standing still, which the window had reached into; 1124 to 1155 were Aika's arm, which had
  swung round at the shoulder, a body of its own 1.1 across; and her body, in other runs of
  the draw order (1244 to 1292, 1332 to 1353), had moved two units without that turn. The arm
  was drawn as the tick has it and the body half way, and her body stood in front of her
  forearm. A window now snaps only the draws its turn explains; it takes in draws elsewhere in
  the order that lie where it lies and turned with it (a model's strips come in runs by
  material); and where draws that moved but did not turn with it lie round it (within two
  and a half times its reach, a quarter as many as its own), it is a limb and blends
  (`snapjoin`). Aika's arm now blends with her body, as with `snapturn=0`, and Vyse turning
  round on the walkway (roaming, 4403) still snaps.

## Traps on the way

- **Captured pictures went missing and shifted every label.** A capture run without
  `SKIES_FPS=fixed=1` makes its pictures on time like play does, and drops the ones that are
  late; with three runs at once most in-betweens went (830 of 1792), and even alone one went
  missing in a field walk. The encoder numbers pictures in order, so every label after a gap
  was a tick off, and a debug run of "5019" showed a different picture from the clip's
  5019_1. Capture with `fixed=1` (every picture at blend k/n), and count the pictures before
  encoding.
- **A debug run's state must start where the clip's did.** The walk replay paced from
  another tick (`--pace-from 4985` against the clip's 4645) reached the same tick with
  another picture; start debug runs from the clip's own `--pace-from`.
- **The rejected-pair fraction is not a cut detector on its own** when the new view shows the
  same kind of things (a deck from the other side): most draws find an alike partner.

## Verification

Each landing clip was rendered again on the final build with `SKIES_FPS=fixed=1` and stepped
through: every picture between ticks that the motion-compensated scan flagged (the top 16 to
32 per clip, deduplicated within 4 ticks) beside its neighbours, every case above, and the
save list's scroll picture by picture (5160-5167, 5190-5197, 5220-5231). Field walk
4650-5545, title and load menu 4201-5450, live battle 12300-13199, dusk 21615-22399, intro
940-1340, roaming 836-1257 and 4276-4880: no tear left. What the scan still flags is
motion: weapon swings, leaves and sparks that move far in a tick, boxes that slide too far to
pair and so show the tick's pose, and camera cuts. A starburst's rays, drawn afresh each tick,
change between ticks as they do at 30. (This pass called the save point's change "as at 30"
too; the clips thread's closer look found the mispaired rings above.)

The first fixes for the title's boxes tore the save list as it scrolled (5222, then 5223 and
5226 under the next fixes): each rule was checked on the whole menu, not only on the picture
it was made for, and each regression went into the rules above.

After the three faults above, the final build was checked again picture by picture at every
moment listed in this file: the flyby 1238-1281 (no hairline at 1243), the intro 982-1059,
the walk 4659-5132 (Vyse's sleeve at 5032 and 5037), the live battle 12379-12390 (Fina's
seams), all nine of Aika's swings (12422 to 12924, her forearm whole in each picture
between ticks) and 12882-13183, the title and load menu 4854-5434 (the save list's scroll
and the sliding window), the roaming clip's save point 858-864, 1247-1251 and Vyse's turn at
4401-4404 (still drawn as the tick has it, whole), the dusk clip's five stretches, and the
ship battle 31318-31323 (the moth's shadow in every picture).

Before and after stills and slowed clips of each case: build/flicker-round2 on the Mac, and
the blog repository's review/flicker-round2 on branch claude/project-thread-xjon1x.
