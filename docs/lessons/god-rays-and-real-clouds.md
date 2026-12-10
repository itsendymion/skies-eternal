# God rays and real clouds: the sky passes

The cases from building `--god-rays` ([god-rays.md](../god-rays.md)) and `--real-clouds`
([real-clouds.md](../real-clouds.md)) on their branches (`claude/project-thread-kt34sc`,
`claude/project-thread-mknp2g`, 2026-11-05 to 11-12), brought over with the features on
2026-11-24. Frame numbers are those runs'; commit ids are the branches'. How the game
draws its sky is in [docs/game/skies.md](../game/skies.md).

- **Check a match's score before believing its offset, and look at the frames.** For
  `--god-rays`, a phase correlation of the world map's top rows during a left turn
  (Mid Ocean save, frames 2344-2364) reported a cloud shift of 0 while a far object
  crossed 158 px every 2 frames, so the sky looked camera-locked and fd73858 tied the
  sun to the camera's heading. The correlation's peak was 0.02 (noise; a real match
  scores near 1), and frames 2256 and 2288 plainly show different clouds: the sky
  turns. In play the sun then slid across sky and scenery whenever the camera swung,
  which Endymion saw in the replays. Tracking a 96 px patch by normalized
  cross-correlation (scores 0.93-1.00) showed the world-fixed sun and the clouds just
  below it moving together within 5 px a step (about 155 px). Report the score with
  the offset, discard weak matches, and check a surprising result by eye.
- **Take a per-frame estimate from the median of its samples, not the extreme.** With
  `--god-rays`, the telescope cutscene ("...A ship!", pad29 replay frames 21800-22100)
  blinked its shafts off with no camera motion: the mean brightness of the ray region
  fell from about 210 to 130 on 14 of 76 frames. The sun's trace held still (uv 0.407,
  -0.014, strength 1.00), so the sky test was failing. Debug view 3 put the lens's sky
  at 0.0039 of far and the sea at 0.0275 on every frame; `find_band` took the farthest
  of its column samples, and on the bad frames one column's first blue hit was sea (as
  the black vignette swayed over the top rows), which moved the band 0.4-2.2x off the
  sky. The median of the 16 columns' first blue hits: 0 of 76 frames dropped, world map
  within 2.4 mean levels, field frames identical.
- **Set GX state on every draw when the field may be recording it.** With
  `--real-clouds`, loading the sky at the far plane only when a draw's sky-ness changed
  erased the world map's cliffs: debug view 7 (the game with its backdrops moved, no
  clouds) showed the dome's flat blue where the arch stood, and the sky mask called the
  cliffs sky. The field records most draws into display lists and replays them sorted
  (deferred_replay_sorted replaying fn_801D184C's lists through GXCallDisplayList), so the
  far-plane viewport written during a sky draw landed inside a list and carried into
  the scenery replayed after it. The full draw sequence (`SKIES_REAL_CLOUDS_MTX_TRACE`
  with `_ALL`) showed the replays (`v0 < fn_802A8AE4 < deferred_replay_sorted`) between the two
  batches of sky draws. Loading the range on every draw fixed it; the flag-off frames
  stayed pixel-identical.
- **Find what writes a depth before assuming it is the clear.** The world map's open
  sky read 1.2e-5 under reversed Z, not the far plane's 0, so backdrops moved to the far
  plane failed the depth test and left black. The copy-clear depth was the default
  0xFFFFFF (a GXSetCopyClear adapter logged it); moving the backdrops to depth 0.9995
  instead read back exactly 0.0005, so the depth path worked and something drew before
  them. The frame's first draw is a full-screen 2D quad (primitive_coloured_strip_2d, then fn_80290A60,
  from the main loop) that writes depth just short of far. With `--real-clouds` that
  quad goes to the far plane too ([docs/game/skies.md](../game/skies.md)).
- **A drawing path is not a kind of object.** chunk_cpu_draw_model_plain draws the world map's and
  Crescent Isle's sky models, and treating its draws as sky worked there; in the
  telescope cutscene (pad29 frame 21950) it also draws the Valuan ship, and the clouds
  went over the ship. Its bounding sphere told them apart: the camera is well inside
  every sky model's (centre within 0.03-0.27 of the radius) and outside the ship's
  parts (100 units away, radius 2-15). A Crescent Isle tree near the camera came within
  0.75 of its radius, hence "well inside" (half the radius).
- **Latch a scene's axes from its steady frames, not its first.** With `--real-clouds`
  the Dark Rift (route 122, Endymion's "Dark Rift Entrance" save) showed a flat dark sky
  and no clouds. The god rays latched world up once, when light 0 moved: the field's
  first frame (2219) loaded the light under a passing matrix whose rows took world -z to
  view up (0.98), and every later frame's took +y (1.00), so the clouds measured height
  along z (the trace's "height -1417.5" for a camera at y 161.9). The light also stands
  straight overhead there (world (0, 1048576, 0)), so it has no heading for the virtual
  sun. Up now changes only after 30 level frames agree, an overhead light takes the next
  world axis as its heading, and the route's base height waits for a frame that draws a
  backdrop (the Rift's first frames put the camera at the origin).
- **A 2D switch is not the end of the 3D scene.** With up fixed, the Rift still showed no
  clouds and no debug view: `SKIES_CEL_TRACE_FRAME=2790` showed the frame's only switch
  to 2D was the frame-start quad (primitive_coloured_strip_2d), made before any 3D because the last
  frame ended in perspective, and the Rift's 3D never switches back. The post pass ran
  on an empty scene and the field drew over it. The cel pass now counts a frame as 3D
  only once something draws under perspective (`skies_cel_shade_draw`), so the Rift's
  post pass runs at GXCopyDisp.
- **Translucent sprites can write depth over their whole quad.** The Rift's banks of
  fog sprites (format-0 quads from primitive_textured_strip_3d for effect_draw_textured_strip) and its blended field
  models write depth where they are clear, so the clouds stopped at their squares and
  left a black staircase (debug view 2 called those squares near scenery). Holding
  their depth writes off (the `soft` tunable, GXSetZMode's adapter) let the clouds
  through; the first try, every blended draw, erased the ship, which draws blended too.
- **A pass drawn again between ticks needs the picture's camera, not the tick's.** On
  main (2026-11-24) the clouds marked the tick's stream so each `--fps 120` picture marched
  them again, but from the tick's camera: in a camera swing on the world map the pictures
  between ticks barely changed (mean difference 0.03 between pictures) and everything
  jumped at the tick (0.33), while without the flag, or with `--god-rays` alone, motion
  spread evenly (0.30 each). The clouds cover most of a world-map frame, so the scenery
  under them moving smoothly did not show. Each replay now blends the camera between the
  last two ticks' by the picture's motion (`place_camera`), as aurora blends the scene's.
