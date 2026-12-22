#!/usr/bin/env python3
"""The game played through by the owner's recorded sessions: each is replayed on the Mac and in the emulator from the same card, and
every frame's random numbers, the saves and the player's places are compared.
    whole.py [--actor] [--until FRAME] [--at-once N] SESSION...       (default: every session that has a build/vita-game/kept/N/pad-now.txt)
The pads are the ones follow.py --keep wrote: the owner's presses, re-timed for today's game. Each session starts from the card
the one before it leaves, session 5 from hole/hole.py's (a new game to Shrine Island). Every emulator at work has its own copy of the emulator's folder (build/vita-game/emus).
Results: build/vita-game/whole/N/{mac,emulator}, and a line each in build/vita-game/whole/results.txt."""
import os
import pathlib
import shutil
import subprocess
import sys
import time

REPO = pathlib.Path(__file__).resolve().parents[2]
BUILD = REPO / "build/vita-game"
PLAY = pathlib.Path(os.environ.get("SKIES_PLAY", pathlib.Path.home() / "projects/skies-play"))
KEPT, WHOLE = BUILD / "kept", BUILD / "whole"
ORDER = [str(n) for n in range(5, 45) if n not in (32, 33, 42)]  # 32, 33 and 42 recorded no presses


def card_of(n):
    """The chain's card (README, "An automated playthrough"): session 5 from the one hole/hole.py leaves, every other
    from the one the session before it left, as follow.py --keep played them."""
    if n == "5":
        return BUILD / "hole/card"
    return KEPT / ORDER[ORDER.index(n) - 1] / "card"


def session_of(n):
    """The chain's session N as sessions.py runs it (play.py chain plays the same on the real Vita)."""
    pad, args, cheat = KEPT / n / "pad-now.txt", PLAY / f"args{n}.txt", PLAY / f"cheat{n}.txt"
    frames = int(pad.read_text().split("\n")[-2].split()[0]) + 60
    if os.environ.get("WHOLE_UNTIL"):  # whole.py --until FRAME: only so far
        frames = min(frames, int(os.environ["WHOLE_UNTIL"]))
    session = {"name": f"whole-{n}", "card": str(card_of(n)), "replay_pad": str(pad), "frames": frames, "draw": True, "trace": True, "actor": bool(os.environ.get("WHOLE_ACTOR")),
               "cheat": [str(cheat)] if cheat.exists() else None,
               "args": ["--save-anywhere"] + (args.read_text().split() if args.exists() else ["--easy-battles", "--no-encounters"])}
    if "--easy-battles" not in session["args"]:
        session["args"].append("--easy-battles")
    return session


def play(n):
    import sessions as S
    session = of = session_of(n)
    frames = of["frames"]
    out = WHOLE / n
    S.on_mac(session, out / "mac")
    for _ in range(3): # with the Mac's graphics processor busy, the emulator sometimes loses it as it starts
        seconds = S.in_emulator(session, out / "emulator")
        if (out / "emulator/rng.txt").exists() and (out / "emulator/rng.txt").stat().st_size > 10000:
            break
    errors = (out / "emulator/errors.txt").read_text(errors="replace")
    wrong = [line for line in errors.splitlines() if any(k in line for k in ("EMPTY POINTER", "FATAL", "terminate", "lost file"))]
    line = f"session {n}: {'; '.join(S.compare(out / 'mac', out / 'emulator', frames))}" + (f"; {wrong[:3]}" if wrong else "") + f" ({seconds:.0f} s)"
    with open(WHOLE / "results.txt", "a") as results:
        results.write(line + "\n")
    print(line, flush=True)


def emulator_folder(k):
    """A copy of the emulator's folder; the file system shares the copied blocks, so it takes no room."""
    folder = BUILD / f"emus/{k}"
    if not folder.exists():
        folder.mkdir(parents=True)
        subprocess.run(["cp", "-Rc", pathlib.Path.home() / "Library/Application Support/Vita3K/Vita3K/fs", folder / "fs"], check=True)
        config = (REPO / "build/vita-gles/emu/config.yml").read_text().splitlines()
        (folder / "config.yml").write_text("\n".join(f"pref-path: {folder / 'fs'}" if line.startswith("pref-path:") else line for line in config) + "\n")
    return folder


def main():
    if sys.argv[1:2] == ["--one"]:
        return play(sys.argv[2])
    while sys.argv[1:2] in (["--actor"], ["--until"]):  # --actor: every field of the player that changes (--trace-actor)
        if sys.argv.pop(1) == "--actor":
            os.environ["WHOLE_ACTOR"] = "1"
        else:
            os.environ["WHOLE_UNTIL"] = sys.argv.pop(1)
    at_once = int(sys.argv[2]) if sys.argv[1:2] == ["--at-once"] else 1
    names = sys.argv[3 if sys.argv[1:2] == ["--at-once"] else 1:] or [n for n in ORDER if (KEPT / n / "pad-now.txt").exists()]
    WHOLE.mkdir(parents=True, exist_ok=True)
    running = {}
    while names or running:
        for k in range(at_once):
            if k in running and running[k].poll() is not None:
                del running[k]
            if k not in running and names:
                running[k] = subprocess.Popen([sys.executable, "-B", __file__, "--one", names.pop(0)], env=os.environ | {"SKIES_EMULATOR": str(emulator_folder(k))})
                time.sleep(5)
        time.sleep(2)


if __name__ == "__main__":
    main()
