#!/usr/bin/env python3
"""Records frames of a replay-suite session for the GLES renderer, with today's picture of each.

    scratch/vita-gles/record.py SESSION FRAME,FRAME,... [--build BINARY]

SESSION is a name in tools/regress/sessions.json. Needs a build whose aurora has
aurora-record.patch applied. Writes build/vita-gles/<session>/frame_<n>.gxr and the port's
own capture frame_<n>.png. Both are the game's data: they stay under build/.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools/regress"))
import regress  # noqa: E402

parser = argparse.ArgumentParser()
parser.add_argument("session")
parser.add_argument("frames")
parser.add_argument("--build", default="macos-release")
options = parser.parse_args()

session = next(s for s in json.loads((REPO / "tools/regress/sessions.json").read_text())["sessions"]
               if s["name"] == options.session)
out = REPO / "build/vita-gles" / options.session
out.mkdir(parents=True, exist_ok=True)
card = out / "card"
shutil.rmtree(card, ignore_errors=True)
if session.get("card"):
    shutil.copytree(regress.expand(session["card"]), card)
else:
    card.mkdir()
frames = sorted(int(f) for f in options.frames.split(","))
args = ["--disc", str(regress.disc_of(session)), "--font", str(regress.FONT), "--fast", "--mute", "--card-dir", str(card),
        "--capture", options.frames, "--capture-dir", str(out), "--frames", str(frames[-1] + 5)]
if session.get("press"):
    args += ["--press", regress.expand(session["press"]).read_text().strip()]
if session.get("replay_pad"):
    args += ["--replay-pad", str(regress.expand(session["replay_pad"]))]
for cheat in session.get("cheat", []):
    args += ["--cheat", str(regress.expand(cheat))]
if session.get("autopilot"):
    args += ["--autopilot", str(regress.expand(session["autopilot"]))]
if session.get("autopilot_text"):
    script = out / "autopilot.ap"
    script.write_text(session["autopilot_text"])
    args += ["--autopilot", str(script)]
args += [regress.expand_text(a) for a in session.get("args", [])]
env = dict(os.environ, AURORA_GX_RECORD=str(out), AURORA_GX_RECORD_FRAMES=options.frames, SKIES_DECODE_OVERLAP="0")
sys.exit(subprocess.call([sys.executable, str(REPO / "tools/run/run.py"), "--build", options.build, "--name",
                          f"vita-gles-{options.session}", "--log", str(out / "run.log"), "--timeout", "1800", "--"] + args,
                         env=env))
