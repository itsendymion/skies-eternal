# The replay suite

`tools/regress/regress.py` answers one question on the Mac: does this build play
exactly as another one did? It replays a fixed list of recorded sessions on a build and
compares the results with another build's. A commit that only moves or renames code
(decision 0021) must pass it against main, as well as the same-code check. Dolphin
stays the oracle for whether the game is right; this suite only finds changes.

```
tools/regress/regress.py list
tools/regress/regress.py record [--build PRESET|BINARY] [--label LABEL] [--only a,b] [--extra-args="ARGS"]
tools/regress/regress.py compare [--exact | --state-only] LABEL_A LABEL_B
```

## What a record holds

`record` runs each session through `tools/run/run.py` (so the cap on live runs, shared
with every other session on the Mac, applies) under `--fast --mute`, each from its own
copy of its memory card. Under `build/regress/<label>/<session>/` it keeps:

- `rng.txt`: the `--trace-rng` file, the random-number state after every frame;
- `result.json`: the pixel hash of each capture (PNG bytes can differ for the same
  pixels, so the hash is over the decoded pixels), the hash of every card file after
  the run (with the GCI header's last-written time, +0x28, zeroed: it is the host
  clock), the frames where battles and ship battles started (from two cheat-file
  watches the suite adds), the frame count and the wall-clock time;
- `thumbnails.npz`: the mean colour of each 16x16 cell of each capture;
- `run.log`, `run.out` and the cheat file the run used.

The PNGs are deleted once hashed (they are about 7 MB each); `--keep-captures` keeps
them, for looking at a difference. The label defaults to the checkout's short commit,
with `-dirty` when it has changes; `--build` takes a preset directory under `build/`
(default `macos-release`) or a binary.

`compare` fails unless every session ran in both records, every RNG trace is
byte-identical, every capture pixel-identical and every card file identical. It names
the first frame where the traces part, and the captures that differ.

One allowance: a capture whose pixels differ but whose 16x16 cell means all moved by
less than half a level passes as "within GPU noise", and `compare` names it.
Runs of one binary on one commit differ that way at a few frames where new shaders
come into use (opening 21500, the battle starting; s35-sail 16500 and 18000): two
pixels one level apart, three variants in four runs (2026-11-14). The RNG traces never
differed. Any single pixel that moves by 128 levels or more still fails, and `--exact`
fails on any difference.

Captures avoid the hideout corridor's torches: under load, a torch there showed another
cell of its flame animation in one run of three (shop 2310), which is more than noise
(docs/lessons-learned.md). A new session should be recorded twice, alongside other runs,
and compared with itself before its capture frames are trusted.

## The sessions

The list is `tools/regress/sessions.json`. Each entry names its card (a folder holding
`USA/Card A`, or `null` for an empty card), a `--press` route, a `--replay-pad`
recording, cheat files, an autopilot file or text, extra arguments, the frame count
and the capture frames. `{repo}` is this checkout and `{play}` Endymion's play folder
(`SKIES_PLAY`, default `~/projects/skies-play`). The disc and font come from
`SKIES_DISC` and `SKIES_FONT`, with play.sh's defaults.

| Session | Frames | Covers |
| --- | ---: | --- |
| `opening` | 35,000 | Boot, title, New Game on an empty card, the opening's scripted battles, a random battle, Antonio, the Little Jack, the world map |
| `shop` | 4,700 | A load from the card's second save, the walk to Erinn's shop in Pirate Isle's hideout, a buy and a sell |
| `s35` | 70,141 | Endymion's session 35 whole: a load, menus, the deck boss battle (12114), two ship battles (29644 and 40356), a battle at 51827, four saves |
| `s35-sail` | 18,700 | Session 35 to 13500, then sailing with random battles on and the party held: a random battle with spells |
| `s37` | 70,200 | Endymion's session 37 whole: three Tenkou fights, the world map, the Valuan ship's deck soldiers, Red Guards and Muraji, two ship battles (the Draco at 42078 and Bluheim at 50779), the world map again |

`shop`, `s35`, `s35-sail` and `s37` use Endymion's own recordings (`card-start4`,
`card35`, `pad35.txt`, `pad35-r1.txt`, `cheat35.txt`, `card37`, `pad37-r1.txt`,
`cheat37.txt`), which stay out of git; on a machine without them those sessions are
skipped with the missing path, and `compare` reports them as skipped in both.

A fix that changes how long a battle lasts leaves a recorded pad's later presses at the
wrong moments. `s35` replays `pad35-r1.txt`, session 35's pad re-timed after e30bf5dd
(the ship battles' enemy AI rules read in host order, 2026-11-17) made both ship battles
and the deck battle end at other frames: +168 from recorded frame 32,888, −493 from
42,248 and −234 from 53,843 (`pad35-r1.md` beside it says how each was found). Before
that, every record of `s35` stopped meeting the second ship battle. `s35-sail` stops at
13,500 and still replays `pad35.txt`. `s37` replays `pad37-r1.txt`, re-timed +495 from
recorded frame 52,786 for the same fix (Bluheim ends later; the Draco's earlier end is
absorbed by the scene after it, which waits for a press). Re-time a pad the same way when a fix moves a
battle's end (docs/lessons-learned.md, "A pad replayed from a mid-session save drifts at every battle's end").

A session is worth adding when it reaches code the others don't; keep the whole suite
short enough to run on every move.

A full record takes about 12 minutes on Endymion's Mac with the default `--jobs 2`
(estimated from the sessions' own times: `s35` alone is 524 s; `s37` 340 s; `opening`
247 s, `s35-sail` 130 s, `shop` 33 s; 2026-11-14, `s37` 2026-12-09).
Ship battles show in `result.json` as `ship_battles` (the route word reaches 500); they
don't set the battle mode word.

## Using it for a move

1. Build main and the change in their own worktrees (the same preset).
2. `regress.py record --build <main's binary> --label main-<commit>` and
   `regress.py record --build <the change's binary>` (the default label is the
   checkout's commit).
3. `regress.py compare main-<commit> <commit>`. Anything but PASS: the move changed
   behaviour. Record again with `--keep-captures --only <session>` to look.

A record of main can be reused for every change on top of the same main.

## Using it with the function trace build

On a function trace build (`macos-trace`, [coverage.md](coverage.md)), `record` takes
three more options, each writing into the session's folder: `--coverage` keeps
`coverage.txt` (every game function that ran, its calls, first and last frame and
callers; `tools/coverage/report.py build/regress/<label>` makes the index of them),
`--trace-fn NAMES` keeps `trace-fn.txt` (each call's arguments and result), and
`--knock-out NAMES` skips functions. The run's timeout is tripled for these. A trace
build replays exactly as a normal build of the same commit (it changes no game code);
compare a knocked-out record with the trace build's own record, not with main's.

## Using it for a looks-only option

An option that should change only what is drawn (`--day-night`, for one) must leave the
game's state alone. `record --extra-args="--day-night=4"` adds flags (the `=` is needed, since the value starts with `--`) to every session
(environment variables such as `SKIES_DAY_NIGHT` pass through to the runs), and
`compare --state-only` checks the RNG traces and card files and lists the captures that
differ instead of failing on them. Record the change once with the option off and
compare it with main as usual: that is the option's "off changes nothing" check.

Builds made in a worktree become the newest on the Mac, and `tools/run/play.sh` plays
the newest build. Set a verification build's time back (`touch -t`) so Endymion's next
session doesn't pick it up.
