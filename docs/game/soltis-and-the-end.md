# Valua, the Hydra, Soltis and the end

The last two sessions of the first playthrough. In session 43 (2026-11-20), Crescent Isle
counts its losses after the Shadows' attack, Galcian and Belleza talk on his ship, and in
Valua's palace Enrique stands up to his mother. Session 44 (the same day) runs from the
Great Silver Shrine to the credits:
- Galcian takes the crystals;
- the party fights Vigoro and a guardian machine;
- the Rains of Destruction fall on Valua;
- the armada battles end aboard the Hydra against Galcian;
- Gadianos guards Soltis;
- Ramirez, Zelos and the ending follow.

Everything here comes from runs of the port and from Dolphin running the same fights,
unless it says otherwise:
- the sessions' replays;
- soaks with random battles on;
- guard-only fights;
- battles posted from Endymion's own saves.

## The route

Session 43 (21,191 frames, from Endymion's card at the session's start):

| Port frames | Route (`0x80311AC4`) | What happens |
|---|---|---|
| 1,062 – 9,158 | `0x11` | Crescent Isle after the attack: Ramirez burned the flag, Fina in the meeting room, Gilder and Aika clearing the rubble. |
| 9,158 – 11,095 | `0x7E` | Galcian and Belleza (the Rains of Destruction). |
| 11,095 – 14,521 | `0x11` | Fina at sunset: she has a piece of the Silver Crystal inside her. |
| 14,521 – 20,056 | `0xE6` | Valua's throne room: Teodora, Alfonso, and Enrique against his mother. |
| 20,056 – end | `0x11` | Crescent Isle; Endymion saves (21,191). |

There are no encounter zones in session 43: the probe's byte and the world map's zone
stay 0 throughout, so it has no soak stretch.

Session 44 (314,000 frames):

| Port frames | Route | What happens |
|---|---|---|
| 785 – 4,172 | `0x11`, `0x63`, `0xFA` | Crescent Isle, the world map, a scene. |
| 4,172 – 42,918 | `0x1C`, `0xFA` | The Great Silver Shrine: Galcian and Ramirez take the Moon Crystals (scenes on `0xFA` between). |
| 49,721 – 70,919 | `0x7E` | Metal halls, ladders and corridors, the route session 40 used for the Valuan fortress. Vigoro is event `0x1B` (63,738). |
| 70,919 – 92,064 | `0x83` | Purple circuitry ("What is that?!"). A guardian machine and its Eliminators are event `0x1C` (84,748). |
| 92,064 – 124,215 | `0x7E`, `0xFA`, `0x63`, `0xF9` | The way out, Upper City scenes, Galcian triumphant. |
| 124,215 – 153,321 | `0x11` | Crescent Isle: the Rains of Destruction have fallen on Valua. |
| 153,321 – 175,163 | `0xFA`, `0xF9`, `0x22` | The armada sets out. Ship battles `0x21F` (543, 163,055), `0x220` (544, 165,068) and `0x221` (545, the Hydra, 170,285). |
| 175,163 – 200,955 | `0x82` | Aboard the Hydra. Hydra Elites, event `0x42` (191,472); Galcian, event `0x33` (196,226). |
| 200,955 – 215,768 | `0x83`, `0xF9`, `0x22`, `0x63` | The Hydra falls; the ship battle against Gadianos, `0x247` (583, 213,750). |
| 215,768 – 268,290 | `0x83`, `0x67` | Soltis. Endymion saves (about 220,000 to 230,000). The Banes (event `0xA2`, 251,452) and Ramirez (event `0x34`, 266,697). |
| 268,290 – 287,511 | `0xFA`, `0x223` | Zelos: the ship battle `0x223` (547, 275,443) and the Moonstone Cannon. |
| 287,511 – 289,593 | `0xFA` | The last battle (event `0x35`). |
| 289,593 – 313,719 | `0xFA` | The ending, then the credits from 303,469 (the main mode word `0x803475CC` reads 9 for them). "Presented by SEGA" is frame 313,500, and the title screen (`0x12B`) follows at 313,719. |

Between the two visits to the Shrine (`0xFA`, 16,960 to 30,702), the Elder Prime tells how
Zelos was made and sealed. Its pictures change through fades to white:
- **Where:** in the port's replay, 23,800, 24,400 and 25,000 are white or flat grey frames.
- **Why it's fine:** they sit between the throne room, the Moons and the seal. These are the
  scene's own transitions, not a lost frame.

