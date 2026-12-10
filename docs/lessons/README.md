# Lesson cases

The long cases behind [docs/lessons-learned.md](../lessons-learned.md), one hunt per
file: the symptom, the cause, how it was found (wrong turns included), the evidence and
the fix. The index keeps each case's rule and a one-line summary.

- [actor-slot-width.md](actor-slot-width.md): the ladder crash at fn_80113AF0 (actor
  +0xE8 read as 8 bytes), the `heap` check's sweep, and the macro blind spot in libclang.
- [align-by-content.md](align-by-content.md): a pose or effect "difference" that was a
  frame offset (Vyse on the deck at 11450, the opening explosion at 4270-4320).
- [android-bring-up.md](android-bring-up.md): the first install on an Android handheld
  (Odin 2 Portal): bionic's API levels, the disc folder, touch and scale in the launcher.
- [argb-colour-producers.md](argb-colour-producers.md): colours built as bytes and read
  as 0xAARRGGBB words, fixed producer by producer in four rounds.
- [aurora-texture-copy.md](aurora-texture-copy.md): the battle-intro swirl, aurora's
  stretched EFB copy against the console's one-to-one copy.
- [battle-rng-divergence.md](battle-rng-divergence.md): fn_8002EB4C's halfword order,
  found by diffing the RNG streams with Dolphin (JIT branch following, the chain check,
  call #163, camera mode 11).
- [boss-intro-load-lag.md](boss-intro-load-lag.md): the Antonio intro 3 frames late,
  from disc-read turnaround under `--fast`.
- [byte-order-sweep.md](byte-order-sweep.md): the seven byte-order bugs after
  fn_8002EB4C, the parallel triage, and the `endian` check.
- [dolphin-unseen-stops.md](dolphin-unseen-stops.md): breakpoint stops the Dolphin AI
  build never announced (a stop inside a status read's PauseAndLock, "paused" before the
  report, a relabelled event, JIT blocks without checks), the `breakcheck` stress test,
  and the step-off hang it found.
- [fps-pairing-round2.md](fps-pairing-round2.md): the second round of --fps 60 flicker
  in the landing clips: digits, cuts, an effect strip, fountain sheets, the title's sliding
  boxes and a shop sign, each a pair that looked alike but was not.
- [god-rays-and-real-clouds.md](god-rays-and-real-clouds.md): telling the sky from the
  scenery (the frame's first quad, backdrops by bounding sphere, depth ranges inside
  recorded lists), the Dark Rift's axes and fog sprites, and checking a match's score.
- [layout-transforms-guest-addresses.md](layout-transforms-guest-addresses.md): the
  actor record's guest-address slots (decision 0014): the object solve, the slot table
  mined from the overrides, 525 functions reached only through data, four model-tree units.
- [layout-transforms-task-views.md](layout-transforms-task-views.md): generating the task
  header views (decision 0014): the points-to solve that joined everything, the kind
  solve, ten menu units reading the wrong slot, and IR rather than instructions.
- [live-battle-stalls.md](live-battle-stalls.md): two reactions waiting for each other,
  a swing effect waiting for a reaction that never came, and a finisher replayed in a
  scene from a staggered swing's record, in the live battles.
- [morph-target-write-after-free.md](morph-target-write-after-free.md): an ASan
  write into a freed actor at 9246, fn_8015DC8C handed its own morph target.
- [paced-load-music-gap.md](paced-load-music-gap.md): the battle music's gap at a battle
  start, the virtual clock 0.6 s ahead inside one load frame under `--pace`.
- [pathfinding-collision.md](pathfinding-collision.md): `walkto`'s first map stopping at
  Pirate Isle's bridge (the floor query's first-hit answer), the collision state read as
  the pointer to it, and a shortened path that left the road for the boardwalk above it.
- [pointer-narrowing-triage.md](pointer-narrowing-triage.md): all 166 casts between a
  pointer and a narrower integer, read site by site (one more real one, in the ship
  battle camera), and the harmless ones marked so the warning only shows new casts.
- [retail-format-missing-argument.md](retail-format-missing-argument.md): fn_800C24CC's
  "%sa%03da.ect" without its argument, and retail's r6 = 0x63.
- [save-image-byte-order.md](save-image-byte-order.md): the save image's width map,
  checked against Dolphin's memory.
- [save-load-placement.md](save-load-placement.md): after a load the scene script places
  the player, in the red save room on Alfonso's ship.
- [stream-refill-judder.md](stream-refill-judder.md): the staff roll's once-a-second
  judder, status polls that moved the `--fast` clock during a stream refill, and the
  title screen against Dolphin.
- [stuck-dolphin-processes.md](stuck-dolphin-processes.md): Dolphins stuck on the stop
  dialog, orphaned port runs, `oracle.py launch`/`stop` and `run.py`.
- [task-header-views.md](task-header-views.md): `pad_0c[0xc]` after an 8-byte pointer
  moves the flags; the two-width libclang pass; the battle teardown that never killed
  its tasks.
- [task-slot-offsets.md](task-slot-offsets.md): task slot 0 read at retail +0x24
  (fn_80099F28 and 24 more), and the card menu's slot 1 taken for slot 0.
- [strip-scroll-byte-order.md](strip-scroll-byte-order.md): Electrum's ground swirl drew as streaks because fn_80230920 added a host-order step to big-endian strip texture units.
- [texture-scroll-slot-after-free.md](texture-scroll-slot-after-free.md): an ASan
  use-after-poison at ~30954, a texture-scroll slot pointing into a freed model file.
- [variadic-arguments-arm64.md](variadic-arguments-arm64.md): fn_802182F4 and
  fn_80157530, and why Apple arm64 passes variadic arguments differently.
- [waypoint-pilot-s35.md](waypoint-pilot-s35.md): the route pilot's first whole session
  (s35, title to the first ship battle through the Dark Rift): twelve failures and fixes,
  from a dialog pointer the draw clears to a ship that climbs only while it flies.
- [world-map-ship-nan.md](world-map-ship-nan.md): the Little Jack missing on the world
  map, a NaN sway from a mis-laid ship table.
