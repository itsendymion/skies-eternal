#!/usr/bin/env python3
"""Whether the owner's recorded play sessions still follow their own path in today's Mac build: replays copies of them, three at a
time, and says the first frame at which the player stands somewhere else than in the recording (posN.txt).
    follow.py N...       (N=FOLDER: with the card in that folder, for the early sessions, which kept none)
                           Sessions before 26 have no argsN.txt; tools/run/play.sh played them with --easy-battles and no encounters too.
    follow.py --keep N...  with --replay-places (src/devtools/follow.c), which waits where the game takes another number of frames than it
                           did; the new recording, which needs no such help, is pad-now.txt. From the build macos-trace-follow.
    follow.py --easy ...   with --easy-battles
Results in build/vita-game/follow/N (kept/N with --keep): pos.txt, events.txt (docs/routes.md), run.log, card."""
import concurrent.futures
import shutil
import subprocess
import sys

import sessions as S


def places(path):
    return [(int(line.split()[0]), line.split()[1:]) for line in path.read_text().splitlines() if len(line.split()) >= 5]


KEEP, EASY = (f in sys.argv for f in ("--keep", "--easy"))


def follow(asked):
    n, _, given = asked.partition("=")
    out = S.BUILD / ("kept" if KEEP else "follow") / n
    shutil.rmtree(out, ignore_errors=True)
    pad = next(p for p in (S.PLAY / f"pad{n}-r1.txt", S.PLAY / f"pad{n}.txt") if p.exists())
    last = int(pad.read_text().split("\n")[-2].split()[0])
    card, args, cheat = (S.PLAY / name for name in (given or f"card{n}", f"args{n}.txt", f"cheat{n}.txt"))
    session = {"name": f"follow-{n}", "card": str(card) if card.exists() else None, "replay_pad": str(pad), "frames": last + 400,
               "cheat": [str(cheat)] if cheat.exists() else None, "args": ["--save-anywhere"] + (args.read_text().split() if args.exists() else ["--easy-battles", "--no-encounters"])}
    if EASY and "--easy-battles" not in session["args"]:
        session["args"].append("--easy-battles")
    if KEEP:
        session["args"] += ["--replay-places", S.PLAY / f"pos{n}.txt", "--record-pad", out / "pad-now.txt"]
        session["frames"] += 60000
        pad = session["replay_pad"] = str(S.PLAY / f"pad{n}.txt")
    line = S.arguments(session, out, str(out), None)
    subprocess.run([sys.executable, S.REPO / "tools/run/run.py", "--build", "macos-trace-follow" if KEEP else "macos-release", "--name", session["name"] + "-kept" * KEEP, "--log", out / "run.log", "--timeout", "14400", "--max-running", "9" if KEEP else "3",
                    "--", "--disc", S.BUILD / "disc.iso"] + line + ["--trace-pos", out / "pos.txt", "--trace-events", out / "events.txt"],
                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    if KEEP:
        said = [line.split("follow: ")[1] for line in (out / "run.log").read_text(errors="replace").splitlines() if "follow: " in line]
        return f"session {n}, of {last} frames:\n    " + "\n    ".join(said[1:40] + (["..."] if len(said) > 46 else []) + said[40:][-6:]) + \
            f"\n    ended: {[line for line in (out / 'run.log').read_text(errors='replace').splitlines() if line.strip()][-1][:160]}"
    theirs, ours = places(S.PLAY / f"pos{n}.txt"), places(out / "pos.txt")
    same = next((i for i, (a, b) in enumerate(zip(theirs, ours)) if a != b), min(len(theirs), len(ours)))
    parted = "to its end" if same == len(theirs) else f"to frame {theirs[same][0]}"
    return f"session {n} ({pad.name}, card {'yes' if card.exists() else 'none'}): follows {parted} of {last} ({same} of {len(theirs)} places)"


with concurrent.futures.ThreadPoolExecutor(6 if KEEP else 3) as pool:
    for said in pool.map(follow, [a for a in sys.argv[1:] if not a.startswith("--")]):
        print(said, flush=True)
