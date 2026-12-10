#!/usr/bin/env python3
"""Prepare the Eternal title logo for the port (docs/title-logo.md).

    tools/title/prepare_logo.py [master.png [out.png]]

The master defaults to assets/title/eternal-logo-4k.png (the 4K logo, made from the
original master by tools/title/upscale_logo.py) and the output to
assets/title/eternal-logo.png.

Trims the master to its opaque pixels, centres it on a transparent canvas with the
aspect of the frame the game draws its logo in (618x263 at 640x480), scales that to
WIDTH (the frame's width in a 4K window, its largest real use; the port builds mipmaps
for smaller ones), and fills the transparent pixels' colour from their nearest opaque
neighbour, so linear filtering never blends the edge toward black.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

FRAME = (618, 263)  # the title logo's sprite frame (fn_801D5DD8, list 0x138 entry 0)
MARGIN = 4  # transparent texels kept round the art, so clamped edges stay clear
# The frame is 618 of 640 lines wide; a 4K window shows the 4:3 picture 2160 high, 2880
# wide, so the frame is 2781 pixels wide there (rounded up to a multiple of 16).
WIDTH = 2784


def bleed(image):
    rgba = np.asarray(image, np.float32)
    alpha = rgba[..., 3:4] / 255.0
    colour = Image.fromarray((rgba[..., :3] * alpha).astype(np.uint8))
    weight = Image.fromarray((alpha[..., 0] * 255).astype(np.uint8))
    filled = rgba[..., :3].copy()
    known = rgba[..., 3] > 0
    radius = 1
    while not known.all() and radius < 512:
        c = np.asarray(colour.filter(ImageFilter.BoxBlur(radius)), np.float32)
        w = np.asarray(weight.filter(ImageFilter.BoxBlur(radius)), np.float32) / 255.0
        take = ~known & (w > 0.001)
        filled[take] = c[take] / w[take, None]
        known |= take
        radius *= 2
    out = np.concatenate([np.clip(filled, 0, 255), rgba[..., 3:4]], axis=2).astype(np.uint8)
    return Image.fromarray(out, "RGBA")


ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def main():
    source = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "assets/title/eternal-logo-4k.png")
    target = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "assets/title/eternal-logo.png")
    master = Image.open(source).convert("RGBA")
    art = master.crop(master.getchannel("A").getbbox())
    w, h = art.size
    aspect = FRAME[0] / FRAME[1]
    if w / h < aspect:
        cw, ch = round((h + 2 * MARGIN) * aspect), h + 2 * MARGIN
    else:
        cw, ch = w + 2 * MARGIN, round((w + 2 * MARGIN) / aspect)
    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    canvas.paste(art, ((cw - w) // 2, (ch - h) // 2))
    if cw > WIDTH:
        canvas = canvas.resize((WIDTH, round(WIDTH * ch / cw)), Image.LANCZOS)
        cw, ch = canvas.size
    bleed(canvas).save(target, optimize=True)
    print(f"{target}: {cw}x{ch} (art {w}x{h})")


if __name__ == "__main__":
    main()
