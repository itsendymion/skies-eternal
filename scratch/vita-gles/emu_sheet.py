#!/usr/bin/env python3
"""emu.sh's captures beside the Mac player's pictures, with the mean difference of each."""
import os
import pathlib
import subprocess
import sys

from PIL import Image, ImageChops, ImageStat

build = pathlib.Path(sys.argv[1])
shots = sorted((build / "emu").glob("*.png"))
sheet = Image.new("RGB", (360 * 4, 272 * ((len(shots) + 1) // 2)))
for i, shot in enumerate(shots):
    window = Image.open(shot).convert("RGB")
    s = window.width / 960  # the window is the Vita's 960x544 under a title bar
    top = window.height - round(544 * s)
    vita = window.crop((round(120 * s), top, round(840 * s), window.height)).resize((720, 544), Image.BOX)
    session, frame = shot.stem.rsplit("_", 1)
    out = build / "shot.ppm"
    subprocess.run([build / "play", build / session / f"frame_{frame}.gxr", out, "720", "544"], capture_output=True,
                   env=dict(os.environ, GXR_REPLAY="20"))
    mac = Image.open(out).convert("RGB")
    out.unlink()
    print(f"{session}/{frame}: mean difference {sum(ImageStat.Stat(ImageChops.difference(mac, vita)).mean) / 3:.2f}")
    for k, picture in enumerate((mac, vita)):
        sheet.paste(picture.resize((360, 272), Image.BOX), (i % 2 * 720 + k * 360, i // 2 * 272))
sheet.save(build / "look.png")