## Soaks

Four stretches of session 44 ran with random battles on (20,000 frames each, `soak.py`), plus
one where the disc gives no battles. All exited cleanly, and every table, record and decision
`--check-scripts` saw was the disc's:

| From | Where | Battles | Enemies seen |
|---|---|---|---|
| 60,000 | `0x7E`, the metal halls | 9 (the last one cut off by the stretch's end) | Lurgel Tanks, Berserkers |
| 120,500 | the world map, sailing | 5 (the last cut off) | Pincers, Thorkryn |
| 190,000 | `0x82`, the Hydra | 5 | Assassins, Marauders; Crystales, Death Strike |
| 235,000 | `0x67` in Soltis | 0 | |
| 255,500 | `0x83`, Soltis | 6 | Dorntak, Telsor, Hunters |

The stretch at 235,000 meets nothing because the disc gives that floor no battles.
- **Route and zone:** `0x67` is map 103. The autopilot stood in zone 8 for the whole run.
- **The rate tables:** map 103's (`a103b`, `a103c`, extracted with `--extract-scripts`) have records for zones 1 to 7 only, so zone 8 cannot start a battle.

## The bosses through every phase

A boss held at full HP only ever shows its opening phase, so every boss of sessions 43 and
44 was fought again with its HP falling through every phase, in the port and in Dolphin,
from the same save:
- **The save and the request:** Endymion's save before the boss, alone on a card, and the
  battle request posted at frame 2,500 (the words are under each boss; see the notes below).
- **The party:** held at 9999 HP (`--sturdy-from 2490`, in both games), every turn a plain
  Attack (the autopilot's `attack-until`). An instant knock-out (Eternum) is spared in both
  (the port's hold in `battle_member_retire_defeated`; in Dolphin a breakpoint there).
- **The pace:** each party round takes 3 to 8% of the boss's maximum, so each 10% band of
  its HP gets two to four enemy decisions. Where plain Attacks were too strong or too weak,
  the boss's HP was scaled or held by a cheat, the same file in both games (under each boss).
- **The random chain:** the battle seed is the port's (`--seeds`), and the port's random
  state is written into Dolphin until the battle starts; from there each game draws its own.
- **Checking:** every enemy decision ran the disc's program beside the Lua
  (`--check-scripts`), and the enemy command records (`0x80309174 + slot * 0x20`) and HP
  were watched in both games, so each round's move and HP can be set side by side.

Every enemy decision in the port's runs was the disc's, and no run had a FATAL line.

| Boss | Port: defeated at | Rounds | Decisions per 10% band (100% down to 0) | Dolphin |
|---|---|---|---|---|
| Vigoro | 26,259 | 22 | 3 3 2 2 2 2 3 1 2 2 | the same move at every round, at the same HP; defeated |
| The guardian machine | 30,234 | 26 | 3 3 3 2 3 2 2 3 3 2 | the same at every round; defeated |
| The Hydra Elites (first Elite) | 46,243 (the first) | 29 | 4 3 3 3 2 3 3 2 4 2 | the first Elite's 29 decisions the same, at the same HP; defeated in both |
| Galcian | 46,163 | 33 | 4 4 3 3 4 3 2 4 3 3 | the same move at every round, at the same HP; defeated at 46,163 in both |
| The Banes (Lord Bane) | 54,781 | 30 | 4 3 3 2 3 2 3 3 3 4 | every decision the same in all four slots (105); defeated in both |
| Ramirez | 53,067 | 31 | 4 3 3 2 4 3 3 3 3 3 | every decision the same, at the same HP (31); defeated in both |
| The last battle | 63,863 | 41 | 2 5 4 5 2 4 4 5 4 6 | every decision the same move at the same HP (41); defeated in both |
| Zelos (ship battle) | 96,178 | 90 plays | by turn, not HP | turns 1–5 exact, then 12 more hull hits to the point; parted when Dolphin's party played another card; Zelos fell in both |

## Vigoro

Vigoro's last fight (event `0x1B`, stage `0x34`, transition word -1; save 42,668). His moves:
**Cannon Fire** (move `0x1B`), **Random Fire** (`0x11`) and Attack.
- **By HP:** Cannon Fire twice and an Attack above 90%. Random Fire takes over from about
  80%, alternating with Attacks, and Cannon Fire comes back below 10%.
- **Pace:** plain Attacks took 3.9% a round.
- **Against Dolphin:** all 22 rounds the same, at the same HP, and Vigoro fell in both.
  Earlier runs held the party only from outside (`--invincible-from`). Cannon Fire then
  knocked out a member in Dolphin in round 2 that the port's hold kept up, and the rounds
  parted from there. `--sturdy-from` (9999 HP) fixed it.

## The guardian machine

A machine in the purple hall, with Eliminators (event `0x1C`, stage `0x35`; save 70,724).
Its moves: **Target Search** (move `0x9`), **Blaster** (`0x63`), **Laser Blast** (`0x1F`) and
Attack.
- **By HP:** all four through the whole fight. Target Search and Blaster lead above 70%,
  Attacks are more common from 70% down, and Laser Blast appears above 60% only.
- **Against Dolphin:** all 26 rounds the same, at the same HP; defeated in both.

## The Hydra and Galcian

On the Hydra, the **Hydra Elites** (event `0x42`, stage `0x5A`, transition 1; save 177,776).
Each has only 1,759 HP, so a single hit took a third of one.
- **The pace:** lowering attack power had no effect (0x40 and 0x80 at battle member +0x82
  gave identical fights). Instead each Elite's HP and maximum were set to ten times their own (17,590)
  at frame 2,600 (`build/hp10_hydra.txt`), so a round took 3.3%.
- **What the first Elite does:** **Death Tackle** (move `0x77`) and guard at the top, **Sonic
  Wave** (`0xFB`) at 70–90%, **Electrulen** (magic 35) at 30–70%, Attacks throughout, and
  Death Tackle and Sonic Wave again below 20%. The party attacks
  one Elite at a time, so the second reached the 10–20% band and the third stayed above 90%
  by the run's end (72,500).
- **Against Dolphin:** the first Elite's 29 decisions the same move at the same HP, down to its defeat (Dolphin's run stopped at the port's frame 50,000). The second and third Elites' first 31 decisions each, all Dolphin reached by then, were the same too. The old run at the Elites' own HP had matched its 22 decisions as well.

Electrulen turns the battlefield black: the caster stands on a yellow-green circuit floor
in the dark, under a ball of lightning. Dolphin draws the same.

Galcian (event `0x33`, stage `0x39`, transition -1; save 193,725) uses **Terminal** (move
`0x17`, a sword blow that throws the party into a whirlwind), **Devolver** (`0x18`),
**Eternes** (magic 18), **Eternum** (magic 19) and **Electrulen** (magic 35).
- **By HP:** Terminal every few turns down to about 20%, Devolver now and then, and the
  three spells between. Below 12% he casts only Electrulen.
- **Pace:** plain Attacks took 3.1% a round.
- **Against Dolphin:** all 33 rounds the same, at the same HP, and Galcian fell at the port's frame 46,163 in both. Eternum and Eternes knocked out party members 16 times in Dolphin's run (each Eternes took three or all four at once), and each time the breakpoint put the member back up, as the port's hold does.

## The Banes

In Soltis, Lord Bane and three enemies of a second record (enemy 251, 2,526 HP each)
fight the party a last time, in an octagonal arena of grey stone
(event `0xA2`, stage `0x89`, transition 2; save 216,634).
- **Lord Bane (slot 4):** **Pipes of Doom** (move `0x124`), **Explosive Powder** (`0x125`),
  **Medicine Box** (`0x127`), **Vase of Echos** (`0x128`), Attack and guard. Vase of Echos
  fills the 40–60% bands, and Explosive Powder the last 20%.
- **The other three:** **Burst** (move `0x16`), Attack and guard, in every band.
- **The pace:** at the party's levels (32 and 33) Medicine Box heals more than plain
  Attacks take, even with attack power at +0x82 held at 999. So a cheat holds each enemy's HP at 95, 85 … 5%
  of its maximum for 5,000 frames each from frame 2,600, then at 1 until the next hit
  (`build/sched_banes.txt`). Dolphin replays the same file.
- **Against Dolphin:** every one of the port's decisions the same in all four slots (Lord Bane 30, the others 30, 24 and 21), and the Banes fell in both. The first Dolphin run, with the port's schedule as it was, matched through round 19 and then parted. The schedule steps by frame, and Dolphin reaches each decision later (about 1,560 frames by round 20), so its round-20 decisions read the 25% step where the port's read 35%, and the Banes choose by band. The second run moved each step onto Dolphin's own decision times (`build/tools/remapsched.py`: the same fraction of the way between the same two decisions), and every decision read the port's band. Past the last matched decision the step times are extrapolated, so Dolphin's last step (5%) lasted a little longer and it made 4 decisions more there before the Banes fell.

## Ramirez

Ramirez fights alone on a round platform of blue circuitry (event `0x34`, stage `0x3E`,
transition 7; save 264,734). His moves:

| Move | Id in the command record |
|---|---|
| **Silver Eclipse** | move `0x5A` |
| **Silver Tundra** | move `0x30` |
| **Lunar Blessing** | move `0x5E` |
| **Drilnos** | magic 5 |
| **Eternum** | magic 19 |

- **By HP:** Lunar Blessing only above 90%. Eternum comes at 80–90%, 50–60% and below
  10%. Silver Tundra stops below 40%, and from there Silver Eclipse and Drilnos alternate.
- **The pace:** like the Banes, he outheals plain Attacks (Lunar Blessing and his own
  regeneration), so his HP is held at each band in turn (`build/sched_ramirez.txt`). A
  schedule whose last band was 2% let him regenerate out of it; the last band holds 1.
- **Against Dolphin:** all 31 of the port's decisions the same move at the same HP, and Ramirez fell in both. The first run, with the port's schedule as it was, also chose the same move every round, but Dolphin reaches each decision later (2,410 frames by the end), so from round 7 some of its decisions read the band below the port's, and the schedule's last step ended the fight before a 31st. The second run moved the steps onto Dolphin's decision times (`remapsched.py`, as for the Banes), and every decision read the port's band; the extrapolated last step held a little longer, and Dolphin made 2 decisions more at 5%. Eternum knocked out a member 3 or 4 times in each run, each spared at the breakpoint as the port's hold spares it.

Silver Eclipse is the one that looks broken and isn't. The screen goes to a flat grey,
then shatters into white and black shards before the blow lands.

## Zelos and the last battle

Zelos, the Gigas of the Silver Moon, is fought as a ship battle (route `0x223`, 547). The
full fight was driven from the ending replay's state at 12,800 (the cycling drive, the
Delphinus held from 12,900, Zelos's hull of 240,000 left to fall), and Zelos sank at 96,178.
Its phases, in the port's captures:
- **The armoured sphere** (to about 27,000), casting **Driln**, **Quika**, **Crystalen**,
  **Pyrulen**, **Wevlum** and **Electrulen** (its cards' magic 4, 13, 29, 30, 31 and 35), and
  guarding.
- **The first choice** ("Attack from the front" or "from the side", 24,000).
- **The shell opens** into petals, and **Great Moon Ray** (33,000 and 51,000).
- **The second choice** ("Keep our distance" or "Close in on Zelos", 42,000).
- **Judgement** (57,000) and **Moon Lament** (72,000 and 90,000).
- **The end:** it bursts at 96,000, and Ramirez is fused with its remains.

The ship plays were all the disc's (`--check-scripts`).
- **Against Dolphin:** with the stats cheat, turns 1–5 match exactly, card for card and
  hull for hull. From turn 6, Dolphin's game lags in the heavy effects and ends a scene a few
  draws short, so the run writes the port's random state in at each drawing call
  (`--rng-break`, paired by actor and, where a stop goes unseen, by state). With it the next
  12 hull hits after the checkpoint were the same to the point, down to 115,830. At the
  13th the two games parted: on the slot-1 turn the port's party card did 3,210 and Dolphin's
  nothing, and on the next turn Dolphin's roll ran from the port's own random state
  (e31500fc) with a power of 225 where the port's was 285. That power is the card's, from
  the game's tables, plus the ship's (`ship_card_damage_roll`'s caller, 0x80146828), so
  Dolphin's party played another card: the party's picks are the replayed pad, and Dolphin
  had let most of that turn's stops go by unseen. Zelos fell in both. A probe at turn 6 saw
  retail make every call the port makes, each at the port's state; no traced input differed
  until the card.

The last battle is Ramirez fused with Zelos's remains on the Delphinus's deck (event `0x35`,
stage `0x2A`, transition 7). His moves: **Silver Binds** (move `0x54`, the screen torn into
streaks and a white flash), **Silver Nightmare** (`0x53`), **Destruction** (`0x56`),
**Drilnos** (magic 5), **Eternum** (magic 19) and Attack.
- **By HP** (of the 12,000 below): Drilnos opens; Silver Binds and Attacks hold 70–100%;
  Silver Nightmare, Destruction and Eternum come in below 70%, and Silver Binds and Drilnos
  fill the last 20%.
- **The pace:** plain Attacks barely dent his 24,001 HP, so his HP and maximum were set to
  12,000 at frame 2,560 (`build/power_final.txt`, which also holds attack power at +0x82 at
  999). The fight runs 41 rounds at 1.7% a round (at most 7.8%).
- **Against Dolphin:** all 41 of the port's decisions the same move at the same HP, from
  Drilnos at 50% to the last at 0%, and the battle ended in both. The boss's decisions and
  every Attack's draws are re-synced (`--rng-break` on `battle_ai_assign_enemy_command` and
  `battle_attack_power_and_hit`, paired by actor and, where a stop goes unseen, by state).
  The first runs parted at round 15 (no re-sync: Destruction in the port, Silver Binds in
  Dolphin) and at round 24 (a boss attack the harness let go by unseen at port frame 8,115,
  after which each boss write took the one before its own); neither was the port's.

## The ending against Dolphin

The ending was replayed from Endymion's save at 264,734 in the port (its pad re-timed, see
the notes below) and followed in Dolphin with the port's position and random chain:
- **Route:** Ramirez, Zelos, the last battle, the scenes on the Delphinus and in each
  town, the credits and the title screen.
- **How it was run:** easy battles in both, since the boss moves were compared separately.

**The Zelos battle in Dolphin.** Endymion's presses landed on a greyed-out 5" Cannon there,
and the replay waited in the menu.
- **The fix:** resuming from a state saved before Zelos, with the cycling drive for the
  battle (A, Down × k, A).
- **The result:** Dolphin left the battle at the port's frame, 15,435.

| Frames from the load | Pairs | Mean difference (of 255) |
|---|---|---|
| 15,500 – 39,700, the last battle and the ending's scenes | 115 | median 4.2, at most 49.5 |
| 39,700 – 46,000, the credits | 43 | median 3.3, at most 4.6 |

The larger differences in the scenes (up to 49) are the same shot with the camera or a
character a few frames apart, and the last battle's turns, which run on their own timing.

## Ship battles

Each ship battle was driven by its own guard run: the enemy at full HP, the Delphinus
choosing plays each turn (docs/ship-battle-driving.md).
- **The armada's three battles (543, 544, 545)** run straight on, one into the next. In 545
  the Hydra fires the **Hydra Ray**, **Hydra Launcher** and **Evasive Action**; the
  Delphinus has the Yamato Spirit (from the Armada), Serpent Torpedo and 5" Cannon.
- **Gadianos (583)** guards Soltis and fires the **Jedos Ray** and **Jeda Beam**.

Every enemy ship play in the four runs was the one the disc's program chose.

## Notes for testing here

- **Comparing a boss without a whole-session follow.** A Dolphin follow of session 44 from
  its start runs at 1 to 10 frames a second, far too slow for 314,000 frames. Instead, load
  one of Endymion's saves from the session (`skies-play/card44-saves/FRAME-TIME`, the file
  `8P-GEAE-SA_LEGENDS.000.gci`) on a card holding only that file, in both games:
  - **The load:** START at 600, 700 and 1,300, then A at 1,520, 1,700, 1,860 and 2,010 loads it. Control comes at about 2,200 to 2,600.
  - **The request:** write the battle request at 2,500, in the order `encounter_request_battle` (0x800C1A34) writes it: `0x803473D0`, `0x803473CC`, `0x803473C8`, `0x803473D8`, and the pending word `0x803473D4` = 1 last. The words for each boss are in the sections above (`D0` = `CC` = the event, `C8` = the stage). `D8` only chooses the transition into the battle (the selection `field_mode_machine` passes to `encounter_transition_step_cleared`). The game posts -1 for Vigoro and Galcian, 1 for the Hydra Elites, 2 for the Banes and 7 for Ramirez and the last battle; another value changes only the wipe.
  - **Recording:** record the port's pad, position and random chain, and replay them in Dolphin with `--follow-rng`.
  - **Comparing:** watch the enemy command records (`0x80309174 + slot * 0x20`, the first enemy at `0x803091F4`; kind 12 is a move, its id the halfword at +6). Writing the chain every frame through a battle makes the picks part after a few rounds, because turns fall later in Dolphin. Write it only until the battle starts (`--follow-rng-until`), and each game then draws the same numbers for the whole fight (see the next note).
- **Full-phase fights: what kept the two games together.**
  - **Stop the random writes in a quiet frame.** Dolphin's frame starts part-way through the
    game's, so a stop where the port draws several numbers a frame (Zelos's opening, seven a
    frame) leaves Dolphin a draw ahead or behind. Pick a frame where the port's `rng.txt`
    doesn't change.
  - **Check the party's stats before the fight.** Written every frame, the chain reaches
    Dolphin's late screens at the wrong draw: Dolphin's level-ups after Ramirez came 8 frames
    after the port's and rolled Aika's attack 128 instead of 127, and Zelos's hits then
    differed by 20. Write the port's stats into Dolphin before the battle (the Zelos cheat).
  - **Pace with HP, not power.** Plain Attacks took a third of a Hydra Elite a hit; lowering
    its defence (+0x82) changed nothing. Ten times its HP (the same cheat in both games) gave
    3.3% a round.
  - **A healer needs a schedule.** The Banes and Ramirez heal faster than Attacks hurt, so their
    HP was written down in steps by frame. Dolphin reaches each decision later (1,560 frames
    by the Banes' twentieth round), so the same file lands its steps between other decisions:
    the first Banes run parted at round 19. `tools/oracle/remapsched.py` rewrites the
    schedule for Dolphin, moving each step to the same fraction of the way between the same
    two decisions (`phases.py` lists both games' decisions and HP); with it, every one of the
    Banes' 105 decisions and Ramirez's 31 matched.
  - **Re-sync the chain at the call that draws, not at a frame.** Where Dolphin's game lags (a
    heavy effect, seven draws a frame), it ends a scene a few draws short, and a round's rolls
    come in the very frame the effect ends, before any quiet frame. `--rng-break ADDRESS FILE`
    writes the port's state at each listed call of a drawing function (from a SKIESDBG trace
    of the port: `PORT_FRAME STATE` lines). Every function that draws needs its own break
    (Zelos: the damage roll, the enemy's play, the miss roll, the party's play and the clash);
    a third column, the actor (r3, or the register `ADDRESS:rN` names), pairs each write with
    that actor's call, since Dolphin can resolve a round's actions in another order; and
    `--rng-break-window` drops a state once Dolphin is past it, where the port made a call
    that Dolphin didn't. Before reading a drift as the port's, count each function's
    breakpoint hits per turn against the port's trace: two harness faults (a frame's states
    sorted by value, and stops resumed unseen) looked like the games parting. Dolphin also
    let some stops go by unseen, a different set each run: races in the Dolphin AI build,
    found and fixed on 2026-11-21 ([lessons/dolphin-unseen-stops.md](../lessons/dolphin-unseen-stops.md));
    the replay of the last battle from frame 20,000 lost three states on the old build and
    none on the fixed one. The replay still pairs past a missed stop by state and says so
    in its log ("a call not seen").
  - **An instant knock-out gets past an HP hold.** Eternum sets HP to 0 and retires the member
    in the same call, so writing 9999 each frame came too late. `--sturdy-from` now also spares
    a member at a breakpoint on `battle_member_retire_defeated` (0x8002BC4C), as the port's
    hold does.
