# Random encounters

How the game decides that a battle starts, which enemies are in it, and who moves first.
Everything here is read from the code (the functions are named as they go) unless it says
a run showed it. The numbers in a map's tables are disc data and are not quoted.

## The short version

- A battle can only start on a frame in which the player **moved**, on floor that is
  marked as an encounter zone. Standing still is always safe, and speed doesn't matter:
  a slow walk across a room rolls the dice on more frames than a run does.
- Each map has up to **eight zones**, each with its own rate, its own battle stage and
  its own weighted list of up to 32 enemy formations.
- The chance per moving frame starts at zero after a battle, stays zero for 30 moving
  frames, then climbs steadily. After 480 moving frames without a battle it jumps
  about sixfold.
- The game has **first strikes and ambushes**. Both are rolled when the battle is set
  up, from the lead character's level against a level stored with the formation, and
  both change which way everyone faces.
- A battle unloads the field completely. The field is loaded again afterwards and the
  player is put back where they stood.

## Where a battle can happen

The floor of a field is a set of collision meshes
([field collision](field-collision.md)), and every face carries a flags word. Its low
four bits are the **encounter zone**: 0 for none, 1 to 8 for one of the map's zones. The
player's ground probe keeps the zone of the face underfoot in `lbl_8034740E`
(`fn_80119AF4` on foot, `fn_800D07F8` for the ship).

The same two functions keep a "moved this frame" value, `lbl_80347410`. On foot it adds
the distance from the last position while the zone is 1 to 8, and is cleared otherwise.
The scheduler below only asks whether it is non-zero, then clears it.

A map's encounter data is two files, loaded with the map by `fn_800C24CC` and named
after the map's number and letter:

| File | What it holds |
| --- | --- |
| `aNNNx.ect` | Eight zone records of 0x84 bytes: a battle stage number, a rate, and 32 pairs of formation number and weight. A file that starts with "DM", or whose rate is 0, means no encounters. |
| `aNNNx_ep.enp` | The enemies themselves: a table of up to 84 enemy kinds, each a 0x20C-byte record (name, size on the battle grid, element, HP, stats, drops, experience, gold and its AI program), and the formations, 10 bytes each: a level byte, a group byte and up to eight enemy kinds. |

So a map carries the full stat block and AI script of every enemy that can appear on
it, in memory, the whole time the player is walking around.

## The roll

`fn_800C1C24` is the encounter scheduler. The field's main loop (`fn_80101828`, state 8)
calls it once a frame, after everything else in the field has run, and starts a battle
when it returns more than 0.

