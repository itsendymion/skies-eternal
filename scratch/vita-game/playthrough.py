#!/usr/bin/env python3
"""Replays the owner's recorded play sessions (SKIES_PLAY: padN.txt, cardN, argsN.txt, cheatN.txt) in the emulator with the
drawing on, to make the shaders of every place they went: the emulator keeps them, and play.py shaders sends them.
A session recorded with an older build may leave its path; it still shows places.
    playthrough.py N...      (0: nobody presses anything, so the title's demonstration plays)
Works on copies; nothing of the owner's is written to."""
import re
import sys
import time

import sessions as S


def made():
    return len(list((S.DATA / "shaders").glob("*.gxp")))


for n in sys.argv[1:]:
    pad = S.PLAY / f"pad{n}.txt"
    last = int(pad.read_text().split("\n")[-2].split()[0]) if n != "0" else 12000
    card, args, cheat = (S.PLAY / name for name in (f"card{n}", f"args{n}.txt", f"cheat{n}.txt"))
    session = {"name": f"play-{n}", "card": str(card) if card.exists() else None, "replay_pad": str(pad) if n != "0" else None, "frames": last + 60, "draw": True,
               "cheat": [str(cheat)] if cheat.exists() else None, "args": ["--save-anywhere"] + (args.read_text().split() if args.exists() else ["--no-encounters"])}
    before, out = made(), S.BUILD / "sessions" / session["name"] / "emulator"
    began = time.time()
    S.in_emulator(session, out)
    errors = (out / "errors.txt").read_text(errors="replace")
    rng = (out / "rng.txt").read_text().splitlines() if (out / "rng.txt").exists() else []
    places = len({line.split()[-1] for line in re.findall(r"route \d+", errors)})
    print(f"session {n}: {len(rng)} of {session['frames']} frames, {made() - before} new shaders ({made()} in all), {places} routes named, {time.time() - began:.0f} s", flush=True)
