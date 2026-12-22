#!/usr/bin/env python3
"""The replay suite's English sessions on the Vita build in the emulator, against the Mac's port.

  sessions.py [NAME...]      default: all that need only the US disc; another disc's (eu-alone-opening, fr-menus...)
                             by name, the European one from build/vita-game/disc-eu.iso
  sessions.py --draw [NAME...]   drawn, which leaves the shaders of every look met in the emulator's shaders folder: the
                                 same files the Vita makes, byte for byte, so `play.py shaders` can send them there
  sessions.py --scripts [NAME...]  the emulator with the enemies' Lua scripts, each decision checked against the disc's
                                 program (needs the converted scripts in its scripts/retail); the Mac still without
  sessions.py --trace FRAMES NAME    both again, up to a frame, with the place the party stands in each frame (pos.txt)

Both run without the Lua scripts (but for --scripts), undrawn or muted; what must match is the random number after each
frame and the memory card's files. Results in build/vita-game/sessions/NAME (never in git). The
emulator's speed means nothing. With a VITA_NULL=1 build, empty pointers the game went through are listed.
"""
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

REPO = pathlib.Path(__file__).resolve().parents[2]
BUILD = REPO / "build/vita-game"
PLAY = pathlib.Path(os.environ.get("SKIES_PLAY", pathlib.Path.home() / "projects/skies-play"))
# SKIES_EMULATOR: a folder with its own fs and config.yml, so that several can run at once (whole.py).
EMULATOR = os.environ.get("SKIES_EMULATOR")
HOME = pathlib.Path(EMULATOR or pathlib.Path.home() / "Library/Application Support/Vita3K/Vita3K") / "fs/ux0"
CONFIG = pathlib.Path(EMULATOR) / "config.yml" if EMULATOR else REPO / "build/vita-gles/emu/config.yml"
DATA, INSIDE = HOME / "data/skies-game", "ux0:/data/skies-game"


def expand(text):
    return pathlib.Path(text.replace("{repo}", str(REPO)).replace("{play}", str(PLAY)))


# The other discs (tools/regress/regress.py): the Mac reads them where they are; the emulator, plain images in its own
# folder (the European one is an RVZ: rvz2iso writes it out as build/vita-game/disc-eu.iso).
OTHER = {"{eu_disc}": ("disc-eu.iso", BUILD / "disc-eu.iso", pathlib.Path(os.environ.get("SKIES_EU_DISC", pathlib.Path.home() / "projects/skies-eternal/Skies of Arcadia - Legends (Europe) (En,Fr,De,Es).rvz"))),
         "{jp_disc}": ("disc-jp.iso", pathlib.Path(os.environ.get("SKIES_JP_DISC", pathlib.Path.home() / "projects/skies-eternal/Eternal Arcadia Legends.iso")), None)}


def disc_path(name, emulated):
    """A disc a session names ({eu_disc}, {jp_disc}), as the Mac or the emulator reads it."""
    inside, image, mac = OTHER[name]
    if not emulated:
        return str(mac or image)
    if not (DATA / inside).exists():
        os.link(image, DATA / inside)
    return f"{INSIDE}/{inside}"


def disc_of(session, emulated):
    """The disc a session plays from."""
    if session.get("disc"):
        return disc_path(session["disc"], emulated)
    return f"{INSIDE}/disc.iso" if emulated else str(BUILD / "disc.iso")


def arguments(session, out, place, card):
    """The session's arguments, its files under `place` as the game names it (`out` as the Mac does)."""
    out.mkdir(parents=True, exist_ok=True)
    args = ["--no-scripts", "--fast", "--mute", "--frames", str(session["frames"]), "--card-dir", f"{place}/card", "--trace-rng", f"{place}/rng.txt"]
    shutil.rmtree(out / "card", ignore_errors=True)
    if session.get("card"):
        shutil.copytree(expand(session["card"]), out / "card", ignore=shutil.ignore_patterns("_deleted"))
    (out / "card").mkdir(exist_ok=True)
    (out / "rng.txt").unlink(missing_ok=True)
    if session.get("cheat"):
        (out / "cheat.txt").write_text("".join(expand(c).read_text() + "\n" for c in session["cheat"]))
        args += ["--cheat", f"{place}/cheat.txt"]
    if session.get("press"):
        args += ["--press", expand(session["press"]).read_text().strip()]
    if session.get("replay_pad"):
        shutil.copy(expand(session["replay_pad"]), out / "pad.txt")
        args += ["--replay-pad", f"{place}/pad.txt"]
    script = session.get("autopilot_text") or (expand(session["autopilot"]).read_text() if session.get("autopilot") else None)
    if script:
        (out / "autopilot.ap").write_text(script)
        args += ["--autopilot", f"{place}/autopilot.ap"]
    if "trace" in session:
        (out / "pos.txt").unlink(missing_ok=True)
        args += ["--trace-pos", f"{place}/pos.txt"]
    if session.get("actor"):  # every field of the player that changes (trace.c)
        (out / "actor.txt").unlink(missing_ok=True)
        args += ["--trace-actor", f"{place}/actor.txt"]
    extra = session.get("args", [])
    for name in OTHER:
        extra = [disc_path(name, place.startswith("ux0:")) if a == name else a for a in extra]
    return args + extra


