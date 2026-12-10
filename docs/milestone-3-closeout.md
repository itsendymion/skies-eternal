# Milestone 3 close-out

Milestone 3 ([plan](milestone-3-plan.md)) set out to migrate the mechanical overrides to
layout-driven transforms, make the game audible, and play on from the world map to Shrine
Island and back. It closed on 2026-10-09 on macOS arm64. Endymion played Pirate Isle and
Shrine Island through its boss by hand with recorded sessions. The autopilot then flew the
Little Jack home and docked at Pirate Isle on its own, which the owner accepted as the
"and back". The owner chose to go on with the story (breadth) before other platforms
(depth): see [the milestone 4 plan](milestone-4-plan.md).

## Exit criteria

| Criterion | Status | Evidence |
| --- | --- | --- |
| 1. Layout-driven transforms (decision 0014), as amended with the owner | Met | 317 overrides retired by generated views (PRs #54, #59, #60); the converters' layout-table engine (PR #63). The rest retire a few at a time as scenes touch their families |
| 2. Sound: music, effects and streams through the host DSP; the Dreamcast soundtrack as an option | Met | GameCube sound (PR #51), songs repeating (PR #66); `--dreamcast-music` with every song recorded from the owner's Dreamcast, smooth loops and the world map's layered songs (PRs #79, #81-#83) |
| 3. From a checkpoint to the end of Shrine Island and its boss, compared with Dolphin, ASan clean | Met, with one gap | Endymion's sessions replay exactly in the port. Pirate Isle to Dyne matches Dolphin input for input (PR #73); Shrine Island's arrival (PR #75) and the Map screen (PR #76) match Dolphin from the same save. The boss was stress-tested in the port (PR #85), not against Dolphin: battles need seeds and loads to line up, which a frame-locked replay can't yet do (lessons-learned). ASan: see below |
| 4. Other platforms stay buildable | Deferred by the owner | Platform builds were fixed at the start (PR #52); the Build workflow's OS runs are only run when Endymion asks, and he moved other platforms after the story work |
| 5. True save anywhere | Not done | `--save-anywhere` saves anywhere; a load still puts the player where the scene's script does (decision 0017). Carried as optional |

ASan (2026-10-09, a fresh `macos-asan` build): clean. Three runs, no AddressSanitizer
report and no FATAL line: Endymion's Shrine Island session (`pad5`, 37,200 frames, through
the boss) replayed from its save; the Pirate Isle session (`pad3`); and the opening route
from a new game through the first battle. The Shrine Island replay kept the same positions
as the release build to within 0.1 units at every frame (two frames differed in the last
digit, from the sanitized build's floating-point code).

## Beyond the plan

- **Playing by hand, replaying exactly.** `--pace`, `--record-pad`/`--replay-pad`,
  `--trace-pos`, controller support, save anywhere on a pad, and session files kept rather
  than overwritten after a crash (PRs #71, #75).
- **Dolphin replays the same sessions** with raw pad values through a new
  `set_gc_pad_script` method in the owner's Dolphin fork (`oracle.py replay`, PR #73),
  with the port's random seeds when wanted (`--seeds`, PR #78).
- **The autopilot** (`--autopilot`, docs/autopilot.md): walks a recorded route, flies the
  ship to a point (`sailto`), plans walks over recorded ground (`navgraph.py`), and soaks
  random battles (`roam`, `sail`, with `guard`) (PRs #74, #78, #85, #86).
- **Cheats for playing through:** no random encounters, `--easy-battles`, `--invincible`.
- **Function coverage** (PR #85, docs/coverage.md): Endymion's sessions and the opening
  reach 49% of the game units. An audit of the never-run units found and fixed about 100
  functions with the 64-bit pointer bug behind three crashes in one day, before any scene
  reached them (the first shop among them).
- **Game over** restarts the game instead of ending the session (PR #78).
- **Faster save screens** (PR #77).
- The world map's cloud walls (PR #68), the first discovery (PR #71), the save menu's
  art (PR #72), Shrine Island's vertex effects (PR #75), the Map screen (PR #76), the
  battle menu (PR #78).

## Carried into milestone 4

- The story from Pirate Isle on (milestone 4's goal).
- Battles compared with Dolphin: start both at the battle with matched seeds.
- Left by the coverage audit (docs/coverage.md): fn_8010A834's moon quad, fn_800D5584's
  key lookup, fn_801B28D4 when its trap is ported, fn_80096814's short input.
- Optional: true save anywhere; Windows, Linux and Android builds and device runs; the
  owner's after-parity list (milestone 3 plan, section 5).