- **`oracle.py replay --sync` takes every `?` watch in the port's log as a sync word.**
  Filter the command-record watches out of the log you give it, or the replay waits on
  words that change at other frames in Dolphin and stalls.
- **Replaying the ending from Endymion's save at 264,734.** A battle started from a fresh
  load ends at another frame than in the session. Endymion's pad therefore drifts after
  each battle, and the replay stalled in Zelos's ship battle. Re-time the pad piecewise at
  each battle's end. In the port's frames from the load, the shifts were −393 from 5,955,
  −441 from 6,220 and −1,610 from 27,523. With them the replay meets Ramirez at 4,627,
  Zelos at 12,932, the last battle at 25,000 and the credits at 39,789.
- **Drive Zelos in Dolphin; don't replay Endymion's presses.** In Dolphin they reached Gilder's cannon list with the cursor on a greyed-out 5" Cannon, and `--mash-late` pressed A on it for 2,000 frames. A pad with the cycling drive for the battle (A, Down × k, A, as `padship.py` builds; Endymion's presses again from its end) took Dolphin out of it at the port's frame.
- **Capture lists from `seq -s,` on macOS end in a comma**, which `oracle.py` rejects.
  Strip it.
- **Zone checks:** map 103 (`0x67`) has no battles in zone 8 (see Soaks); a soak there
  meeting nothing is the disc's data, not a hang.
