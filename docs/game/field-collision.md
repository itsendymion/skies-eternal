# Field collision: where you can walk

How the game decides where Vyse can walk in a town or dungeon, as the decomp shows it and
as the port's pathfinding (`src/devtools/navigate.c`) measured it on Pirate Isle after the
attack (2026-10-09).

## There are no walls, only floors

The field has no wall test. Each frame the player's movement (`fn_80111318`) adds the
stick's step to the position, then asks whether there is floor under the new spot
(`fn_80116F2C` → `fn_80116B84`). If there isn't, it slides or puts the player back.
A wall is wherever the floor stops.

The test (`fn_80116B84`, called with 3 points) looks for floor under three points:

- the player's centre, which must find a floor within **3 units** up or down of where
  the player stands (`lbl_80349E4C`);
- two footprint points, **4 units to each side and 6.8 units ahead**, turned with the
  player's facing (`lbl_8030A35C`, set from a table by `fn_8011605C`). The path from the
  centre to each point is walked in **1.7-unit** steps (`lbl_80349E40`), each within a
  step of the last.

So the player needs about 8 units of floor across to walk, and a narrow bridge only takes
the player facing along it. On Pirate Isle the dock's boardwalk passes the test on one
line only: a lattice 2 units apart finds a single row of points down it.

Some faces of the floor mesh are walls after all: a face whose flags have both 0x4000
and 0x0800 set counts as no floor. On Pirate Isle the ground just past the boardwalk's
rope railing is such a face (flags 0x6800).

The low four bits of the floor's flags are not about walking: they appear to be the encounter
zone, which the random encounter code reads (`lbl_8034740E`, read by `fn_800C1C24` and
`fn_8009C518`).

## Meshes and their neighbours

The floors are collision meshes held in up to eight pools (`lbl_8034752C`, 0x10 bytes
each). On Pirate Isle the probes found floors in one pool, in meshes 0 to 5. Each mesh is a grid of cells over its
triangles, placed in the world by its own position, rotation and scale.

The player's collision state (actor +0x1B8 points to it) remembers which pool and mesh
the player stands on. The floor query (`fn_802254A0` → `fn_80225330`) asks that mesh
first; if it has no floor there, it asks the mesh's neighbours, a list of up to 16 in
the mesh record (+0x6C, count at +0x8C), and moves the state to the first that answers.

That is how a bridge stays a bridge. On Pirate Isle, at (122, -134) the bridge (mesh 2)
is at height 65 and the ground (mesh 0) at 12.5. Asked about every mesh at once, the
query answers with the first mesh in the pool that has a floor, which is the ground. The
player, standing on mesh 2, gets the bridge. Pirate Isle's long boardwalk at height 48
runs over the road at heights 0 to 24 in the same way.

## Object volumes

People, railings, crates and doors are object volumes: a list of simple shapes
(`lbl_80347524`) separate from the floor meshes. After the floor test, `fn_8011753C`
moves the player's own volume (actor +0x1BC) to the new position and pushes it out of
each volume it overlaps whose flags have 0x4800 set. Overlapping a volume also runs its
callback, which is how stepping on a trigger starts a scene. Pirate Isle has 51 volumes,
15 of them solid.

## Pirate Isle's walkable ground

From the dock, everything the player can reach on foot (2-unit lattice, 25,000 points):
heights run from 144 at the dock down to -32, and the area spans about 640 by 470 units.
`walkto` crossed it from the dock to its far west, north and south corners and back in
1,450 frames with no recorded route.
