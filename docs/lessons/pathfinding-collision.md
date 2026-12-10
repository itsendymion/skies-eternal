# Pathfinding on the game's collision: three wrong turns

The first test of `walkto` (milestone 4's first step, 2026-10-09) was Pirate Isle after
Valua's attack, from the dock, with the save Endymion left outside the island and the
autopilot's fly-home script to dock. Each run below took about 4,000 frames under `--fast`
to reach the dock before the pathfinding ran.

## 1. The map stopped at the bridge

**Symptom.** A `navmap` from the dock (321, -157.5) found 1,652 walkable points, and
none west of x = 128.9 on the bridge past the windmill. A `roam` from the same dock had
walked over that bridge to (5.9, -58). `walkto 5.9 -58` reported no path.

**Cause.** The planner asked the floor query about every pool and mesh (pool selector
0xFFFF, indexes -1). `fn_802254A0` then tries the pools in order and `fn_80225330` the
meshes in order, and returns the **first** with a floor under the point, not the nearest
below it. At (126.9, -137.5) from height 70, `navprobe` listed three meshes with a floor:

| Mesh | Floor height |
|---|---|
| 0 (the ground) | 12.50 |
| 2 (the bridge) | 67.49 |
| 4 | 40.98 |

The query answered with mesh 0, 55 units below the bridge, and the footprint test's
3-unit step check refused it. The player never asks that way: its collision state keeps
the mesh it stands on, and the query tries that mesh, then the mesh's neighbours (up to
16 listed at +0x6C of the mesh record, count at +0x8C).

**How it was found.** `navprobe` was added for this: it queries each mesh on its own
(flags bit 2 set, so the neighbours aren't tried) and logs every floor it finds.

**Fix.** Each lattice node keeps the collision state's selectors (+0x28 to +0x2F) it was
reached with, and a step starts from them.

## 2. Then the map was one point

**Symptom.** With the selectors carried from the player's own state, `navmap` found 1
point: the player's.

**Cause.** The planner copied 0x34 bytes at actor +0x1B8 as the collision state. That
slot holds the state's guest address (`fn_80116F2C` passes `arg->field_1b8` on), so the
"selectors" were the pointer and its neighbours: pool selector 0, mesh selector 0xBF48,
which no mesh has. Read through the pointer, the state said pool 0, mesh 2 (the dock's
boardwalk), and the first `walkto` (dock to (156, -148)) arrived.

## 3. Then the walk stuck under a boardwalk

**Symptom.** `walkto -180 78` from the dock planned a 760-unit path and walked it as
far as (8.5, 2.9), then made no progress, replanned three times from the same spot and
gave up. A capture showed Vyse on a raised boardwalk between rope railings.

**Cause.** The planned path was right: along the boardwalk at height 48 to (13, -63),
down a ramp east to height 24, then west on the road **under** the boardwalk at heights
0 to 14. Shortening it to corners broke it. A straight from (13, -112) on the boardwalk
to (7, -18) on the road passed the footprint test the whole way, along the boardwalk at
48, and the corner was kept even though the path's point there was at height 3. The
autopilot steers on x and z only, so it followed the boardwalk to where the road path
turned west, into the railing. The ground past the railing is a wall face (flags 0x6800:
both 0x4000 and 0x0800, which the footprint test treats as no floor).

**How it was found.** Logging each corner's height showed `13,-112,48` then `7,-18,3`.
A dump of the full lattice path showed the ramp.

**Fix.** A straight only replaces path points if it ends within a step (3 units) of the
height of the point it reaches. Two more changes came with it: a straight must also pass
1.5 units to either side (the player drifts off a line while turning onto it, and a line
that only just cleared a railing caught), and the autopilot steers at a path point 5
units ahead rather than at each corner.

**Evidence.** After the fixes, four `walkto`s from the dock to the island's west, north
and south corners and back reached each target with no replan, in 1,450 frames.

## Also learned

- The halfwords in a retail-layout record print in the wrong order when logged byte by
  byte on a little-endian host. A probe that printed the face flags as bytes showed
  "0068" for 0x6800, which first read as "not a wall".
- The low four bits of a floor face's flags appear to be the encounter zone (`lbl_8034740E`,
  read by the random encounter code), not anything about walking.
