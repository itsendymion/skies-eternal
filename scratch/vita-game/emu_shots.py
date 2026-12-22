#!/usr/bin/env python3
"""Pictures of the Vita build in the emulator beside the Mac port's.

  emu_shots.py NAME FRAME,FRAME... ARG...    the game's arguments besides the disc and --frames; @FILE sends a file
  emu_shots.py NAME FRAME,FRAME...           with a replay session's name: its arguments
  emu_shots.py --widescreen NAME ...         both at 960x544, with the port's widescreen

Both run to the last frame. The emulator holds each for three seconds while its window is captured (it cannot read
its own pictures back). Writes build/vita-game/shots/NAME.png: the emulator above, the Mac below; one frame alone at
full size.
"""
import io
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time

from PIL import Image, ImageChops, ImageCms, ImageStat

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import sessions
from sessions import BUILD, DATA, HOME, INSIDE, REPO

wide = sys.argv[1] == "--widescreen"
if wide:
    sys.argv.pop(1)
name, frames, rest = sys.argv[1], [int(f) for f in sys.argv[2].split(",")], sys.argv[3:]
out = BUILD / "shots" / name
shutil.rmtree(out, ignore_errors=True)
shutil.rmtree(DATA / "session", ignore_errors=True)
for place in (out / "mac/card", DATA / "session/card"):
    place.mkdir(parents=True)


known = [s for s in json.loads((REPO / "tools/regress/sessions.json").read_text())["sessions"] if s["name"] == name]
if name.startswith("whole-"):  # a session of the recorded playthrough (whole.py), from its card
    import whole
    known = [whole.session_of(name[6:])]


def arguments(place, inside):
    if known and not rest:
        return ["--widescreen"] * wide + sessions.arguments(dict(known[0], frames=frames[-1] + 5), place, inside, None)
    args = ["--no-scripts", "--fast", "--mute", "--frames", str(frames[-1] + 5)] + ["--widescreen"] * wide
    if "--card" not in rest:
        args += ["--card-dir", f"{inside}/card"]
    for arg in rest:
        if arg.startswith("@"):
            source = pathlib.Path(arg[1:])
            shutil.copy(source, place / source.name)
            arg = f"{inside}/{source.name}"
        args.append(arg)
    if "--card" in args:  # a folder to copy the memory card from
        at = args.index("--card")
        source = args[at + 1]
        args[at:at + 2] = ["--card-dir", f"{inside}/card"]
        shutil.copytree(source, place / "card", dirs_exist_ok=True, ignore=shutil.ignore_patterns("_deleted"))
    return args


mac = subprocess.Popen([sys.executable, REPO / "tools/run/run.py", "--build", "macos-release", "--name", f"shots-{name}", "--log", out / "mac/run.log",
                        "--timeout", "7200", "--", "--disc", sessions.disc_of(known[0] if known else {}, False), "--capture", ",".join(map(str, frames)), "--capture-dir", out / "mac"]
                       + ["--window-size", "960x544"] * wide + arguments(out / "mac", str(out / "mac")), stdout=subprocess.DEVNULL)
for file in [DATA / f"{file}.txt" for file in ("ended", "errors", "output")] + list(DATA.glob("hold_*.txt")):
    file.unlink(missing_ok=True)
(DATA / "arguments.txt").write_text("\n".join(["--disc", sessions.disc_of(known[0] if known else {}, True), "env VITA_FLUSH=1", "env VITA_HOLD=1", f"env VITA_SHOTS={','.join(map(str, frames))}"] + [f"env {k}={v}" for k, v in os.environ.items() if k in ("VITA_NO_CULL", "VITA_CULL_LOG")]
                                              + arguments(DATA / "session", f"{INSIDE}/session")) + "\n")
subprocess.run(["unzip", "-qo", BUILD / "app/game.vpk", "-d", HOME / "app/SKYP00006"])
window = REPO / "build/vita-gles/emu/win"
with open(BUILD / "emu.log", "w") as log:
    emulator = subprocess.Popen(["/Applications/Vita3K.app/Contents/MacOS/Vita3K", "--frontend", "sdl", "-c", REPO / "build/vita-gles/emu/config.yml",
                                 "-r", "SKYP00006"], stdout=log, stderr=log)
taken = set()
while emulator.poll() is None and not (DATA / "ended.txt").exists() and len(taken) < len(frames):
    time.sleep(0.3)
    held = [f for f in frames if (DATA / f"hold_{f}.txt").exists() and f not in taken]
    if held:
        time.sleep(1)
        found = subprocess.run([window, str(emulator.pid)], capture_output=True, text=True).stdout.split()
        if found:
            subprocess.run(["screencapture", "-x", "-o", f"-l{found[0]}", out / f"emu_{held[-1]}.png"])
        else:
            print("the emulator has no window")
        taken.update(held)
for _ in range(40):  # the files it wrote are whole once it has ended
    if emulator.poll() is not None or (DATA / "ended.txt").exists():
        break
    time.sleep(0.5)
emulator.kill()
mac.wait()
W, H = (960, 544) if wide else (640, 480)
w, h = (W, H) if len(frames) == 1 else (W // 2, H // 2)
sheet = Image.new("RGB", (w * len(frames), h * 2))
for i, frame in enumerate(frames):
    ours, theirs = out / f"emu_{frame}.png", out / f"mac/frame_{frame}.png"
    if not ours.exists() or not theirs.exists():
        print(f"{frame}: no picture from the {'emulator' if theirs.exists() else 'Mac'}")
        continue
    shot = Image.open(ours)
    profile = shot.info.get("icc_profile")  # the display's: a window is captured in its colours
    shot = shot.convert("RGB")
    if profile:
        shot = ImageCms.profileToProfile(shot, ImageCms.ImageCmsProfile(io.BytesIO(profile)), ImageCms.createProfile("sRGB"))
    s = shot.width / 960  # the window is the Vita's 960x544 under a title bar
    side = 0 if wide else 120
    a = shot.crop((round(side * s), shot.height - round(544 * s), round((960 - side) * s), shot.height)).resize((W, H), Image.BOX)
    b = Image.open(theirs).convert("RGB").resize((W, H), Image.BOX)
    print(f"{frame}: mean difference {sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3:.2f}")
    sheet.paste(a.resize((w, h), Image.BOX), (w * i, 0))
    sheet.paste(b.resize((w, h), Image.BOX), (w * i, h))
sheet.save(out.with_suffix(".png"))
shutil.rmtree(out)
