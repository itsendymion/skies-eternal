# Field functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_800C1A34: request a battle on demand

Unit: `src/game/field/fn_800C1A34.c`

Game: how a script starts a battle (the script command fn_801FF210 calls it with its four
operands). The encounter scheduler fn_800C1C24 serves the request on its next call, before any
of its other checks, the off switch included.
In: four ints. With the first 0 the battle is an ordinary one: the second is a formation of the
map's .enp and the third the battle stage. With the first non-zero the second is an event
battle number (battle/epevent.evp). The fourth goes to the transition (fn_80097CEC, through
lbl_803473D8).
Out: nothing.
Side effects: stores the four values in lbl_803473D0, lbl_803473CC, lbl_803473C8 and
lbl_803473D8 and sets the request flag lbl_803473D4.
Confirmed: a host call at port frame 1150 on route 116, with random battles off, started
formations 0, 6 and 9 (three different groups) on the next frame with the usual transition, and
the player came back to the same position and heading; writing the five words did the same in
the port and in Dolphin (2026-11-15; docs/game/random-encounters.md, "A battle on demand";
docs/design/roaming-enemies.md, "Step 0 results").

## fn_800CD0B8: post a message to the field message queue

Unit: `src/matching/fn_800CD0B8.c` (decomp)

Game: script commands post messages to actors through it (fn_80211058 and the script command
overrides such as fn_801F8158, "MV3"); fn_8015E600 takes each actor's messages from the queue
and runs them.
In: four u32 words (the record; the fourth, +0x0C, is the posted object's guest address).
Out: 1, or 0 when the queue is full.
Side effects: appends a 0x10-byte record to `lbl_80305B08`'s array and updates its write and
end indices (+0x0A, +0x0E).
Confirmed: read from code; the queue's retail record layout is in src/game/field/fn_8015E600.c.
fn_801F8158's override declares it as its definition does (four u32 words), one reason that
override does not retire (PR #60; docs/lessons/layout-transforms-guest-addresses.md "The next
families").

## fn_800D6580: order two route nodes by distance from the player

Unit: `src/matching/fn_800D6580.c` (decomp+transform: layout)

Game: of two route nodes, ranks the one farther from the player 1 and the nearer 2, and links
the nearer under the farther (the decomp's note; the game use is not recorded).
In: two nodes (positions); the player `lbl_80347450` (+0x38..+0x40).
Out: nothing.
Side effects: the nodes' ranks and the +0x04 link.
Confirmed: read from code. It read its links as 8-byte host pointers where the records hold
guest addresses; the layout transform fixed it (PR #59). Not reached on the route: lldb counted
no hits to frame 34,600 (docs/lessons/layout-transforms-guest-addresses.md).

## fn_80111318: field player movement tick

Unit: `src/matching/fn_80111318.c` (decomp+transform: layout)

Game: each frame of Vyse walking in a town or dungeon: adds the stick's step to the position,
then tests for floor and pushes out of object volumes; there is no wall test, a wall is
where the floor stops.
In: object, the player actor (position +0x38, previous +0x104, turn +0x1E0).
Out: nothing.
Side effects: saves the previous position, eases the turn value, runs fn_8011660C and
fn_8011753C behind an input gate (lbl_80347444, lbl_80347440, lbl_80347504), counts standing
frames (lbl_8034743C) and raises events.
Confirmed: measured with the port's pathfinding on Pirate Isle (PR #87;
docs/game/field-collision.md, "There are no walls, only floors").

## fn_8011605C: player footprint and volume from the variant table

Unit: `src/matching/fn_8011605C.c` (decomp+transform: layout)

Game: sets the player's footprint for the floor test: two points 4 units to each side and
6.8 units ahead, turned with his facing.
In: index into the variant table lbl_802E54B0.
Out: nothing.
Side effects: copies the entry's first 0x24 bytes to lbl_8030A35C (the footprint), releases
the player's +0x1C0 resource and builds a new collision volume list there from the entry's
0x60-byte descriptor (fn_80222224), placed at the player's position.
Confirmed: read from code; the footprint was measured by the port's pathfinding on Pirate
Isle (PR #87; docs/game/field-collision.md, "There are no walls, only floors").

## fn_80116B84: floor probe at sample points

Unit: `src/matching/fn_80116B84.c` (decomp+transform: fp-contract)

Game: the floor test that decides where Vyse can walk: with 3 points, floor within 3 units
of the centre and under the two footprint points, walked in 1.7-unit steps; a face flagged
both 0x4000 and 0x0800 counts as no floor. About 8 units of floor across are needed.
In: mode (sample count), position (angle), offsets, and the collision state.
Out: whether floor was found.
Side effects: updates the collision state (0x34 bytes) to the accepted mesh.
Confirmed: reimplemented by the port's planner and checked on Pirate Isle, where the dock's
boardwalk passes on one line only (PR #87; docs/game/field-collision.md).

## fn_80116F2C: player floor test dispatcher

Unit: `src/matching/fn_80116F2C.c` (decomp+transform: layout)

Game: after the stick moves Vyse, asks whether there is floor under the new spot; if not he
slides or is put back.
In: arg, the player actor (position +0x38, previous +0x104, collision state guest address at
+0x1B8, passed on).
Out: whether the collision was handled.
Side effects: probes fn_80116B84 in mode 3, falls back to fn_80117088/fn_801169D4, restores
+0x38 from +0x104 when nothing handles it.
Confirmed: the port's planner first copied the slot's bytes as the state, not what it
names, and found 1 point (PR #87; docs/lessons/pathfinding-collision.md, "Then the map was
one point"; docs/game/field-collision.md).

## fn_801C81DC: face point-in-triangle test

Unit: `src/matching/fn_801C81DC.c` (decomp)

Game: a collision helper: tests whether a point lies inside a box face's triangle on the Y/Z
projection, for the sphere-versus-box push-outs fn_802205E0 and fn_80220B14 (where those run in
the game is not traced).
In: x, y; face, an edge record whose s16 corner indices pick three corners; vertices, the box
corners.
Out: non-zero inside, 0 when an edge test fails (tolerance lbl_8034BC28).
Side effects: none.
Confirmed: read from code and its decompiled source; the box face tables lbl_802F89E0 and lbl_802F8A00
are u8[8] records to their users but s16 corner indices here, so they had to be declared at
this function's types to be swapped (docs/lessons-learned.md "Survey the unswapped tables").
