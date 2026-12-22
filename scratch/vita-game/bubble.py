#!/usr/bin/env python3
"""The installer with the game's name and pictures: build/vita-game/skies-eternal.vpk, from the app build.sh made.
The Vita takes a bubble's name and pictures only when an app is installed (VitaShell); play.py app replaces the program alone.
The pictures must be PNGs with a palette. Needs Pillow."""
import pathlib
import struct
import subprocess

from PIL import Image

import link

REPO = pathlib.Path(__file__).resolve().parents[2]
APP, OUT = REPO / "build/vita-game/app", REPO / "build/vita-game/bubble"
TITLE, NAME = "SKYP00005", "Skies Eternal"
TEMPLATE = """<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background><image>bg.png</image></livearea-background>
  <gate><startup-image>startup.png</startup-image></gate>
</livearea>
"""


def save(picture, name):
    flat = Image.new("RGB", picture.size, (9, 20, 44))
    flat.paste(picture, mask=picture.getchannel("A"))
    flat.quantize(256, dither=Image.Dither.FLOYDSTEINBERG).save(OUT / name, optimize=True)


def sky(width, height):
    """A plain evening sky, dark above."""
    column = Image.new("RGBA", (1, height))
    top, bottom = (9, 20, 44), (64, 116, 168)
    for y in range(height):
        t = y / (height - 1)
        column.putpixel((0, y), tuple(round(a + (b - a) * t) for a, b in zip(top, bottom)) + (255,))
    return column.resize((width, height))


def page():
    """The start page: the logo above the gate, which stands in the middle of the page's lower part."""
    picture, logo = sky(840, 500), Image.open(REPO / "assets/title/eternal-logo-master.png").convert("RGBA")
    logo = logo.crop(logo.getchannel("A").getbbox())
    scale = 170 / logo.height
    logo = logo.resize((round(logo.width * scale), round(logo.height * scale)), Image.LANCZOS)
    picture.alpha_composite(logo, ((840 - logo.width) // 2, 8))
    return picture


def main():
    if str(pathlib.Path.home()).encode() in (APP / "stripped.elf").read_bytes():
        raise SystemExit("the app names this machine's home folder (strings stripped.elf): not for anyone else")
    OUT.mkdir(exist_ok=True)
    icon = Image.open(REPO / "platforms/macos/AppIcon-1024.png").convert("RGBA")
    icon = icon.crop(icon.getchannel("A").getbbox())
    save(icon.resize((128, 128), Image.LANCZOS), "icon0.png")
    save(page(), "bg.png")
    wide = icon.width * 0.92  # the ship, without the icon's round corners
    left, top = (icon.width - wide) / 2, icon.height * 0.2
    save(icon.resize((280, 158), Image.LANCZOS, (left, top, left + wide, top + wide * 158 / 280)), "startup.png")
    (OUT / "template.xml").write_text(TEMPLATE)
    subprocess.run([link.SDK / "bin/vita-mksfoex", "-s", "APP_VER=01.00", "-s", f"TITLE_ID={TITLE}", NAME, OUT / "param.sfo"], check=True)
    adds = [f"{OUT}/{a}=sce_sys/{b}" for a, b in (("icon0.png", "icon0.png"), ("bg.png", "livearea/contents/bg.png"),
                                                   ("startup.png", "livearea/contents/startup.png"), ("template.xml", "livearea/contents/template.xml"))]
    # the shader programs the sessions made in the emulator (playthrough.py), so that no place stops to compile its own
    shaders = sorted((link.OUT / "shaders").glob("*.gxp"))
    # in one file (shader.c reads it): VitaShell takes minutes over hundreds of small ones, and each takes a 128 KB block of the card
    parts, start = [], 8 + 16 * len(shaders)
    for f in shaders:
        parts.append(struct.pack("<4I", int(f.stem[:8], 16), int(f.stem[8:], 16), start, f.stat().st_size))
        start += f.stat().st_size
    (OUT / "shaders.bin").write_bytes(b"GXS1" + struct.pack("<I", len(shaders)) + b"".join(parts) + b"".join(f.read_bytes() for f in shaders))
    adds.append(f"{OUT / 'shaders.bin'}=shaders.bin")
    adds.append(f"{link.OUT / 'platform/intro.bin'}=intro.bin")  # the opening movie's logo (runtime.py)
    print(len(shaders), "shader programs")
    adds += [f"{f}=licenses/{f.name}" for f in sorted((pathlib.Path(__file__).parent / "licenses").glob("*.txt"))]
    vpk = REPO / "build/vita-game/skies-eternal.vpk"
    subprocess.run([link.SDK / "bin/vita-pack-vpk", "-s", OUT / "param.sfo", "-b", APP / "eboot.bin"] + [x for a in adds for x in ("-a", a)] + [vpk], check=True)
    print(vpk, vpk.stat().st_size)


if __name__ == "__main__":
    main()
