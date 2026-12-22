#!/usr/bin/env python3
"""Plays recorded frames through gxr and sets each beside the port's own capture.

  scratch/vita-gles/compare.py [SESSION/FRAME ...] [--size WxH]

With no names, every recording under build/vita-gles. Writes <session>/cmp_<frame>.png
(today's renderer, gxr, and their difference times four) and prints the mean difference in
levels of 255 and the share of pixels more than 16 levels out.
"""
import argparse
import pathlib
import subprocess

from PIL import Image, ImageChops, ImageStat

ROOT = pathlib.Path(__file__).resolve().parents[2] / "build/vita-gles"

parser = argparse.ArgumentParser()
parser.add_argument("names", nargs="*")
parser.add_argument("--size", default="1280x960")
args = parser.parse_args()
width, height = (int(n) for n in args.size.split("x"))
names = args.names or sorted(str(p.relative_to(ROOT)).replace("frame_", "")[:-4] for p in ROOT.glob("*/frame_*.gxr"))
for name in names:
    session, frame = name.split("/")
    folder = ROOT / session
    out = folder / f"gxr_{frame}.ppm"
    run = subprocess.run([ROOT / "play", folder / f"frame_{frame}.gxr", out, str(width), str(height)],
                         capture_output=True, text=True)
    print(f"== {name}")
    print((run.stdout.strip().splitlines() or ["(nothing)"])[-1])
    if run.stderr:
        print("\n".join(run.stderr.splitlines()[:12]))
    if not out.exists():
        continue
    ours = Image.open(out).convert("RGB")
    out.unlink()
    port = Image.open(folder / f"frame_{frame}.png").convert("RGB")
    if port.width * height != port.height * width:
        print(f"the port's capture is {port.width}x{port.height}: another shape")
    port = port.resize((width, height), Image.BOX)
    difference = ImageChops.difference(port, ours)
    worst = difference.convert("RGB").split()
    most = ImageChops.lighter(ImageChops.lighter(worst[0], worst[1]), worst[2])
    over = sum(most.histogram()[17:]) / (width * height)
    print(f"mean difference {sum(ImageStat.Stat(difference).mean) / 3:.2f}, {over:.1%} of pixels more than 16 out")
    sheet = Image.new("RGB", (width * 3 // 2, height // 2))
    for i, picture in enumerate((port, ours, difference.point(lambda v: min(255, v * 4)))):
        sheet.paste(picture.resize((width // 2, height // 2), Image.BOX), (i * width // 2, 0))
    sheet.save(folder / f"cmp_{frame}.png")