def on_mac(session, out):
    if (out / "finished").exists() and "trace" not in session:
        return
    args = arguments(session, out, str(out), None)
    subprocess.run([sys.executable, REPO / "tools/run/run.py", "--build", "macos-release", "--name", f"vita-{session['name']}", "--log", out / "run.log",
                    "--timeout", "7200", "--", "--disc", disc_of(session, False)] + args, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    (out / "finished").touch()


def in_emulator(session, out):
    place = f"{INSIDE}/session"
    shutil.rmtree(DATA / "session", ignore_errors=True)
    args = arguments(session, DATA / "session", place, None)
    if session.get("scripts"):
        args[args.index("--no-scripts")] = "--check-scripts"
    for name in ("output", "errors", "ended", "frames"):
        (DATA / f"{name}.txt").unlink(missing_ok=True)
    (DATA / "arguments.txt").write_text("\n".join(["--disc", disc_of(session, True), "env VITA_FLUSH=1"] + ["env VITA_DRAW=0"] * (not session.get("draw")) + [f"env {k}={v}" for k, v in os.environ.items() if k.startswith(("VITA_SOUND_", "VITA_NODE_", "VITA_NO_CULL"))] + args) + "\n")
    subprocess.run(["unzip", "-qo", BUILD / "app/game.vpk", "-d", HOME / "app/SKYP00006"])
    with open(pathlib.Path(EMULATOR or BUILD) / "emu.log", "w") as log:
        emulator = subprocess.Popen(["/Applications/Vita3K.app/Contents/MacOS/Vita3K", "--frontend", "sdl", "-c", CONFIG,
                                     "-r", "SKYP00006"], stdout=log, stderr=log)
    size, still, began = -1, time.time(), time.time()
    while emulator.poll() is None and not (DATA / "ended.txt").exists() and time.time() - still < 120:
        time.sleep(1)
        now = (DATA / "session/rng.txt").stat().st_size if (DATA / "session/rng.txt").exists() else 0
        if now != size:
            size, still = now, time.time()
    emulator.terminate()
    time.sleep(3)
    emulator.kill()
    emulator.wait()
    shutil.rmtree(out, ignore_errors=True)
    shutil.copytree(DATA / "session", out)
    for name in ("output", "errors"):
        shutil.copy(DATA / f"{name}.txt", out)
    return time.time() - began


def first_difference(mac, emulated, name):
    a, b = ((d / name).read_text().splitlines() for d in (mac, emulated))
    return next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b))), a, b


def compare(mac, emulated, frames):
    same, a, b = first_difference(mac, emulated, "rng.txt")
    said = [f"{same} of {frames} frames the same" + (f"; the Mac ran {len(a)}" if len(a) < frames else "") + (f"; stopped at {len(b)}" if len(b) < frames else "")]
    if (mac / "pos.txt").exists():
        line, p, q = first_difference(mac, emulated, "pos.txt")
        said.append(f"places the same up to line {line}" + (f": {p[line]} on the Mac, {q[line]} here" if line < min(len(p), len(q)) else ""))
    for file in sorted((mac / "card").rglob("*.gci")):
        if "_deleted" in file.parts:
            continue
        other = emulated / file.relative_to(mac)
        x, y = file.read_bytes(), other.read_bytes() if other.exists() else b""
        differ = [i for i in range(len(x)) if i >= len(y) or x[i] != y[i]]
        # The header's date, the save's own (Vita3K's clock calls all answer an evening of 1973) and its checksum.
        if [i for i in differ if not (0x28 <= i < 0x2C or 0x4672 <= i < 0x4680)]:
            said.append(f"{file.name}: {len(differ)} bytes differ")
    return said


def main():
    sessions = json.loads((REPO / "tools/regress/sessions.json").read_text())["sessions"]
    draw = sys.argv[1:2] == ["--draw"]
    if draw:
        sys.argv.pop(1)
    scripts = sys.argv[1:2] == ["--scripts"]
    if scripts:
        sys.argv.pop(1)
    names = sys.argv[1:] or [s["name"] for s in sessions if not s.get("disc") and not any("disc" in a for a in s.get("args", []))]
    trace = int(names[1]) if names[0] == "--trace" else 0
    for session in sessions:
        if session["name"] not in names:
            continue
        session["draw"], session["scripts"] = draw, scripts
        out = BUILD / "sessions" / session["name"]
        if trace:
            session.update(trace=True, frames=trace)
            out = out.with_name(out.name + "-trace")
        on_mac(session, out / "mac")
        seconds = in_emulator(session, out / "emulator")
        said = compare(out / "mac", out / "emulator", session["frames"])
        empty = set(re.findall(r"EMPTY POINTER at (\S+)", (out / "emulator/errors.txt").read_text(errors="replace")))
        print(f"{session['name']}: {'; '.join(said)}" + (f"; empty pointers at {' '.join(sorted(empty))}" if empty else "") + f" ({seconds:.0f} s)", flush=True)


if __name__ == "__main__":
    main()
