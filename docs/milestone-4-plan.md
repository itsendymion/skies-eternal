# Milestone 4 plan: the story, area by area

Milestone 3 reached Shrine Island and its boss and flew back to Pirate Isle
([close-out](milestone-3-closeout.md)). The owner wants breadth before depth: as much of
the game as possible running right on macOS before the port goes to other platforms.

## 1. Goal and exit criteria

Milestone 4 is done when:

1. **The story through the Valuan capital.** From the attack on Pirate Isle through
   Valua, its capital and the escape from it, played and replayed in the port: the
   scenes, the shops, the first ship battle and every boss on the way.
2. **Each new area is checked three ways before moving on:**
   - its scenes against Dolphin from the same save (`oracle.py replay`);
   - its random battles and bosses stress-tested with `--invincible` and the autopilot's
     `guard`, so every enemy shows its moves and spells;
   - the coverage count rerun, and any newly reached unit family with a pointer view
     audited and fixed before it crashes (docs/coverage.md).
3. **Ship battles work**: their turn grid, cannons, special moves and results, compared
   with Dolphin from a save just before the first one. If the story's first ship battle
   falls after the goal, this criterion is met by playing on to it.
4. **No session is lost to a crash**: every crash Endymion meets is reproduced from his
   recording and save, fixed, and covered by the route or a lesson.

Not in scope unless the owner asks: other platforms and devices, true save anywhere, and
the after-parity list (milestone 3 plan, section 5).

## 2. How the work is split (kept from milestone 3)

- Endymion plays the traversal by hand, with a controller, `--easy-battles`, the
  no-encounters cheat and `--save-anywhere`, recording each session.
- Between sessions, Claude replays his recordings, compares them with Dolphin, runs the
  battle stress tests and the coverage audit, and fixes what breaks, one PR per fix with
  a full report.
- The autopilot covers ground already walked and flights between known places, and with
  pathfinding (section 3) walks new ground to a point it is given.

## 3. First steps

1. **Pathfinding from the game's own collision** (the owner's choice for the first work):
   sample each field area's ground and walls through the game's collision code into a
   walkable map, so the autopilot can walk to a point on ground no session recorded.
   Doors and story triggers still need hints. Endymion plays on from the dock at Pirate
   Isle meanwhile. Landed with this plan: the autopilot's `walkto` crossed Pirate Isle
   from the dock to its far corners and back with no recording (docs/autopilot.md).
2. Before the first shop: the shop fixes of PR #85 are checked against Dolphin with a
   buy and a sell.
3. Before the first ship battle: a stress test of its menus and effects with the
   invincible cheat.
