#!/usr/bin/env python3
"""From a new game to the save session 5 starts from, unattended: the start of the automated playthrough.

    hole.py            all three runs (about 20 minutes on the Mac)
    hole.py --last     only the last, from the files the first two left

1. The opening (tools/routes/opening-pirate-isle.txt) on an empty card, then sail.ap onto the place session 3 starts
   from, recorded with --record-pad.
2. Session 3 (pad3.txt) from card-start3, to the control its arrival scene hands over, with --trace-pos: its places.
3. One pad: the first run's to its end, then pad3's presses from its first A on the world map (frame 924) to that
   control (7347), moved to follow; with those places (--replay-places keeps the scene's presses in step), then
   hole.ap (`at end`): Pirate Isle, Dyne's office, the night, the morning and the save at Shrine Island.

Needs the macos-trace-follow build (src/devtools/follow.c). Results in build/vita-game/hole (never in git): card/ is
the card session 5 plays from (`follow.py --keep 5=build/vita-game/hole/card`).
"""
import pathlib
import re
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parents[2]
OUT = REPO / "build/vita-game/hole"
PLAY = pathlib.Path.home() / "projects/skies-play"
DISC = REPO / "build/vita-game/disc.iso"
ARRIVAL, FREE = 924, 7347  # pad3.txt: the A that enters Pirate Isle; the control after its arrival scene


def run(name, frames, card, *args):
    out = OUT / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    if card:
        shutil.copytree(card, out / "card", ignore=shutil.ignore_patterns("_deleted"))
    else:
        (out / "card").mkdir()
    command = [sys.executable, REPO / "tools/run/run.py", "--build", "macos-trace-follow", "--name", f"hole-{name}",
               "--log", out / "run.log", "--timeout", "6000", "--max-running", "9", "--", "--disc", DISC, "--fast",
               "--mute", "--save-anywhere", "--card-dir", out / "card", "--frames", str(frames),
               "--trace-pos", out / "pos.txt", "--trace-events", out / "events.txt", *args]
    subprocess.run([str(c) for c in command], cwd=REPO, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    return out


def lines(path):
    return [line for line in path.read_text().splitlines() if line and not line.startswith("#")]


def main():
    if "--last" not in sys.argv:
        opening = run("opening", 36200, None, "--press", (REPO / "tools/routes/opening-pirate-isle.txt").read_text().strip(),
                      "--cheat", HERE / "opening.cheat", "--autopilot", HERE / "sail.ap",
                      "--record-pad", OUT / "opening/pad.txt")
        done = re.findall(r"frame (\d+): done at", (opening / "run.log").read_text())
        if not done:
            sys.exit("the sail did not finish: build/vita-game/hole/opening/run.log")
        (OUT / "arrival.txt").write_text(str(int(done[-1]) + 7) + "\n")
        run("session3", FREE + 60, PLAY / "card-start3", "--replay-pad", PLAY / "pad3.txt")
    arrival = int((OUT / "arrival.txt").read_text())
    shift = arrival - ARRIVAL
    pad = [l for l in lines(OUT / "opening/pad.txt") if int(l.split()[0]) < arrival]
    places = [l for l in lines(OUT / "opening/pos.txt") if int(l.split()[0]) < arrival]
    for line in lines(PLAY / "pad3.txt"):
        frame, rest = line.split(None, 1)
        if ARRIVAL <= int(frame) < FREE:
            pad.append(f"{int(frame) + shift} {rest}")
    pad.append(f"{FREE + shift} 0000 0 0 0 0 0 0 0 0")
    for line in lines(OUT / "session3/pos.txt"):
        frame, rest = line.split(None, 1)
        if ARRIVAL <= int(frame) <= FREE:
            places.append(f"{int(frame) + shift} {rest}")
    OUT.joinpath("pad.txt").write_text("\n".join(pad) + "\n")
    OUT.joinpath("places.txt").write_text("\n".join(places) + "\n")
    last = run("hole", arrival + 28000, None, "--replay-pad", OUT / "pad.txt", "--replay-places", OUT / "places.txt",
               "--cheat", HERE / "opening.cheat", "--autopilot", HERE / "hole.ap", "--record-pad", OUT / "hole/pad-now.txt")
    shutil.rmtree(OUT / "card", ignore_errors=True)
    shutil.copytree(last / "card", OUT / "card")
    log = (last / "run.log").read_text()
    print("\n".join(re.findall(r"autopilot\] (frame \d+: .*(?:stuck|off|no path|done at).*)", log)[-4:]))
    files = sorted((OUT / "card").glob("*/*/*.gci"))
    print("the card session 5 loads:" if files else "no save: build/vita-game/hole/hole/run.log", *(f.name for f in files))


main()
