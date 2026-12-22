#!/usr/bin/env python3
"""Compares the pictures the Vita app took with the Mac player's of the same frames.

  shots.py FOLDER [OUT.png]     FOLDER holds <session>_<frame>.gxr.ppm; OUT: Mac, Vita, difference x4
"""
import os
import pathlib
import subprocess
import sys

from PIL import Image, ImageChops, ImageStat

ROOT = pathlib.Path(__file__).resolve().parents[2] / "build/vita-gles"
rows = []
for shot in sorted(pathlib.Path(sys.argv[1]).glob("*.gxr.ppm")):
    session, frame = shot.name[:-8].rsplit("_", 1)
    vita = Image.open(shot).convert("RGB")
    out = ROOT / "shot.ppm"
    subprocess.run([ROOT / "play", ROOT / session / f"frame_{frame}.gxr", out, str(vita.width), str(vita.height)],
                   capture_output=True, env=dict(os.environ, GXR_REPLAY="131"))
    mac = Image.open(out).convert("RGB")
    out.unlink()
    difference = ImageChops.difference(mac, vita)
    print(f"{session}/{frame}: mean difference {sum(ImageStat.Stat(difference).mean) / 3:.2f}")
    rows.append((mac, vita, difference.point(lambda v: min(255, v * 4))))
if len(sys.argv) > 2:
    w, h = rows[0][0].size
    sheet = Image.new("RGB", (w // 2 * 3, h // 2 * len(rows)))
    for y, row in enumerate(rows):
        for x, picture in enumerate(row):
            sheet.paste(picture.resize((w // 2, h // 2), Image.BOX), (x * (w // 2), y * (h // 2)))
    sheet.save(sys.argv[2])
