# The Deep Sky, De Loco, the Raja and the Shadows

The stretch Endymion played in session 41 (2026-11-19): from Crescent Isle through the
Vortex into the Deep Sky, where the Moon Stone Sonar finds Fina's ship, three ship
battles down there (De Loco's Chameleon in two parts, then the Raja twice), back up to
Baltor's Blackbeard, Pirate Isle, Sailors' Island (Enrique leaves the party), Clara's
feast, and the Shadows' attack on a burning Crescent Isle. Everything here comes from
runs of the port (the session's replay, soaks with random battles on, guard-only fights)
and from Dolphin running the same stretch, unless it says otherwise.

## The route

| Port frames (session 41, as played) | Route (`0x80311AC4`) | What happens |
|---|---|---|
| 1,264 – 25,757 | `0x11` | Crescent Isle. Endymion saves at about 25,450; the frames from 9,000 to 24,300 are a break, the player standing still. |
| 25,757 – 36,640 | `0x63` | The world map, flown high (up to y = 236, the upper sky) to the Vortex. |
| 36,640 – 106,514 | `0x7F` | The Deep Sky: down through the Vortex, the sonar, Fina's ship, and the battles below. |
| 72,070 – 73,022, 84,264 – 85,479 | `0x21C` (540), `0x21D` (541) | De Loco's Chameleon, before and after his harpoon cannon. |
| 90,023 – 96,689, 98,256 – 101,000 | `0x219` (537) | The Raja, twice. |
| 106,514 – 116,687 | `0x63` | The world map. |
| 116,687 – 120,451 | `0xCD`, `0x23D` (573) | Baltor's ship, then the ship battle against his Blackbeard (118,888). |
| 120,451 – 122,343 | `0x22` | Scenes on the Delphinus. |
| 129,316 – 132,414 | `0x02` | Pirate Isle. |
| 136,030 – 141,304 | `0x04` | Sailors' Island, where Enrique leaves the party. |
| 142,391 – 144,363 | `0x11` | Crescent Isle. |
| 144,363 – 166,686 | `0xFB` | Clara's feast (Endymion paused on its first line for 12,000 frames). |
| 166,686 – end | `0x11` | Crescent Isle on fire. The Shadows fight is event `0x22`, fought from 168,944. |

## The Deep Sky

The Delphinus goes down through the Vortex into a dark world of grey and brown cloud
banks. Enrique's sonar is a screen of its own: an 8 by 9 grid of cells over the map, each
press sending a pulse that reveals the cells round the ship; a cell can hold a hidden
marker (the sonar's "?"), and revealing one sets its story flag (`0x686` to `0x6BB`,
`sonar_map_cursor_explore`, 0x800EC040). The cursor's cell comes from comparing the
ship's x against seven thresholds and its y against eight (0x800EC3EC).

There are no random battles in the Deep Sky. In the port both zone words stay 0 from the
Vortex (35,158) until the ship leaves at 106,514: the ground probe's byte (`0x8034740E`)
and the world map's zone (`lbl_80346CD4`). A soak sailing there from 102,300 met no battle
in 20,000 frames. Dolphin, following the same path, agrees: the world map's zone went
to 0 as the ship neared the Vortex (Dolphin frame 35,175) and the probe's byte at the
descent (36,681), and neither changed again in the Deep Sky.

Against Dolphin on the same path, the Deep Sky looks the same: frames at 40,824 and 43,224
differ by a mean of 6 of 255, from the cloud's motion. Lower down the clouds darken as
the ship sinks, from a mean brightness of 60 at 48,300 to 26 at 48,900, a black frame at
48,950 (a room change: the fog words go to 0 at 48,951), and 24 after it; the port and
Dolphin stay within one level of each other the whole way. Now and then the cloud
lights up for a frame or two, like lightning. The port flashed at 48,650 and one Dolphin
run near 48,624, while a second Dolphin run from an earlier state had no flash at either
frame, so when it flashes isn't kept in step by a follow (even with the random chain
written) and two frames of one can't be compared.

## De Loco's Chameleon

De Loco finds the Delphinus in the dark and attacks with the Chameleon, the ship he
built at Dangral (route 540). Visibility is poor, so Vyse warns that it is hard to hit
from far away. Its moves in the guard run were the **Chameleon Cannon** and its cannon
fire. After the first part, De Loco cannot believe it lost three times, and fires the
**De Loco Harpoon Cannon**: the battle goes on as route 541, where it adds the **De Loco
Torpedo**. When it sinks, the Chameleon burns and De Loco gets away.

The plays in a guard run (the party held, the enemy at full HP; each turn's four rounds,
cannon with its weapon unit, magic with its skill number; from a replay of Endymion's
path that skips his save, so its battles start 24 frames after his):

| Part | Turn | Rounds 1 to 4 |
|---|---|---|
| 540 | 1 | cannon u2, cannon u0, cannon u0, none |
| 540 | 2 | cannon u2, cannon u0, cannon u2, none |
| 540 | 3 | cannon u2, none, cannon u0, Focus |
| 541 | 1 | guard (or cannon u2), magic 2, cannon u1, cannon u0 |
| 541 | 2 | Focus, cannon u1, magic 7, cannon u0 |
| 541 | 3 | Focus, magic 24, magic 24, cannon u0 |

Run with `--check-scripts`, every play of both parts (30) was the one the disc's own
program chose. The first round of 541's first turn is a random rule: one run played
guard there, another cannon u2.

Against Dolphin, from a state at 71,970 on the same path and with the port's random
chain written until the battle's start (72,094), the first turn of 540 differed: Dolphin's
Chameleon played Focus, cannon u1, cannon u0, none, the port's cannon u2, cannon u0,
cannon u0, none. The rest of the battle followed from there. It is not the AI: with the
port's chain written through the first decision frame (73,446), Dolphin's Chameleon chose
the port's four plays exactly. The chains part at the battle's opening. Its data streams
from the disc in ten 128 KiB reads, which Dolphin finishes three frames sooner; the two
ships' guns then start drawing from the chain 2 game loops earlier there (14 draws a
loop), so at the first decision Dolphin's AI drew from a state 28 draws further on
(docs/lessons-learned.md, "Trace disc reads in both to time loads"). 541's first turn
differed the same way (Dolphin: cannon u2, cannon u0, cannon u1, cannon u0), its first
round being the random rule above. Frames of the intros and first turns (45 pairs for
each part) differ by a mean of 3.4 of 255, at most 7.2.