It first refuses for a list of reasons: an event has the player (`lbl_80347408`), the
menu is open (`lbl_803473E4`), a background load is running (`fn_801DB6B0`), the player
is in one of the action states `fn_8011768C` groups together (actor +0x170), or the
debug off switch is set (bit 2 of `lbl_80310B3C + 0x80`, the bit the port's cheats menu
uses; nothing in the game's own code ever sets it).

Then, with the zone between 1 and 8 and the player having moved:

1. A counter of moving frames since the last battle goes up by one (`lbl_80346D28`).
2. The threshold is `(counter - 30) × rate / 14400`, never below zero, then halved. A
   signed byte in the settings block (`lbl_8030B4D4 + 0x2D9`) scales it by `value / 50`
   when it isn't -1; nothing in the code we have writes that byte, so it looks like a
   debug dial for the rate.
3. A random number from 0 to 100 is drawn. From 480 moving frames on, it is divided by
   `counter × 6 / 480` (6, then 7 at 560, and so on), which multiplies the chance.
4. A battle starts when the number is below the threshold.

Per moving frame that is a chance of `(counter - 30) × rate / 2,880,000`. For a rate of
100 the middle of the distribution is about 230 moving frames. In general the median is
near `30 + 2000 / √rate`.

So doubling a zone's rate brings battles only about 1.4 times as often. The port's
encounter rate setting (`--encounter-rate`, [cheats.md](../cheats.md#rates)) steps the
counter by the factor as well as scaling the threshold, so that 2x is twice as many.

When a battle starts, the formation is picked from the zone's list by weight, and three
values are published for the battle in `lbl_803097F0`: -1 (not an event battle), the
formation's number and the zone's stage number. The stage number names the battle
arena's files (`s%03d.sml` and `.sst`, `fn_8000ABCC`).

Two leftovers are still in the function. It keeps a "meter" (`lbl_80346D1C`) that adds
up the random draws and that nothing reads. And it has a second state, 10, which waits
for a list of files to finish loading before it reports the battle, cancelling if the
player walks into another zone first. Nothing sets that state on the GameCube. It looks
like the remains of loading the battle ahead of time from a slower disc while the
player kept walking.

## A battle on demand

Scripts start battles through the same function. The script command `fn_801FF210` calls
`fn_800C1A34` with four numbers, and the scheduler takes that request before it checks
anything else, even the off switch. With the first number 0 the battle is an ordinary
one: the second number is a formation of the map's own `.enp` and the third is the
stage. With the first number non-zero the second is an event battle from
`battle/epevent.evp`. The fourth is handed to the transition effect (`fn_80097CEC`).

A run confirmed it (2026-11-15): with the off switch set, the request started the
named formation on the next frame with the usual transition, and the player came back
to the same position and facing. A formation whose weight in the zone's list is 0 can
still be requested. Writing the five words the function sets, the pending flag last,
does the same in the port and in Dolphin.

## On the world map

The world map (map 99) works the same way with three additions.

- **The zone comes from a grid.** The ambience task (`fn_8009C518`) looks up a byte by
  story progress (three stages), altitude (three bands), the ship's grid cell (seven
  across by six down) and the kind of sky surface under the ship (1 to 8). The byte's
  ones digit is the zone and its tens digit is one of 15 areas.
- **The tables depend on the ship.** `a099a.ect` and `a099a_ep.enp` are containers of
  blocks. `fn_800C1A50` picks the enemy block by area and the rate block by area and by
  the kind of ship being flown (nine kinds), so the same patch of sky has different
  rates and formation lists for different ships.
- **Small ships only meet small enemies.** While the ship kind is 4 or less, a picked
  formation is thrown back unless every enemy in it is one grid cell wide
  (`fn_801F53A4` tests the width byte of each enemy's record), and the pick is repeated.
  World-map battles are fought on the ship's deck, which is presumably why.

## First strikes and ambushes

When the battle's grid is built, `fn_80010CF4` rolls a start mode into `lbl_80347344`.
Event battles always get the normal mode. For random battles, with L the lead party
member's level and F the formation's level byte:

| Mode | Chance | What it does |
| --- | --- | --- |
| 2, the party strikes first | `L × 4 + 30 - F` percent, between 0 and 30 | Only the party acts in the first round (`fn_80070C18` builds the turn order from slots 0 to 3; the enemies get no command). Everyone faces the same way, so the enemies have their backs to the party (`fn_80084570`). The party's escape roll always succeeds (`fn_80010340`). |
| 0, the enemies strike first | `F - L × 4` percent, between 0 and 70, rolled only if the first roll failed | The first round skips the command menu (`fn_80071990` goes straight to the turn order) and only the enemies act. Everyone faces the other way: the party has its back to the enemies. |
| 1, normal | otherwise | Both sides act, facing each other. |

The mode goes back to 1 when the first round ends (`fn_8006FD6C`). Two signed bytes in
the settings block (`lbl_8030B4D4 + 0x2D5` and `+0x2D6`) replace the two chances when
they aren't -1, so they look like debug dials too. The second one also replaces the
formation's level byte. Runs showed both work (0x64 in the first gives mode 2 every
time; 0 in the first and 0x64 in the second gives mode 0), in the port and in Dolphin,
and that the game sets both back to -1 at the end of every battle, nine frames before
the field mode returns. Which code does that has not been found.

So a party well above an area's level gets a first strike in up to three battles in
ten and is never ambushed, and a party well below it is ambushed often.

## Into the battle and back

When the scheduler reports a battle, `fn_80101828` captures the finished frame for the
shatter effect, remembers the player's position, facing and floor mesh
(`lbl_80347488` and its neighbours), plays the transition (`fn_80097B0C`), and then
tears the field down: every task is killed and the game switches to the battle mode.
Before the map's files go, `fn_800C23CC` copies the `.enp` into a fixed buffer, which
is where the battle reads the formation and the enemies from (`fn_80077428`).

After the battle, the field mode starts again from the top. It sees the "back from a
battle" flag (`lbl_803475D4`), reloads the map and the player, and `fn_80119850` puts
the player back at the remembered spot. Nothing else about the field survives the
battle: every actor on the map is created again.

How a battle ended shows in which phase it finished with (`fn_8007050C`; the phase is
`lbl_8034733C`): 7, the results screens (`fn_8006F4B0`), when only the party is left;
8, the loss path, when only enemies are left; and 9 when the party ran, which shows a
results page with no experience or gold and never passes through 7. Within a round the
phase goes 1 (the command menu), 2, then 3, 4 and 5 once for each action, and 6 at the
round's end; in start mode 0 the first round goes from 0 straight to 2. All of this was
watched in runs (2026-11-15). `lbl_8034736A` stays 0 through a win and an escape and
becomes 2 on a loss.

## Sources

- The scheduler, the tables and the request: `fn_800C1C24`, `fn_800C1A50`,
  `fn_800C24CC`, `fn_800C23CC`, `fn_800C1A34`, `fn_801FF210`, and the file layouts in
  `src/formats/battle_data.c`.
- The zone and the moved value: `fn_80119AF4`, `fn_800D07F8`, `fn_8009C518`.
- The start mode: `fn_80010CF4`, `fn_80070C18`, `fn_80071990`, `fn_80084570`,
  `fn_8008DEEC`, `fn_80010340`, `fn_8006FD6C`.
- The field's side: `fn_80101828`, `fn_80119850`, `fn_80009FD8`.
- Seen in runs: the off switch (PR #71), the world map's tables loading (PR #46), the
  zone byte during soak tests ([soak tests](../soak-tests.md)); the phases, both start
  modes and the request on demand
  ([roaming enemies, step 0 results](../design/roaming-enemies.md#step-0-results)).
