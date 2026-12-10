#!/usr/bin/env python3
"""Make the 4K Eternal logo (assets/title/eternal-logo-4k.png) from the master and Codex's
2x redraws of it (docs/title-logo.md, "The 4K logo").

    tools/title/upscale_logo.py tiles <dir>           cut the master into tiles for Codex
    tools/title/upscale_logo.py merge <dir> [out.png] merge the redraws into the 4K logo

`tiles` writes six overlapping crops of the master on black (tileRC.png) and tiles.json.
Each was given to Codex's image model (gpt-6.1-sol, high) with PROMPT below and saved as
out_tileRC.png. `merge` takes only the redraws' fine detail: each redraw is aligned to a
2x Lanczos upscale of the master by phase correlation, rejected if it no longer matches
the master (correlation under 0.9 at the master's size), high-passed, feathered across
the overlaps, and added to the upscale only inside the opaque art. Shapes, colours, the
glow and the edges all stay the master's; the redraws only sharpen the outlines and
the paper grain.

The redraws are not kept: the 4K logo is the product, as the master itself is.
"""
import json
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MASTER = os.path.join(ROOT, "assets/title/eternal-logo-master.png")
OUT = os.path.join(ROOT, "assets/title/eternal-logo-4k.png")
COLS, ROWS, OVERLAP = 3, 2, 64
SIGMA = 2.0  # the detail layer: the redraw less its blur at this radius (2x pixels)
FEATHER = 128  # the tiles' blend ramp at the overlaps (2x pixels)
PROMPT = (
    "The attached image is a 668x452 crop of a game logo artwork (blackletter \"Skies of "
    "Arcadia Eternal\" letters with white outlines, cyan-to-blue gradients, paper-grain "
    "texture and a feathered wing) on a pure black background. Redraw this exact crop as a "
    "high-resolution master at 1336x904 pixels (exactly 2x). It must be the same picture: "
    "identical framing and crop, every letter, stroke, outline, feather, highlight and "
    "gradient at the same position, size and shape, the same colours, and the same "
    "paper-grain texture inside the letters, only rendered sharper with finer detail, as "
    "if scanned from a larger original. Do not add, remove, move, restyle or redesign "
    "anything; keep parts cut off by the crop edges cut off at the same place; keep the "
    "background pure black (#000000). Output exactly 1336x904."
)


def tiles(directory):
    master = Image.open(MASTER).convert("RGBA")
    w, h = master.size
    tw = (w + (COLS - 1) * OVERLAP + COLS - 1) // COLS
    th = (h + (ROWS - 1) * OVERLAP + ROWS - 1) // ROWS
    boxes = []
    for r in range(ROWS):
        for c in range(COLS):
            x0, y0 = min(c * (tw - OVERLAP), w - tw), min(r * (th - OVERLAP), h - th)
            boxes.append((x0, y0, x0 + tw, y0 + th))
            black = Image.new("RGBA", (tw, th), (0, 0, 0, 255))
            black.alpha_composite(master.crop(boxes[-1]))
            black.convert("RGB").save(os.path.join(directory, f"tile{r}{c}.png"))
    json.dump({"boxes": boxes}, open(os.path.join(directory, "tiles.json"), "w"))


def merge(directory, out):
    master = Image.open(MASTER).convert("RGBA")
    w, h = master.size
    base = master.resize((2 * w, 2 * h), Image.LANCZOS)
    b = np.asarray(base).astype(np.float32)
    black = Image.new("RGBA", base.size, (0, 0, 0, 255))
    black.alpha_composite(base)
    over = np.asarray(black.convert("RGB")).astype(np.float32)
    acc = np.zeros((2 * h, 2 * w, 3), np.float32)
    wsum = np.zeros((2 * h, 2 * w), np.float32)
    boxes = json.load(open(os.path.join(directory, "tiles.json")))["boxes"]
    for k, (x0, y0, x1, y1) in enumerate(boxes):
        name = f"tile{k // COLS}{k % COLS}"
        tw, th = 2 * (x1 - x0), 2 * (y1 - y0)
        r = np.asarray(Image.open(os.path.join(directory, f"out_{name}.png")).convert("RGB")
                       .resize((tw, th), Image.LANCZOS)).astype(np.float32)
        ref = over[2 * y0:2 * y1, 2 * x0:2 * x1]
        a, c = r.mean(2) - r.mean(), ref.mean(2) - ref.mean()
        f = np.fft.fft2(a) * np.conj(np.fft.fft2(c))
        cor = np.fft.ifft2(f / (np.abs(f) + 1e-6)).real
        dy, dx = np.unravel_index(cor.argmax(), cor.shape)
        dy, dx = (dy - th if dy > th // 2 else dy), (dx - tw if dx > tw // 2 else dx)
        r = np.roll(r, (-dy, -dx), (0, 1))
        half = (x1 - x0, y1 - y0)
        small = np.asarray(Image.fromarray(r.astype(np.uint8)).resize(half, Image.LANCZOS), np.float32)
        orig = np.asarray(Image.fromarray(ref.astype(np.uint8)).resize(half, Image.LANCZOS), np.float32)
        match = np.corrcoef(small.ravel(), orig.ravel())[0, 1]
        print(f"{name}: shift {dx},{dy}, match {match:.3f}")
        if match < 0.9:
            print(f"{name}: rejected")
            continue
        blur = np.asarray(Image.fromarray(r.astype(np.uint8)).filter(ImageFilter.GaussianBlur(SIGMA)), np.float32)
        ramp = lambda n: np.clip(np.minimum(np.arange(n) + 1, n - np.arange(n)) / FEATHER, 0, 1)
        weight = np.outer(ramp(th), ramp(tw)).astype(np.float32)
        acc[2 * y0:2 * y1, 2 * x0:2 * x1] += (r - blur) * weight[..., None]
        wsum[2 * y0:2 * y1, 2 * x0:2 * x1] += weight
    detail = acc / np.maximum(wsum, 1e-6)[..., None]
    solid = base.getchannel("A").point(lambda v: 255 if v >= 250 else 0)
    solid = np.asarray(solid.filter(ImageFilter.MinFilter(5)).filter(ImageFilter.GaussianBlur(2)), np.float32) / 255
    b[..., :3] = np.clip(b[..., :3] + detail * solid[..., None], 0, 255)
    Image.fromarray(b.astype(np.uint8), "RGBA").save(out, optimize=True)
    print(f"{out}: {base.size[0]}x{base.size[1]}")


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("tiles", "merge"):
        sys.exit(__doc__)
    os.makedirs(sys.argv[2], exist_ok=True)
    if sys.argv[1] == "tiles":
        tiles(sys.argv[2])
    else:
        merge(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else OUT)


if __name__ == "__main__":
    main()
