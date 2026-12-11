# Milestone 3 plan: data handling, sound, and playing on

Status: accepted by the owner on 2026-10-07, with the answers in section 4.

Milestone 2 ([close-out](milestone-2-closeout.md)) ended with the game playing from New
Game to the world map on macOS, matching Dolphin, and silent. Most of its fixes were
overrides written by hand for mechanical data-layout problems: 2,828 of them. Milestone 3
first changes how the port handles data, so the rest of the game can be reached with far
fewer hand-written overrides, then plays on to the end of the first dungeon with sound.
macOS comes first, because it is where the game is tested; Windows and Android keep
building in CI, and their device runs wait until the end.

## 1. Goal and exit criteria

Milestone 3 is done when all of these hold:

1. **Layout-driven transforms (decision 0014).** The mechanical override classes are
   generated: task slot views, guest-address slots in retail-layout records, 32-bit
   allocation sizes and declarative converters for the disc formats. ~~At least half of
   the overrides in those classes are retired~~, the routes still match, and a new unit in
   a covered class needs no override. *Amended 2026-10-07 with the owner:* 317 overrides
   retired (the task header, the actor record family, script records and resource
   entries); the rest of the mechanical overrides also retype words and prototypes or
   choose heap layouts by hand, and retire a few at a time. They are retired when a new
   scene touches their family, not before the gameplay work.
