# Veltarn, the Dark Rift and the fortress

The stretch Endymion played in session 40 (2026-11-18): Glacia's boss Veltarn, back to
Crescent Isle, through the cave the Delphinus flies along (with a ship battle against
Veligar), a ship battle against the Giant Looper, and a Valuan fortress after Galcian's
speech, with two fights against squads of Elite Guards. Everything here comes from runs
of the port (the session's replay, soaks with random battles on, guard-only fights) and
from Dolphin running the same fights, unless it says otherwise.

## The route

| Port frames (session 40, as played) | Route (`0x80311AC4`) | What happens |
|---|---|---|
| 837 – 14,834 | `0x7B` | Glacia: Veltarn (event `0x18`, requested at 1,529, fought from 1,576), then the Ruins of Ice. |
| 14,834 – 18,652 | `0x22` | Scenes. |
| 18,652 – 24,465 | `0x63` | The world map. |
| 24,465 – 30,930 | `0x11` | Crescent Isle. |
| 30,930 – 42,097 | `0x63` | The world map ("Valuan Airspace" in the save). |
| 42,097 – 58,153 | `0x7D` | The cave the Delphinus flies through. Zones 1 to 4 and 6; random battles are fought on the deck. |
| 61,498 – 62,715 | `0x217` (535) | Ship battle against Veligar. |
| 62,715 – 65,264 | `0xF4`, `0xF6` | Scenes ("It's amazing that we..."). |
| 68,962 – 69,824 | `0x242` (578) | Ship battle against the Giant Looper. |
| 79,014 – 98,982 | `0x11`, `0xF3` | Crescent Isle; Aika: "Yup, we got them all!" |
| 104,387 – 149,603 | `0x7E` | The Valuan fortress: Galcian's speech, then metal corridors and lifts. The Elite Guard fights are events `0x43` (120,674) and `0x44` (129,186), both on stage `0x6B`. |
| after | `0x63`, `0x11`, `0xFA` | The world map and Crescent Isle to the end (157,473). |

## Veltarn

Glacia's boss, a winged purple machine. In guard-only fights it used **Avalauncher**
(a ring of light round it, a white whirl, then a field of purple ice crystals over the
party), **Death Laser** (a cyan beam), Attack and Counter Attack. Its first ten
decisions matched the disc's program, and Dolphin replaying the same fight drew the
same moves the same way for its first 2,200 frames, until a guard press landed on
another frame and the turns went their own ways in each.

## The cave and its ship battle

- The Delphinus flies through a dark cave of rock, and its random battles are fought on
  the deck. Soak battles met Stalk Fiends, Nadnarbs and Stone Oozes, casting Quika,
  Drilnos and Stone Ooze's move, with Counter Attacks.
- **Veligar** (route 535) is a gold, many-legged creature ("It doesn't sound like a very
  friendly Gigas"). It fires **Photon Charge** (yellow rings, then a flash) and
  **Voltigar** (a ball of lightning, then a burst of orange light), with turns of
  Preparing Attack. Aika suggests attacking from above or below. Driven with the party
  held, it was still fighting 12,000 frames later. Every one of its plays checked
  against the disc's program matched.

## The Giant Looper

An orange balloon-like creature in a ring (route 578). It fires the **Looper Ring** and
prepares attacks; Vyse notes that it runs away when it takes too much damage at once,
and it does: the guard run's battle ended at 75,977 with it fleeing. Every play checked
against the disc's program matched.

## The fortress

The two scripted fights are against a crowd of **Elite Guards**, who use Poison Gas (a
green cloud over the party), **Sacrun Crystal** (a green circle) and Attack, with
Critical Hits and Counter Attacks. All their decisions in guard-only fights matched the
disc's program. Dolphin, replaying the same guard presses from Endymion's fortress save,
opened both fights frame for frame with the port up to the first command menu (port frame
3,664), and its Poison Gas draws as the port's. There the replays part: Dolphin takes the
guard pattern's A, held across the frame the menu opens, as Vyse's Attack and draws one
random number for it, where the port's Vyse waits and guards, so every turn after differs
(the replay's drift, not the rules). Some rooms have no encounter zone: a soak that wandered into a rusty
room of lifts at 117,300 met no battle in the 17,000 frames it stayed there.

## The upper and lower skies

High above or deep below the clouds there are no random battles. The world map's zone
grid (read by the ambience task, `field_ambience_task`) has a byte for each of three
altitude bands, and where the band reads zone 0 the encounter roll never starts. The
top band read 0 everywhere session 40's soak flew (the lower sky was not tried).
Session 40's first soak on the world map sailed with R held, which climbs: between
y = 21 and 180 the zone went from 2 to 0, the ship levelled off at 400, and 20,000 frames
passed without a battle, while Endymion's own sailing (y about -90) met one at 32,205.
The soak's sail mode now keeps the altitude it starts at (2026-11-18).

The altitude gauge on the left of the world map shows how far the ship may go: red at
an end marks a limit. In session 38 it is red at both ends, and the same R-held soak
(old build, from frame 2,600) climbed to just under the top red and stayed in zone 4
until a battle at 3,817. In session 40 the top red is gone and the ship rises above the
clouds; the bottom red is still there, so the lower sky is out of reach in this save.

## Notes for testing here

- A Dolphin follow of session 40 loses the path at Crescent Isle (frame 24,465: Dolphin
  never enters the island), so neither ship battle has been compared with Dolphin. The
  fortress fights can be: load Endymion's fortress save (frame 108,274) in both and
  request the events (`0x803473D0` 1, `0x803473CC` the event, `0x803473C8` `0x6B`) at
  frame 3,400, as Glacia's were; both start at 3,448 in the port. Dolphin's captures are
  labelled with port frames, so pair them by name.
- Endymion's session 40 pad loads its save with an extra A after frame 800; a pad cut
  short before it stays on the title, and a battle requested there crashes the port
  (an event battle started with no field loaded; not a state the game can reach).
- Start a guard run after a scripted battle's request, not before: the guard presses
  move the player off the spot that starts it (the first fortress runs started the
  pattern 74 frames early and never reached the fight).