## The Raja

A huge creature of the deep (route 537), fought twice: it flees from the first battle and
comes back. It uses **Luminesce** (a red glow, then lightning over the Delphinus),
**Evasive Action** and **Preparing Attack**; the party's Serpent Torpedo is offered in the
cannon list.

Held in a guard run, the Raja opens with two rounds of nothing, a cannon and a Focus,
then Focus and two cannons, and leaves (route `0x7F`); a few hundred frames later the
fight starts again on the same route, and in the guard runs it kept fleeing and coming
back (537 at 90,047, 96,196 and 101,396 in one run). Endymion met it twice, at 90,023 and
98,256. All 50 plays in the two runs were the disc's program's.

Dolphin's Raja, with the chain free from the battle's start, played nothing, **guard**,
cannon u0, Focus, and then Focus, cannon u0, cannon u0, guard: guards where the port's
played nothing. With the port's chain written until 91,360, past its first decision,
Dolphin's Raja played the port's turn exactly (nothing, nothing, cannon u0, Focus), so
the guards are the random rules the chain chose; the port's own Raja played nothing,
guard, cannon u0, Focus at its third meeting (104,793). The frames of the opening differ by
a mean of 6.5 (44 pairs), at most 10.


## The Blackbeard

Baltor's new ship (route 573), a black galleon. His crew points it out, and the fight
starts on the open sky over the cloud sea. It fires its cannons and the **Vega Cannon**;
the Delphinus replies with its Serpent Torpedo and 5" Cannon.

The Blackbeard fight is short: Baltor guards through his first turn, then Focuses and
fires his cannons, and the battle ends with his ship in flames (2,800 frames in the
guard run; Endymion's took 1,200). Its plays and tables were the disc's.

In Dolphin the Blackbeard's turn after the guard was the port's: Focus, cannon u0, cannon
u0, cannon u0. Dolphin's replay from 118,790 reached the battle 390 frames late (a press
it missed before the fight), so its frames line up with the port's 390 frames on; at that
offset 41 pairs differ by a median of 5.3, the larger ones a camera cut or the command
menu a few frames apart.


## The Shadows

Crescent Isle burns, and the party fights a squad of Shadows (event `0x22`). In the
guard-only fight they cast **Sylenis** (a purple column round a party member), **Wevlen**
(a tall blue whirlwind over the party) and use **Death Strike** and Attack, with Counter
Attacks and Critical Hits.

All 40 decisions in the guard run (the party held from 168,924, Shadows at full HP)
were the ones the disc's program made.

In Dolphin, replaying the guard run from a state at 168,840 with the random chain left free
from the battle's start (168,968), the Shadows' first turn was the port's, and the second
turn differed at its second command (one Shadow chose command 2 where the port's chose
22). With the port's chain written each frame instead, the first 12 commands Dolphin
reached, through the fourth turn, were the port's, the second turn's included; its turns
came 130 to 180 frames after the port's, so the replay ended before the rest. The frames of
the first turn differ by a mean of 7.6 of 255; the two larger ones are the same Sylenis and
command menu a few frames apart.


## Notes for testing here

- A Dolphin follow of this session needs three things (docs/lessons-learned.md). The
  random chain written each frame (`replay --follow-rng`, from the port's `--trace-rng`):
  without it Dolphin's Moonfish at the lookout (about 2,330) is caught later and a
  second time, and the follow never leaves the lookout. Vyse placed and turned every
  frame (`--follow-gap 0`) and A pressed from 2,878 to 2,930 in Dolphin's copy of the
  pad: Endymion's single A at the cabinet in the room with the map table opens a hidden
  door and walks him out (2,979), which Dolphin otherwise misses. And a pad without
  his save (25,411 to 25,615 removed, his position written until the "Return to your
  ship" prompt, everything from his A at 25,734 moved +24 frames), because the save
  menu's held sticks walk him off course.
- Endymion's save from that point (25,605) loads with the Little Jack (ship kind 5) in
  both the port and Dolphin, not the Delphinus, so a replay from it cannot enter the
  Vortex: the port, its pad shifted to the load and the ship placed where Endymion's was,
  followed his path exactly for 12,550 frames and never changed route.
- To compare a ship battle's enemy moves with Dolphin's, write the port's random chain past
  the enemy's first decision (`replay --follow-rng-until`), not only to the battle's start.
  The battles here load their data in a stream of 128 KiB reads that the port finishes a
  few frames after Dolphin, and the guns draw from the chain every loop from the moment
  they exist, so the two chains start the first turn 28 draws apart
  (docs/lessons-learned.md, "Trace disc reads in both to time loads").
- The world map's zone is `lbl_80346CD4`, not the probe's byte (docs/soak-tests.md):
  Endymion flew most of this session's world map in the upper sky, where it is 0.