2. **Sound.** The game plays audible music, effects and streams through the host DSP
   (the audio thread's work, decision 0006 and its successor), with the Dreamcast
   soundtrack as an option (decision 0018).
3. **Further in the game.** A route goes from New Game (or a checkpoint save) to the end of
   Shrine Island, the first dungeon, and its boss, compared with Dolphin scene by scene
   with seeds matched. ASan runs clean the whole way.
4. **Other platforms stay buildable.** Windows x64, Android arm64 and Linux x64 build in
   CI after every feature that touches platform code, and host-specific code stays behind
   the platform and bridge layers, so the later device work is fixing builds and devices,
   not untangling the game. Running on a Windows machine and an Android device is the
   last item of the milestone, or moves to milestone 4 if it would hold the rest up.
5. **True save anywhere.** A save made anywhere loads with the player where they stood,
   with the camera, lighting and triggers right, on scenes where retail's own load
   would put them elsewhere.

Not in scope: owning the game code (plan section 9 of milestone 2, decision 0007), which
waits until the transforms have settled; widescreen and other enhancements; release
packaging.

## 2. Order of work

1. **Decision 0014 migration.** The data-table and view classes the layout checks already
   understand become transforms in `tools/port/transforms.py`, checked against the
   existing overrides: a generated unit must compile to the same behaviour as the override
   it replaces, verified by the routes. Retire overrides class by class.
2. **Timing under `--fast`.** A decision amending 0015 gives the game's frame work virtual
   CPU time, so DVD completions are seen when the console would see them (the Antonio
   intro's 3 frames, [case](lessons/boss-intro-load-lag.md)). *Deferred 2026-10-07:* a
   per-frame budget for completions changes no request frame; the cause is frame pacing
   during AKLZ decoding, and a CPU cost model would move every scene, so it waits until
   the routes are re-compared with Dolphin for another reason. The intro is 2 frames off.
3. **Hazard sweeps** found during milestone 2. Done 2026-10-08: the overrides with
   CodeWarrior's `#pragma fp_contract on` (75, rewritten), the callers of fn_801CAD3C
   (121 scanned, 2 short stack records fixed), and the narrow results (60 declarations
   fixed, now checked). Left: the four `heap` known bugs, all in the `modlight` object
   (fn_800C6310), which no route reaches yet; fix them with the scene that first uses it.
4. **Play on**, using checkpoint saves: Pirate Isle, then Shrine Island and its boss,
   fixing what the new scenes break and comparing each with Dolphin. The world map's
   missing cloud wall is fixed (the storm objects' lights; see lessons-learned).
5. **True save anywhere.**
6. **Windows and Android device runs**, last, when the owner has the devices to test on.

Sound runs alongside, in its own thread and worktree.

## 3. Ways of working (kept from milestone 2)

- Dolphin is the oracle: compare every new scene with it before calling it right.
- Debug tooling is part of the work: add what makes the next hunt faster.
- Runs go through `tools/run/run.py`, Dolphin through `oracle.py launch`/`stop`; each
  session works in its own worktree.
- Each fix's full report goes on its PR; each lesson goes in the index with its case.

## 4. Decisions taken with the owner (2026-10-07)

1. **Target:** Shrine Island and its boss. It covers a lot of ground: a town, the world
   map, a dungeon, random battles and a boss.
2. **How the migration lands:** one pull request per override class, retired in place on
   main. Each PR adds the transform or converter for one class, deletes the overrides it
   replaces, and shows that every route still reaches its end with the same captures and
   RNG streams as before. A long branch would drift from the sound work and the
   play-on work that land on main at the same time, and would be reviewed all at once;
   class by class, main always runs, each change is small enough to read, and the layout
   checks in CI catch a class that the transform misses. The owner left this choice to
   the recommendation.
3. **Platforms:** macOS first. Windows and Android device runs wait until the end; the
   code must stay structured so that fixing them later is not painful (exit criterion 4).
4. **Playing through (2026-10-08):** Endymion plays the traversal by hand with
   `--easy-battles` and the no-encounters cheat, recording each session; Claude runs
   random-battle soak tests in between (autopilot `roam`/`sail`) to check battles,
   spell effects and results screens, and compares scenes with Dolphin.

## 5. After parity (the owner's list, kept for later)

Improvements beyond retail, for once the port matches it:

- Dreamcast audio.
- Widescreen.
- 120 fps.
- A save screen without memory card slots (save files only).
- A cheats menu built into the game itself, not a launcher: the random battle rate,
  the EXP rate and the like, with separate encounter toggles for the world map (where
  you mostly want to get somewhere) and on foot. Encounters must stay available: late
  in the game, building the base needs items that enemies drop.
- Faster ladders: a quick climb, and sliding down.
- Faster door opening (asked 2026-10-09).
- Feeding several Moonfish at once, instead of one at a time (asked 2026-10-12). Done
  2026-12-11: `--quick-moonfish` (quick-move.md).
- Easy texture replacement: the port can't ship up-rezzed textures, but players should
  be able to supply their own.
- Lip sync in dialogue (asked 2026-11-10): there's no voice acting, but mouths that
  never open while a character talks feel strange. Animate them with the text as best
  we can.
- A very big goal: an optional reworked battle system. Attacks are positional but the
  player can't position anyone, so a lot of combat is hoping enemies stand in the cone
  in front of Aika for Alpha Storm. One idea: on its turn a character may move within a
  circle, at a cost in resources. It needs thought, since melee attacks need everyone
  able to get into range. The plan as of 2026-10-23: real-time battles, with free
  movement and meters that gate actions, built first as a single-player mod. It comes
  before the ship battle revamp.
- An optional revamp of ship battles (asked 2026-10-10): as retail plays them they are
  slow and repetitive (a grid of commands per turn, long animations for each shot).
  The plan as of 2026-10-23: real-time ship combat, after the battle rework.
- Faster ship battles within the retail system (asked 2026-10-23): each shot's
  animations take a long time to resolve. Speed them up or let them be skipped, with
  the battle logic unchanged.
- Keep cutscene fog off the dialogue text (asked 2026-10-28): some cutscenes set a fog
  that starts behind the camera, so it covers the whole frame, and the dialogue box is
  drawn while it is still on. The Deserted Island stick close-up (session 28, frame
  119,200) washes its text out this way, and a retail longplay shows the same. Turn the
  fog off for the dialogue box only, and leave the scene's own fog as retail draws it.
