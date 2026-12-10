# Crescent Isle, Alania and Glacia

The stretch Endymion played in sessions 38 and 39 (2026-11-18): back at Crescent Isle,
across the ice sea, a ship battle against Alania, the spider-web creature, and into
Glacia, the ice dungeon, up to the bounty fight with Zivilyn Bane. Everything here comes
from runs of the port (the sessions' replays, soaks with random battles on, guard-only
fights) and from Dolphin running the same fights, unless it says otherwise.

## The route

| Port frames (as played) | Route (`0x80311AC4`) | What happens |
|---|---|---|
| Session 38, 1,791 – 13,744 | `0x63` | The world map. |
| Session 38, from 16,735 | `0x11` | Crescent Isle. The session saves at 19,765, and session 39 resumes from that save. |
| Session 39, 2,000 – 10,306 | `0x11` | Crescent Isle again: Brabham, and Fina's "Land of Ice" scene. |
| Session 39, 10,306 – 15,239 | `0x63` | The world map: a red-sky region, then the ice sea. |
| Session 39, 15,239 – 18,407 | `0x243` (579) | Ship battle against Alania. |
| Session 39, 18,407 – 21,141 | `0x63` | The world map again. |
| Session 39, from 21,141 | `0x7B` | Glacia. Encounter zones 2, 3 and 4 from 39,674. |

Session 39 ends in Glacia, after the Zivilyn Bane fight (Endymion's saves at frames
15,037 and 56,723 of the session).

## Glacia

- Glacia's encounter table is `field/a123b`. Zone 1 uses battle stage 43 at rate 90;
  zones 2, 4 and 6 stage 83 at rate 10; zone 3 stage 83 at rate 30; zone 5 stage 84 at
  rate 30. It has 32 formations.
- Its enemy programs cast **Crystalum**, **Crystalen**, **Eternal Freeze**, **Panika**,
  **Sylenis**, **Deep Sleep**, **Quake** and **Call Allies**. Soak battles met Kilite,
  Cerosik and others; Frost Worm's formation (8) casts Crystalen, Eternal Freeze and
  Panika.
- **Dolthstra** (formation 9; its effect script is `effects/bchara/mb0810_std`) casts
  Deep Sleep and Quake. **Quake** winds up for 160 frames: Dolthstra's claws glow, and
  two point lights (first-bank lights 2 and 4, with a range of 18.7 and 450) cycle the
  whole room through orange, pink, pale pink and red, one step a frame, twelve frames to
  a cycle. Then fire, a white flash and a darkened room. The light values match Dolphin's
  frame for frame (watched 2026-11-18); pictures of the two taken at the "same" frame can
  still show different colours, because a few frames of drift land on another step of
  the cycle.
- **Zivilyn Bane**, the bounty, is a scripted battle: event `0x2C`, stage `0x53`,
  requested at session 39's frame 43,600 and fought from 43,647. In guard-only fights it
  used Burst (a white screen), Critical Hit and Counter Attack, and its ten decisions
  checked against the disc's program matched.

## Alania

The ship battle on the ice sea (route 579, rules `ships/r579a`). Alania is a giant
spider hanging in a web. Its turns are Focus and rolls of its two cannons, **Spiral**
(cannon 0: the web glows, a white burst, rings of light, a beam at the Delphinus) and
**Shaggy** (cannon 1), with "Preparing Attack" and turns of nothing; Aika's "It's
starting to run away" comes late in the fight. Both effects draw as Dolphin draws them.

Which cannon a turn fires is a 50% roll on the one random chain. Dolphin, replaying the
port's presses, deals the first turn a frame later than the port (the menu closes a
frame later), so it rolls Shaggy where the port rolls Spiral; this is the replay's
drift, not a difference in the rules ([ship-battles.md](ship-battles.md)).

## Notes for testing here

- A Dolphin follow of session 39 loses the path after Alania (the battle ends about
  1,600 frames earlier in Dolphin) and never reaches Glacia. To compare Glacia's
  battles, load Endymion's save of the dungeon in both (the session's pad up to the file
  select, then file 1) and request each formation at the same frame with the battle
  request words (`0x803473D0` 0 for a formation, `0x803473CC` the formation,
  `0x803473C8` the stage, `0x803473D8` `0xFFFFFFFF`, then `0x803473D4` 1). The battles
  start 18 frames apart and run alike to the end.
- Leave `0x803097F0` and `0x803097F4` out of a log Dolphin syncs on: the port logs the
  pair of halfwords in the other order (`0x0006FFFF` against Dolphin's `0xFFFF0006`),
  and the sync stalls on them for 240 frames.
- A fast-cycling effect cannot be judged from one picture per side: watch the values
  that drive it (here the first light bank, `0x80344DE0`) in both and compare those.
