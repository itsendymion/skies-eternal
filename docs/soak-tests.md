# Soak tests

A soak test replays one of Endymion's sessions up to a point, then lets the autopilot
wander there for a long stretch with random battles on, to find crashes, hangs and
broken battles the session itself didn't meet. Sessions are recorded with random
battles off (`--no-encounters`), so a soak that only replays the session tests the
scripted battles alone. Turn random battles on for every soak.

## The pieces

- `--encounters-from <frame>` turns random battles on, on foot and on the world map,
  at that frame, as the cheats menu would. Pair it with `--no-encounters` so the
  replay before it stays in step with the recording.
- `--autopilot <file>` takes over from the pad replay (docs/autopilot.md):
  - `at FRAME` hands over at that frame.
  - `roam N` walks on foot; in battle it presses A every 20 frames.
  - `sail N` does the same on the world map, keeping the ship at the altitude it starts
    at. The upper and lower skies have no random battles (the zone grid reads zone 0
    there), so a soak must not climb or dive into them.
  - `roam N guard` / `sail N guard` with `--invincible` let the enemies go through
    all their moves. Not in a ship battle: A on a greyed-out cannon does nothing, so
    `guard` stalls on the first turn that offers one. Drive a ship battle with the ring
    held on Attack ([ship-battle-driving.md](ship-battle-driving.md)).
- `--easy-battles` keeps the party alive through `roam`'s attack-only battles.
- `--frames` ends the run; `tools/run/run.py` reports the exit and any FATAL or
  AddressSanitizer line.

## Choosing where to soak

Random battles happen only where the map has an encounter zone. Watch the zone byte
(0x8034740E) with a cheat line `0+ 32 0x8034740C ?` and pick a stretch where the log
shows `0x00Z00000` with Z non-zero. The route word 0x80311AC4 says where the party is
(0x63 the world map). On the world map that byte is the probe's and the scheduler
ignores it: the zone there is `lbl_80346CD4` (`0+ 32 0x80346CD4 ?`), from the altitude
grid, and it reads 0 in the upper and lower skies. `soak.py zones` lists that one on the
world map (2026-11-19: session 41's list had shown 10,000 frames of "zone 6" sky that
Endymion flew at y = 236, and two sails there met no battle). Pick a start frame where the player has free control: check a
capture there. A menu or a save screen open at the start traps `roam`, which presses
A when it has no control (session 30's fortress soak re-saved for 20,000 frames), so
start the script with a few `press B 4` / `wait 30` pairs.

## Reading the result

Long runs, Dolphin replays above all, go under `tools/run/watch_runs.py --detach`
(`--kill` with the run's process pattern stops one that stalls). It posts a macOS
notification and a line in `build/watch_runs.status` for each run that finishes, fails
(OSFatal, Traceback, FATAL) or goes quiet, without a Claude session watching.

- Battles: watch the mode word 0x803475CC (6 field, 7 battle). Each 6 to 7 after the
  start frame is a battle, and a 7 back to 6 is one that ended. A 7 with no 6 after
  it is a battle that never ended.
- Captures every 300 frames, laid out as a contact sheet, show where the party went
  and whether battles drew right.
- Delete the captures once they're checked.
- Ship and field battles compared with Dolphin: run them with `--guard` (party held,
  enemy at full HP, so it goes through its whole moveset) and list each round's enemy
  move in both, from the move banner. Compare which moves the enemy uses, not only how
  their effects draw. A move set that differs (one move repeated where Dolphin shows
  several, a move Dolphin never plays) is a bug, not RNG: the `.tec` byte-order bug
  (e30bf5dd) hid that way for weeks under `--easy-battles` soaks (docs/lessons-learned.md,
  "Running and verifying").

## tools/soak/soak.py

`zones` lists a session's encounter stretches, `run` does all of the above for one
stretch, and `report` counts each run's battles and flags a hang, a crash or a soak
that met none. The `soak-test` skill (.claude/skills/soak-test) walks through it.

Both `zones` and `run` take `--extra-args '...'`, added to the game's arguments. The
enemy scripts' soaks use `--extra-args '--scripts DIR --check-scripts'`
([enemy-scripts.md](enemy-scripts.md)): any decision, ship play, stats or table that
differs from the disc's stops the run with a FATAL line, and `report` adds the last
counts the check logged.
