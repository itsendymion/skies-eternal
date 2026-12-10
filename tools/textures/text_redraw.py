#!/usr/bin/env python3
"""Find the textures that carry lettering, and redraw them at 4x with the layout held.

    text_redraw.py survey --run NAME=DIR ... --index index.json --pack <pack> -o <work>
    text_redraw.py sheet  --survey <work>/survey.json -o <work>/sheets [--only-2d]
    text_redraw.py typeset <texture> -o <out.png> --font <ttf/otf> [--text <lines.txt>]
    text_redraw.py trace   <texture> -o <out.png> [--fit | --strata L;L;...] [--esrgan <binary>]
                           [--fill-reference PREFIX] [--fill-image PNG[@box]]...
    text_redraw.py compare <texture> --redraw NAME=PNG ... -o <sheet.png>
    text_redraw.py batch   <recipes.json> -o <out> [--only NAME]... [--jobs N] [--no-record]
    text_redraw.py pack    <recipes.json> --redraws <out> --base <pack> -o <new pack>

survey gathers the --dump-textures output of several runs (each DIR holds texture_dumps/
and, when the run had --trace-2d, trace2d.tsv) into <work>/dumps, leaves out what the
texture index maps to field/ and bchara/ model files and was not drawn in 2D (3D scenery
and characters; the boot intro's text is a field model's texture drawn in 2D), and
writes <work>/survey.json: each texture's size, format, the runs and frames it was drawn
in, its largest on-screen size in 640x480 units (so how far it is magnified), and the
pack file that already replaces it. sheet draws contact sheets of the survey's textures,
nearest-neighbour, numbered and labelled, for picking the ones with letters by eye.

typeset and trace make a 4x redraw of one texture whose lettering is a picture (not font
glyphs drawn one by one). Both keep the original's layout: the result, averaged back down
to 1x, is compared with the original's coverage (PSNR and SSIM; compare prints them).

- typeset sets each line again in a font: the line's text comes from --text (one line of
  the texture per line of the file) or from macOS's text recognition (pyobjc Vision), and
  is written beside the output for checking. Each line's size, position and tracking are
  fitted so the 1x downsample matches the original's coverage, then each glyph may move
  by up to 3/4 texel (never closing on its neighbours) to follow the original's spacing.
- trace upscales the coverage 4x (bicubic, or Real-ESRGAN with --esrgan) and sharpens its
  edge with a smoothstep about the half-coverage level: the original's own letter shapes,
  with crisp edges. It keeps every step of the texel grid, so diagonals and curves come
  out blocky; --fit instead fits smooth outlines to the letters (potrace at 2x: straight
  stems stay straight, curves round) at the original's ink weight, and --strata redraws
  outlined lettering layer by layer from its colours (fill, outline, extrusion, shadow).
  Where the original's few texels leave a letter's shape ambiguous (strokes that touch,
  a wavy diagonal), --fill-image takes a clean drawing of the fill made elsewhere (an
  image model given --fill-reference's 8x outline), registers it to the trace and uses
  it in the trace's place, printing how far it drifts from the original.

Both colour the new coverage from the original: the fill's colour and any outline or glow
are sampled from a smoothed upscale of the original's colours, and an outline or glow is
rebuilt around the new letters at the width the original's has (docs/texture-packs.md,
"Redrawing lettering").

batch runs trace over every texture a recipe file lists, each a list of parts (a box and
its trace arguments, optionally keeping ink to its sprite's cell, moved, or taken as
square pixels), laid into the original's upscale or the pack's own image, and records the
scores, each drawing's drift and any ink spilled across a sprite edge back into the file.
pack makes a pack of hard links to a base pack with the redraws dropped in, for
compress.py to convert only those (docs/texture-packs.md, "A whole pack's lettering").
"""

import argparse
import collections
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile

NAME = re.compile(
    r"tex1_(\d+)x(\d+)(?:_m)?_([0-9a-f]{16}|\$)(?:_([0-9a-f]{16}|\$))?_(\d+)(?:_mip\d+)?\.(png|dds)$")
FORMATS = {0: "I4", 1: "I8", 2: "IA4", 3: "IA8", 4: "RGB565", 5: "RGB5A3", 6: "RGBA8",
           8: "C4", 9: "C8", 10: "C14X2", 14: "CMPR"}
SCALE = 4


def parse_name(name):
    """(width, height, texture hash, palette hash or None, format) of a Dolphin texture name."""
    m = NAME.match(os.path.basename(name))
    if not m:
        return None
    return int(m.group(1)), int(m.group(2)), m.group(3), m.group(4), int(m.group(5))


def key_of(name):
    """What a pack name and a dump name share: size, texture hash and format."""
    p = parse_name(name)
    return None if p is None else (p[0], p[1], p[2], p[4])


def lookup_of(name):
    """The lookup name (.png) of a dump or pack file."""
    stem = os.path.basename(name)
    return re.sub(r"\.(dds|png)$", ".png", stem)


# --- loading ------------------------------------------------------------------------

def load_rgba(path):
    """A texture dump or pack image as an RGBA float array in 0..1."""
    import numpy as np
    from PIL import Image
    with Image.open(path) as im:
        return np.asarray(im.convert("RGBA"), dtype=np.float32) / 255.0


def coverage(rgba):
    """The lettering's coverage: alpha, unless the texture is opaque, then the channel
    (luminance or its inverse) that separates the marks from the background best."""
    import numpy as np
    a = rgba[..., 3]
    if a.min() < 0.98:
        return a / max(a.max(), 1e-6)
    lum = rgba[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
    lo, hi = np.percentile(lum, 1), np.percentile(lum, 99)
    c = (lum - lo) / max(hi - lo, 1e-6)
    # the background is what most of the texture is
    return np.clip(c if np.median(c) < 0.5 else 1 - c, 0, 1)


# --- survey --------------------------------------------------------------------------

def read_trace(path):
    """Each textured line of a --trace-2d file: (frame, x0, y0, x1, y1, lookup, (u0, v0, u1, v1))."""
    rows = []
    with open(path) as f:
        for line in f:
            if line.startswith("#"):
                continue
            c = line.rstrip("\n").split("\t")
            if len(c) < 13 or c[7] == "-":
                continue
            try:
                frame = int(c[0])
                x0, y0, x1, y1 = map(float, c[1:5])
                uv = None
                if c[12] != "-":
                    a, b = c[12].split("-", 1) if c[12].count("-") == 1 else c[12].rsplit("-", 1)
                    u0, v0 = map(float, a.split(","))
                    u1, v1 = map(float, b.split(","))
                    uv = (u0, v0, u1, v1)
            except ValueError:
                continue
            rows.append((frame, x0, y0, x1, y1, c[7], uv))
    return rows


def command_survey(args):
    os.makedirs(os.path.join(args.output, "dumps"), exist_ok=True)
    excluded_prefixes = tuple(args.exclude)
    model_of = {}
    if args.index:
        with open(args.index) as f:
            for e in json.load(f):
                k = key_of(e["lookup"])
                if k is not None:
                    model_of.setdefault(k, set()).add(e["file"])
    pack = {}
    if args.pack:
        for root, _, files in os.walk(args.pack):
            for name in files:
                k = key_of(name)
                if k is not None and "_mip" not in name:
                    pack[k] = os.path.join(root, name)

    textures = {}
    for spec in args.run:
        run, directory = spec.split("=", 1)
        dumps = os.path.join(directory, "texture_dumps")
        for name in sorted(os.listdir(dumps)) if os.path.isdir(dumps) else []:
            p = parse_name(name)
            if p is None:
                continue
            lookup = lookup_of(name)
            t = textures.get(lookup)
            if t is None:
                dest = os.path.join(args.output, "dumps", name)
                if not os.path.exists(dest):
                    try:
                        os.link(os.path.join(dumps, name), dest)
                    except OSError:
                        shutil.copy2(os.path.join(dumps, name), dest)
                t = textures[lookup] = {
                    "lookup": lookup, "dump": os.path.relpath(dest, args.output),
                    "width": p[0], "height": p[1], "format": FORMATS.get(p[4], str(p[4])),
                    "runs": [], "frames": {}, "screen": None, "magnification": None,
                    "models": sorted(model_of.get(key_of(name), ())),
                }
            if run not in t["runs"]:
                t["runs"].append(run)
        trace = os.path.join(directory, "trace2d.tsv")
        if not os.path.exists(trace):
            continue
        for frame, x0, y0, x1, y1, lookup, uv in read_trace(trace):
            t = textures.get(lookup)
            if t is None:
                continue
            fr = t["frames"].setdefault(run, [frame, frame, 0])
            fr[0], fr[1], fr[2] = min(fr[0], frame), max(fr[1], frame), fr[2] + 1
            w, h = x1 - x0, y1 - y0
            if t["screen"] is None or w * h > t["screen"][2] * t["screen"][3]:
                t["screen"] = [round(x0, 1), round(y0, 1), round(w, 1), round(h, 1)]
                if uv and uv[2] > uv[0] and uv[3] > uv[1]:
                    t["uv"] = [round(v, 1) for v in uv]
                    # screen units (640x480) per texel; x3 for 1440p at 4:3
                    t["magnification"] = round(max(w / (uv[2] - uv[0]), h / (uv[3] - uv[1])), 2)

    kept, dropped = [], 0
    for lookup in sorted(textures):
        t = textures[lookup]
        # a model texture drawn in 2D is a picture on the screen (the boot intro's text
        # is field/a299a00.mld ob1022), so only what is drawn in 3D alone is left out
        if not t["frames"] and t["models"] and all(m.startswith(excluded_prefixes) for m in t["models"]):
            dropped += 1
            continue
        k = key_of(lookup)
        if k in pack:
            t["pack"] = os.path.relpath(pack[k], args.pack)
            try:
                from PIL import Image
                with Image.open(pack[k]) as im:
                    t["pack_size"] = list(im.size)
            except OSError:
                pass
        t["drawn_2d"] = bool(t["frames"])
        kept.append(t)
    with open(os.path.join(args.output, "survey.json"), "w") as f:
        json.dump({"runs": args.run, "textures": kept}, f, indent=1)
    print(f"{len(textures)} textures dumped, {dropped} left out as {', '.join(args.exclude)} models, "
          f"{len(kept)} in survey.json ({sum(t['drawn_2d'] for t in kept)} drawn in 2D)")


# --- contact sheets -------------------------------------------------------------------

def _label_font(size):
    from PIL import ImageFont
    for path in ("/System/Library/Fonts/Menlo.ttc", "/System/Library/Fonts/Supplemental/Arial.ttf",
                 "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"):
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def command_sheet(args):
    import numpy as np
    from PIL import Image, ImageDraw
    with open(args.survey) as f:
        survey = json.load(f)
    base = os.path.dirname(os.path.abspath(args.survey))
    items = [t for t in survey["textures"] if t["drawn_2d"] or not args.only_2d]
    if args.not_2d:
        items = [t for t in items if not t["drawn_2d"]]
    items.sort(key=lambda t: (-(t["width"] * t["height"]), t["lookup"]))
    os.makedirs(args.output, exist_ok=True)
    tile, label_h, cols, rows = args.tile, 34, args.cols, args.rows
    font = _label_font(11)
    per = cols * rows
    index = []
    for s in range(0, len(items), per):
        sheet = Image.new("RGB", (cols * tile, rows * (tile + label_h)), (24, 24, 24))
        draw = ImageDraw.Draw(sheet)
        for i, t in enumerate(items[s:s + per]):
            number = s + i
            img = Image.open(os.path.join(base, t["dump"])).convert("RGBA")
            w, h = img.size
            f = max(1, min((tile - 4) // w, (tile - 4) // h)) if max(w, h) <= tile - 4 else 0
            img = img.resize((w * f, h * f), Image.NEAREST) if f else img.resize(
                (max(1, w * (tile - 4) // max(w, h)), max(1, h * (tile - 4) // max(w, h))), Image.NEAREST)
            # half the tile on a light ground, half on a dark one, so black and white marks both show
            bg = Image.new("RGBA", img.size, (200, 200, 205, 255))
            dark = Image.new("RGBA", (img.size[0], img.size[1] // 2 or 1), (40, 40, 70, 255))
            bg.paste(dark, (0, img.size[1] - dark.size[1]))
            bg.alpha_composite(img)
            x, y = (i % cols) * tile, (i // cols) * (tile + label_h)
            sheet.paste(bg.convert("RGB"), (x + (tile - img.size[0]) // 2, y + (tile - img.size[1]) // 2))
            name = t["lookup"][5:].replace(".png", "")
            draw.text((x + 3, y + tile + 1), f"#{number} {t['width']}x{t['height']} {t['format']}",
                      fill=(255, 230, 120), font=font)
            draw.text((x + 3, y + tile + 16), name[name.index("_") + 1:][:20], fill=(180, 180, 180), font=font)
            index.append({"number": number, "lookup": t["lookup"], "sheet": len(index) // per})
        sheet.save(os.path.join(args.output, f"sheet_{s // per:03d}.png"))
    with open(os.path.join(args.output, "sheets.json"), "w") as f:
        json.dump(index, f, indent=0)
    print(f"{len(items)} textures on {math.ceil(len(items) / per)} sheets in {args.output}")

# --- masks and colour ------------------------------------------------------------------

def mask_of(rgba, kind):
    """The lettering's coverage (0..1) under one of the --mask rules.

    alpha: the alpha channel (text on a transparent ground); dark / light: dark or light
    marks on an opaque ground, by luminance; bright: the light fill of outlined lettering
    (luminance where opaque), leaving its dark outline out, and bright:T with the edge at
    luminance T, to leave out a lighter outer ring as well; dark:T: marks darker than
    luminance T (dark letters on parchment); auto: alpha when the texture
    has any transparency, else dark or light, whichever the ground isn't."""
    import numpy as np
    a = rgba[..., 3]
    lum = rgba[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
    if kind == "auto":
        kind = "alpha" if a.min() < 0.98 else ("dark" if np.median(lum) > 0.5 else "light")
    if kind == "alpha":
        return a / max(float(a.max()), 1e-6)
    if kind.startswith("dark:"):
        # dark:T: marks darker than luminance T (over 0.1 either side), on a textured ground
        # whose own darker specks the percentile rule would take for marks
        t = float(kind.partition(":")[2])
        return np.clip(((t + 0.1) - lum) / 0.2, 0, 1) * (a > 0.5)
    if kind.startswith("bright"):
        # bright:T puts the edge at luminance T (default 0.5), over 0.1 either side
        t = float(kind.partition(":")[2] or 0.5)
        return np.clip((lum - (t - 0.1)) / 0.2, 0, 1) * (a > 0.5)
    lo, hi = np.percentile(lum, 0.5), np.percentile(lum, 99.5)
    c = np.clip((lum - lo) / max(hi - lo, 1e-6), 0, 1)
    return 1 - c if kind == "dark" else c


def resolve_mask(rgba, kind):
    import numpy as np
    if kind != "auto":
        return kind
    a = rgba[..., 3]
    lum = rgba[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
    return "alpha" if a.min() < 0.98 else ("dark" if np.median(lum) > 0.5 else "light")


def upscale(img, s=SCALE):
    import cv2
    h, w = img.shape[:2]
    return cv2.resize(img, (w * s, h * s), interpolation=cv2.INTER_CUBIC)


def downscale(img, s=SCALE):
    """Box average back to the texture's own size, as a mip level is made."""
    h, w = img.shape[:2]
    return img.reshape(h // s, s, w // s, s, *img.shape[2:]).mean(axis=(1, 3))


def signed_distance(mask):
    """Distance to the 0.5 edge in pixels, positive outside, negative inside; on the
    anti-aliased edge itself, 0.5 - coverage, so level sets of it are smooth."""
    import cv2
    import numpy as np
    inside = (mask >= 0.5).astype(np.uint8)
    out = cv2.distanceTransform(1 - inside, cv2.DIST_L2, cv2.DIST_MASK_PRECISE)
    ins = cv2.distanceTransform(inside, cv2.DIST_L2, cv2.DIST_MASK_PRECISE)
    d = np.where(inside > 0, -ins + 0.5, out - 0.5).astype(np.float32)
    edge = (mask > 0.02) & (mask < 0.98) & (np.abs(d) < 1.5)
    d[edge] = 0.5 - mask[edge]
    return d


def local_colour(premult, weight, sigma_px):
    """Normalised convolution: the weighted local mean of premultiplied RGBA, with a wider
    fallback where the weight is thin."""
    import cv2
    import numpy as np
    out = None
    for sg in (sigma_px, sigma_px * 4, sigma_px * 16):
        k = int(sg * 3) * 2 + 1
        num = cv2.GaussianBlur(premult * weight[..., None], (k, k), sg)
        den = cv2.GaussianBlur(weight, (k, k), sg)
        col = num / np.maximum(den, 1e-6)[..., None]
        if out is None:
            out, have = col, den > 1e-3
        else:
            out = np.where(have[..., None], out, col)
            have |= den > 1e-3
    return out


def parse_layers(text):
    """--layers: rings around the letters, innermost first, each 'R' (out to R texels from
    the letters' edge) or 'R@DX,DY' (that ring moved by DX,DY texels: a drop shadow).
    '1;2.2;2.2@1.5,1.5': a 1-texel outline, a second one to 2.2, and a shadow of the
    second offset down and right."""
    rings = []
    for part in filter(None, (text or "").split(";")):
        r, _, off = part.partition("@")
        dx, dy = (float(v) for v in off.split(",")) if off else (0.0, 0.0)
        rings.append((float(r), dx, dy))
    return rings


def smooth_step_mask(d, r, s):
    """Coverage of {distance < r} with a one-pixel anti-aliased edge (d in 4x pixels)."""
    import numpy as np
    return np.clip(r * s - d + 0.5, 0, 1)


def shifted(img, dx, dy, border=0.0):
    import cv2
    import numpy as np
    m = np.float32([[1, 0, dx], [0, 1, dy]])
    return cv2.warpAffine(img, m, (img.shape[1], img.shape[0]), flags=cv2.INTER_LINEAR,
                          borderMode=cv2.BORDER_CONSTANT, borderValue=border)


def transfer_colour(rgba, cov, new_cov, box=None, reach=12.0, step=0.5, sigma=1.0, layers=None, halo_start=1.0,
                    ground=None):
    """Colour a new 4x coverage from the original.

    The letters themselves are new_cov, crisp, in the colour the original has inside its
    letters nearby (so a gradient fill comes back). Around them:
    - with layers (parse_layers), each ring is the new letters grown by its radius, crisp,
      in the colour the original has in the same ring nearby; a moved ring is a shadow;
    - otherwise each 4x pixel outside the letters takes the colour the original has,
      nearby, at the same distance from its letters (at least halo_start texels out, so
      the letters' own soft edge isn't copied): a glow or soft shadow comes back as it was.
    Further than reach texels from any letter, and outside box, the result is the
    original's bicubic upscale (the ground of an opaque texture, other atlas pieces).
    With ground (a 4x RGBA: the ground with the old letters taken out, ruled_lines.ground)
    the new letters are laid on it instead: a halo copy carries a ruled line beside a
    letter to wherever the new letter's edge is as far away, so the line wobbles."""
    import numpy as np
    s = SCALE
    up = np.clip(upscale(rgba), 0, 1)
    premult = up.copy()
    premult[..., :3] *= premult[..., 3:4]
    old4 = np.clip(upscale(cov), 0, 1)
    d_old = signed_distance(old4) / s
    d_new = signed_distance(new_cov) / s
    sg = sigma * s
    # the fill: colour from the original's letters, alpha from the new coverage
    # sampled away from the letters' anti-aliased edge, which mixes in what lies under it
    inner = np.clip(-d_old / 0.5 - 0.5, 0, 1) * (old4 > 0.5)
    fill = local_colour(premult, inner.astype(np.float32), sg)
    fill_a = np.clip(fill[..., 3:4], 1e-4, 1)
    fill_rgb = fill[..., :3] / fill_a
    # what lies under the letters' new edge
    if ground is not None:
        under = ground
    elif layers:
        under = np.zeros_like(premult)
        plain = sorted(r[0] for r in layers if not (r[1] or r[2]))
        moved = [r for r in layers if r[1] or r[2]]  # innermost first, as given
        outer = max(plain) if plain else 0.0
        # paint outermost first: the moved rings (shadows) from the last given, then the
        # plain rings from the largest in
        order = list(reversed(moved)) + [(r, 0.0, 0.0) for r in reversed(plain)]
        for radius, dx, dy in order:
            if dx or dy:
                m_old = shifted(smooth_step_mask(d_old * s, radius, s), dx * s, dy * s)
                m_new = shifted(smooth_step_mask(d_new * s, radius, s), dx * s, dy * s)
                # sample this ring where nothing nearer the letters covers it
                m_old = m_old * (1 - smooth_step_mask(d_old * s, outer + 0.5, s))
                for r2, dx2, dy2 in moved[:moved.index((radius, dx, dy))]:
                    m_old = m_old * (1 - shifted(smooth_step_mask(d_old * s, r2 + 0.5, s), dx2 * s, dy2 * s))
            else:
                inner_r = max([0.0] + [p for p in plain if p < radius])
                # sampled in the middle of the ring, clear of the edges that mix in its neighbours
                lo = min(inner_r + 0.5, (inner_r + radius) / 2 - 0.25)
                hi = max(radius - 0.25, lo + 0.5)
                m_old = smooth_step_mask(d_old * s, hi, s) * (1 - smooth_step_mask(d_old * s, lo, s))
                m_new = smooth_step_mask(d_new * s, radius, s)
            col = local_colour(premult, m_old.astype(np.float32), sg)
            a = np.clip(col[..., 3:4], 1e-4, 1)
            layer = np.concatenate([col[..., :3] / a, a * m_new[..., None]], axis=2)
            under = over(layer, under)
        far = np.clip((d_new - reach) / step, 0, 1)[..., None]
        under = under * (1 - far) + unpremultiply(premult) * far
    else:
        dd = np.maximum(d_new, halo_start)
        acc = np.zeros_like(premult)
        total = np.zeros(premult.shape[:2], np.float32)
        for e in np.arange(halo_start, reach + step, step):
            w_new = np.clip(1 - np.abs(dd - e) / step, 0, 1)
            if not w_new.any():
                continue
            w_old = np.clip(1 - np.abs(d_old - e) / step, 0, 1).astype(np.float32)
            if not w_old.any():
                continue
            acc += local_colour(premult, w_old, sg) * w_new[..., None]
            total += w_new
        have = total > 1e-4
        band = premult.copy()
        band[have] = acc[have] / total[have][:, None]
        far = (d_new > reach)
        band[far] = premult[far]
        under = unpremultiply(band)
    top = np.concatenate([fill_rgb, fill_a * new_cov[..., None]], axis=2)
    res = over(top, under)
    if box is not None:
        x0, y0, x1, y1 = [v * s for v in box]
        keep = np.ones(res.shape[:2], bool)
        keep[y0:y1, x0:x1] = False
        res[keep] = up[keep]
    return np.clip(res, 0, 1)


def unpremultiply(p):
    import numpy as np
    a = np.clip(p[..., 3:4], 0, 1)
    return np.concatenate([np.where(a > 1e-4, p[..., :3] / np.maximum(a, 1e-4), 0), a], axis=2)


def over(top, bottom):
    """Straight-alpha 'over'."""
    import numpy as np
    ta, ba = top[..., 3:4], bottom[..., 3:4]
    a = ta + ba * (1 - ta)
    rgb = (top[..., :3] * ta + bottom[..., :3] * ba * (1 - ta)) / np.maximum(a, 1e-6)
    return np.concatenate([rgb, a], axis=2)


def save_rgba(path, arr):
    import numpy as np
    from PIL import Image
    Image.fromarray((np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA").save(path)


def parse_box(text):
    return None if not text else tuple(int(v) for v in text.split(","))


# --- trace ---------------------------------------------------------------------------

def esrgan_upscale(gray, binary):
    """Real-ESRGAN (realesr-animevideov3) 4x of a grey image in 0..1, edges padded."""
    import numpy as np
    from PIL import Image
    pad = 8
    padded = np.pad(gray, pad, mode="edge")
    with tempfile.TemporaryDirectory() as tmp:
        src, dst = os.path.join(tmp, "in.png"), os.path.join(tmp, "out.png")
        Image.fromarray((padded * 255 + 0.5).astype(np.uint8)).convert("RGB").save(src)
        subprocess.run([binary, "-i", src, "-o", dst, "-n", "realesr-animevideov3", "-s", "4", "-f", "png",
                        "-m", os.path.join(os.path.dirname(binary), "models")],
                       check=True, capture_output=True)
        out = np.asarray(Image.open(dst).convert("L"), np.float32) / 255
    p = pad * SCALE
    return out[p:-p, p:-p]


def trace_coverage(cov, esrgan=None, edge=0.35, box=None):
    """The original's own letter shapes at 4x with a crisp edge: the coverage upscaled
    (bicubic, or Real-ESRGAN), then a smoothstep about 0.5 over edge 4x pixels."""
    import numpy as np
    up = esrgan_upscale(cov, esrgan) if esrgan else np.clip(upscale(cov), 0, 1)
    # the smoothstep's width in coverage units: about one 4x pixel across the edge
    gy, gx = np.gradient(up)
    slope = np.median(np.hypot(gx, gy)[(up > 0.3) & (up < 0.7)]) if ((up > 0.3) & (up < 0.7)).any() else 0.1
    half = max(slope * edge, 0.02)
    t = np.clip((up - (0.5 - half)) / (2 * half), 0, 1)
    new = t * t * (3 - 2 * t)
    if box is not None:
        x0, y0, x1, y1 = [v * SCALE for v in box]
        keep = np.clip(upscale(cov), 0, 1)
        keep[y0:y1, x0:x1] = new[y0:y1, x0:x1]
        new = keep
    return new


def _bezier(p0, p1, p2, p3, n=12):
    import numpy as np
    t = np.linspace(0, 1, n + 1)[1:, None]
    return (1 - t) ** 3 * p0 + 3 * (1 - t) ** 2 * t * p1 + 3 * (1 - t) * t ** 2 * p2 + t ** 3 * p3


def outline_paths(cov, up=2, alphamax=1.2, tolerance=0.4, level=0.5, speck=0.5):
    """The letters' outlines as smooth closed paths in texel coordinates: the coverage
    upscaled `up` times (bicubic), cut at half coverage, and fitted with potrace (straight
    runs and Bezier curves, corners where the turn is sharper than alphamax allows).

    The bitmap is only `up` times the texture so that the steps a texel's edge leaves
    are within potrace's tolerance: fitted at 4x, a one-texel stair is four pixels long
    and survives as a lump on a stem or a wobble on a diagonal. Islands and holes smaller
    than speck square texels are dropped."""
    import cv2
    import numpy as np
    pad = 2
    u = cv2.resize(np.pad(cov, pad), None, fx=up, fy=up, interpolation=cv2.INTER_CUBIC)
    return [p / up - pad for p in potrace_paths(u, level, max(int(speck * up * up), 1), alphamax, tolerance)]


def potrace_paths(u, level, turdsize, alphamax, tolerance):
    """potrace's outlines of {u > level} as closed polylines (curves sampled), in the
    bitmap's pixel coordinates (pixel corners on integers)."""
    import numpy as np
    import potrace  # pip install potracer
    paths = []
    for curve in potrace.Bitmap(u <= level).trace(turdsize=turdsize, alphamax=alphamax, opticurve=True,
                                               opttolerance=tolerance):
        cur = np.array([curve.start_point.x, curve.start_point.y])
        pts = []
        for seg in curve.segments:
            end = np.array([seg.end_point.x, seg.end_point.y])
            if seg.is_corner:
                pts += [np.array([seg.c.x, seg.c.y]), end]
            else:
                pts += list(_bezier(cur, np.array([seg.c1.x, seg.c1.y]), np.array([seg.c2.x, seg.c2.y]), end))
            cur = end
        paths.append(np.array(pts))
    return paths


def fill_paths(paths, h, w, s=SCALE, ss=4):
    """Coverage of the paths (even-odd, so holes stay open) at s times the texture,
    anti-aliased by ss x ss supersampling."""
    import numpy as np
    from PIL import Image, ImageDraw
    W, H = w * s * ss, h * s * ss
    acc = np.zeros((H, W), bool)
    for path in paths:
        if len(path) < 3:
            continue
        im = Image.new("1", (W, H), 0)
        ImageDraw.Draw(im).polygon([tuple(v) for v in path * s * ss], fill=1)
        acc ^= np.asarray(im)
    return acc.reshape(h * s, ss, w * s, ss).mean(axis=(1, 3)).astype(np.float32)


def fit_coverage(cov, up=2, alphamax=1.2, tolerance=0.4, box=None):
    """The original's own letter shapes at 4x, as fitted outlines (outline_paths): straight
    stems stay straight and curves come out smooth, where trace_coverage keeps every step
    of the texel grid.

    The cut level is searched so the fitted letters hold as much ink as the original's
    (their 1x average coverage): cut at 0.5, letters a texel or two wide come out a
    little bolder, because the upscale's overshoot widens them."""
    import numpy as np
    x0, y0, x1, y1 = box if box is not None else (0, 0, cov.shape[1], cov.shape[0])
    fill = fill_paths(fit_paths(cov[y0:y1, x0:x1], up, alphamax, tolerance), y1 - y0, x1 - x0)
    if box is None:
        return fill
    new = np.clip(upscale(cov), 0, 1)
    new[y0 * SCALE:y1 * SCALE, x0 * SCALE:x1 * SCALE] = fill
    return new


def fit_paths(part, up=2, alphamax=1.2, tolerance=0.4):
    """fit_coverage's outlines of a coverage crop (texel coordinates), at the cut level
    that keeps the crop's ink."""
    target = float(part.sum()) * SCALE * SCALE
    lo, hi = 0.3, 0.7
    best = None
    for _ in range(7):
        level = (lo + hi) / 2
        paths = outline_paths(part, up, alphamax, tolerance, level)
        ink = float(fill_paths(paths, *part.shape).sum())
        if best is None or abs(ink - target) < abs(best[1] - target):
            best = (paths, ink, level)
        if ink > target:
            lo = level
        else:
            hi = level
    return best[0]


def parse_strata(text):
    """--strata: the lettering's colour layers, innermost first, separated by ';', each one
    or more RRGGBB colours joined by '+' (a gradient fill is its ends). 'ffffff+ffff00;
    353774;4fa6fb+3f57c1;8d8ec5': a white-to-yellow fill, a navy outline, a blue extrusion,
    a lavender shadow."""
    import numpy as np
    strata = []
    for part in filter(None, (text or "").replace(" ", "").split(";")):
        strata.append([np.array([int(c[i:i + 2], 16) / 255 for i in (0, 2, 4)], np.float32)
                       for c in part.split("+")])
    return strata


def strata_membership(rgba, strata):
    """Each texel's share in each stratum (rows sum to 1 where opaque): the nearest two
    reference colours of different strata split it by where it lies between them, so an
    anti-aliased texel between the fill and the outline counts as part of both."""
    import numpy as np
    refs = [(k, c) for k, cols in enumerate(strata) for c in cols]
    rgb = rgba[..., :3]
    d = np.stack([np.linalg.norm(rgb - c, axis=-1) for _, c in refs], -1)
    order = np.argsort(d, -1)
    h, w = rgb.shape[:2]
    member = np.zeros((h, w, len(strata)), np.float32)
    first = order[..., 0]
    k1 = np.array([k for k, _ in refs])[first]
    # the nearest reference of another stratum
    other = np.full((h, w), -1)
    for j in range(1, len(refs)):
        cand = order[..., j]
        kc = np.array([k for k, _ in refs])[cand]
        take = (other < 0) & (kc != k1)
        other[take] = cand[take]
    c1 = np.stack([refs[i][1] for i in range(len(refs))])[first]
    c2 = np.stack([refs[i][1] for i in range(len(refs))])[np.maximum(other, 0)]
    seg = c2 - c1
    t = np.clip(((rgb - c1) * seg).sum(-1) / np.maximum((seg * seg).sum(-1), 1e-6), 0, 1)
    t = np.where(other >= 0, t, 0)
    k2 = np.array([k for k, _ in refs])[np.maximum(other, 0)]
    yy, xx = np.mgrid[:h, :w]
    member[yy, xx, k1] += 1 - t
    member[yy, xx, k2] += t
    return member


def fit_strata(rgba, strata, up=2, alphamax=1.2, tolerance=0.4, box=None, sigma=1.0):
    """Layered lettering (a fill inside an outline, an extrusion, a shadow) redrawn layer
    by layer: each layer's region together with everything inside it is a nested shape
    taken from the original's own colours, fitted with smooth outlines (outline_paths),
    and painted outermost first in the colour the original has in that layer nearby (so a
    gradient fill comes back). The outermost shape is the original's alpha."""
    import cv2
    import numpy as np
    x0, y0, x1, y1 = box if box is not None else (0, 0, rgba.shape[1], rgba.shape[0])
    part = rgba[y0:y1, x0:x1]
    h, w = part.shape[:2]
    alpha = part[..., 3]
    member = strata_membership(part, strata) * alpha[..., None]
    up4 = np.clip(upscale(part), 0, 1)
    premult = up4.copy()
    premult[..., :3] *= premult[..., 3:4]
    member4 = np.clip(upscale(member), 0, 1)
    res = np.zeros((h * SCALE, w * SCALE, 4), np.float32)
    n = len(strata)
    for k in reversed(range(n)):
        nested = alpha if k == n - 1 else np.clip(member[..., :k + 1].sum(-1), 0, 1)
        # a texel halfway between two layers' colours can leave pinholes in a layer:
        # drop holes and specks under two square texels
        shape = fill_paths(outline_paths(nested, up, alphamax, tolerance, speck=2.0), h, w)
        # colour from the layer's own texels, clear of the anti-aliased texels at its
        # edges (which mix in the next layer's colour)
        weight = cv2.erode(((member4[..., k] > 0.85) & (premult[..., 3] > 0.5)).astype(np.uint8),
                           np.ones((5, 5), np.uint8)).astype(np.float32)
        if not weight.any():
            weight = (member4[..., k] > 0.6).astype(np.float32) * (premult[..., 3] > 0.5)
        col = local_colour(premult, weight, sigma * SCALE)
        a = np.clip(col[..., 3:4], 1e-4, 1)
        layer = np.concatenate([col[..., :3] / a, shape[..., None] * float(alpha.max())], axis=2)
        res = over(layer, res)
    if box is None:
        return res
    out = np.clip(upscale(rgba), 0, 1)
    out[y0 * SCALE:y1 * SCALE, x0 * SCALE:x1 * SCALE] = res
    return out


def _sweep_distance(d, vx, vy, steps=None):
    """Distance to a shape swept along (vx, vy) pixels from where it is: the least of d
    over the shape's copies moved by t*(vx, vy), t from 0 to 1."""
    import numpy as np
    n = steps or max(int(np.ceil(max(abs(vx), abs(vy)))) + 1, 2)
    out = d.copy()
    for t in np.linspace(0, 1, n)[1:]:
        out = np.minimum(out, shifted(d, vx * t, vy * t, border=1e6) if (vx or vy) else d)
    return out


def _distance_outside(cov):
    """Distance in pixels from each pixel to a shape given as coverage (0 inside)."""
    import cv2
    import numpy as np
    inside = (cov >= 0.5).astype(np.uint8)
    return cv2.distanceTransform(1 - inside, cv2.DIST_L2, cv2.DIST_MASK_PRECISE).astype(np.float32) - 0.5 * (inside == 0) + (0.5 - cov) * ((cov > 0.02) & (cov < 0.98))


def fit_grown_layers(rgba, strata, up=2, alphamax=1.2, tolerance=0.4, box=None, sigma=1.0, log=None,
                     given=None, fill=None):
    """Outlined lettering rebuilt from its fill: the innermost layer (the fill) is fitted
    with smooth outlines, and each layer outside it is the one inside it grown by a radius
    and swept along an offset (an outline: offset 0; an extrusion or a drop shadow: moved
    down and to the right), with the radius and offset that best match where the
    original has that layer. So every outline is whole and every edge is smooth, where
    fitting each layer's own texels (fit_strata) keeps the gaps the original's low
    resolution leaves in a one-texel outline. `given` sets some layers' (radius, dx, dy)
    instead of fitting them (None for a layer to fit). `fill` is the fill's 4x coverage
    over the box, given (a clean redraw: apply_fill_images) instead of fitted."""
    import numpy as np
    x0, y0, x1, y1 = box if box is not None else (0, 0, rgba.shape[1], rgba.shape[0])
    part = rgba[y0:y1, x0:x1]
    h, w = part.shape[:2]
    alpha = part[..., 3]
    member = strata_membership(part, strata) * alpha[..., None]
    n = len(strata)
    targets = [alpha if k == n - 1 else np.clip(member[..., :k + 1].sum(-1), 0, 1) for k in range(n)]
    # the fill: fitted outlines at the original's ink
    if fill is None:
        fill = fit_coverage(targets[0], up, alphamax, tolerance)
    shapes, params = [fill], []
    # fit each outer layer at 2x (fast), render at 4x
    f = 2
    fill2 = fill.reshape(h * f, SCALE // f, w * f, SCALE // f).mean(axis=(1, 3))
    base2 = _distance_outside(fill2)
    base4 = _distance_outside(fill)
    inner2 = fill2 >= 0.5
    for k in range(1, n):
        # scored on the layer's own ring (what it adds outside the layers inside it), which
        # the inner layers' area would otherwise drown
        tgt = (cv2_resize(targets[k], w * f, h * f) >= 0.5) & ~inner2
        best = None
        fixed = given[k - 1] if given and k - 1 < len(given) else None
        if fixed is not None:
            r, vx, vy = fixed
            d = _sweep_distance(base2, vx * f, vy * f)
            m = (d < r * f) & ~inner2
            best = (np.count_nonzero(m & tgt) / max(np.count_nonzero(m | tgt), 1), r, vx, vy)
        for vy in ([] if fixed is not None else np.arange(-1, 6.01, 0.5)):
            for vx in np.arange(-2, 6.01, 0.5):
                d = _sweep_distance(base2, vx * f, vy * f)
                for r in np.arange(0, 3.01, 0.25):
                    m = (d < r * f) & ~inner2
                    inter = np.count_nonzero(m & tgt)
                    iou = inter / max(np.count_nonzero(m | tgt), 1)
                    if best is None or iou > best[0]:
                        best = (iou, r, vx, vy)
        iou, r, vx, vy = best
        params.append((r, vx, vy, iou))
        if log:
            log(f"layer {k}: grow {r:.2f} texels, sweep {vx:+.1f},{vy:+.1f} (IoU {iou:.3f})")
        d4 = _sweep_distance(base4, vx * SCALE, vy * SCALE)
        shapes.append(np.clip(r * SCALE - d4 + 0.5, 0, 1).astype(np.float32))
        d2 = _sweep_distance(base2, vx * f, vy * f) - r * f
        inner2 = inner2 | (d2 < 0)
        base2 = np.minimum(base2, d2)
        base4 = np.minimum(base4, d4 - r * SCALE)
    # colour: each layer from the original's texels of that layer nearby
    import cv2
    up4 = np.clip(upscale(part), 0, 1)
    premult = up4.copy()
    premult[..., :3] *= premult[..., 3:4]
    member4 = np.clip(upscale(member), 0, 1)
    res = np.zeros((h * SCALE, w * SCALE, 4), np.float32)
    for k in reversed(range(n)):
        weight = cv2.erode(((member4[..., k] > 0.85) & (premult[..., 3] > 0.5)).astype(np.uint8),
                           np.ones((5, 5), np.uint8)).astype(np.float32)
        if not weight.any():
            weight = (member4[..., k] > 0.6).astype(np.float32) * (premult[..., 3] > 0.5)
        col = local_colour(premult, weight, sigma * SCALE * (1 if k == 0 else 3))
        a = np.clip(col[..., 3:4], 1e-4, 1)
        layer = np.concatenate([col[..., :3] / a, shapes[k][..., None] * float(alpha.max())], axis=2)
        res = over(layer, res)
    if box is None:
        return res
    out = np.clip(upscale(rgba), 0, 1)
    out[y0 * SCALE:y1 * SCALE, x0 * SCALE:x1 * SCALE] = res
    return out


def cv2_resize(img, w, h):
    import cv2
    return cv2.resize(img, (w, h), interpolation=cv2.INTER_LINEAR)


# --- a clean fill drawn elsewhere ------------------------------------------------------

def image_coverage(path):
    """The letters' coverage in a fill image: its alpha when it has transparency, else its
    darkness (black letters on white)."""
    import numpy as np
    rgba = load_rgba(path)
    a = rgba[..., 3]
    if a.min() < 0.98:
        return a / max(float(a.max()), 1e-6)
    lum = rgba[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
    lo, hi = np.percentile(lum, 0.5), np.percentile(lum, 99.5)
    return np.clip((hi - lum) / max(hi - lo, 1e-6), 0, 1)


def _ink_box(cov):
    """Corners (x0, y0, x1, y1) of the ink above half coverage, specks opened away."""
    import cv2
    import numpy as np
    m = cv2.morphologyEx((cov > 0.5).astype(np.uint8), cv2.MORPH_OPEN, np.ones((3, 3), np.uint8))
    ys, xs = np.nonzero(m if m.any() else cov > 0.5)
    return xs.min(), ys.min(), xs.max() + 1, ys.max() + 1


def register_fill(img, ref):
    """The scale and offset that lay a fill image's coverage over ref, the traced fill at
    4x: (ax, bx, ay, by), a point (u, v) of the image (pixel corners on integers) going to
    (ax*u + bx, ay*v + by) in ref's pixels. Started from the two inks' bounding boxes, and
    from the image's frame on ref's, and refined by least squares on the coverage
    (Nelder-Mead), first on both blurred, then sharp; the better of the two is kept. Returns the mapping and the root mean square difference left."""
    import cv2
    import numpy as np
    from scipy.optimize import minimize
    ix0, iy0, ix1, iy1 = _ink_box(img)
    fx0, fy0, fx1, fy1 = _ink_box(ref)
    ax, ay = (fx1 - fx0) / (ix1 - ix0), (fy1 - fy0) / (iy1 - iy0)
    # brought to about the 4x scale first, area-averaged, so the warp doesn't alias
    nw, nh = max(1, round(img.shape[1] * ax)), max(1, round(img.shape[0] * ay))
    pre = cv2.resize(img, (nw, nh), interpolation=cv2.INTER_AREA)
    kx, ky = nw / img.shape[1], nh / img.shape[0]

    def warp(p, src):
        sx, sy, tx, ty = p
        # in pixel centres: X_c = s*u_c + (s/2 + t - 1/2)
        m = np.float32([[sx, 0, sx / 2 + tx - 0.5], [0, sy, sy / 2 + ty - 0.5]])
        return cv2.warpAffine(src, m, (ref.shape[1], ref.shape[0]), flags=cv2.INTER_LINEAR, borderValue=0)

    # two starts: the inks' boxes laid on each other, and the image's frame laid on the
    # box (an image drawn over the reference keeps its frame; the trace may hold marks
    # the drawing rightly leaves out, which throw the ink boxes off)
    starts = [np.array([ax / kx, ay / ky, fx0 - ax * ix0, fy0 - ay * iy0]),
              np.array([ref.shape[1] / nw, ref.shape[0] / nh, 0.0, 0.0])]
    best = None
    for p in starts:
        for sigma, step in ((3.0, 4.0), (0.0, 1.0)):
            a = cv2.GaussianBlur(pre, (0, 0), sigma) if sigma else pre
            b = cv2.GaussianBlur(ref, (0, 0), sigma) if sigma else ref
            r = minimize(lambda q: float(((warp(q, a) - b) ** 2).mean()), p, method="Nelder-Mead",
                         options={"maxiter": 400, "xatol": 1e-3, "fatol": 1e-9,
                                  "initial_simplex": [p] + [p + d for d in np.diag([0.02, 0.02, step, step])]})
            p = r.x
        if best is None or r.fun < best[1]:
            best = (p, r.fun)
    p = best[0]
    rms = math.sqrt(float(((warp(p, pre) - ref) ** 2).mean()))
    return (p[0] * kx, p[2], p[1] * ky, p[3]), rms


def drift(new4, target, origin=(0, 0)):
    """How far a 4x fill, averaged to 1x, is from the original's fill coverage (target, 1x):
    soft IoU (sum of the lesser coverage over the sum of the greater), coverage PSNR, and
    the worst letter-sized tile (the ink's height by 0.6 of it, slid along the line), by
    PSNR, with its x range in texture texels."""
    import numpy as np
    n = downscale(new4)

    def score(a, b):
        mse = float(((a - b) ** 2).mean())
        return (99.0 if mse < 1e-10 else 10 * math.log10(1 / mse),
                float(np.minimum(a, b).sum() / max(np.maximum(a, b).sum(), 1e-6)))
    psnr, iou = score(n, target)
    out = {"iou": round(iou, 4), "psnr": round(psnr, 2)}
    rows = np.nonzero((target > 0.5).any(axis=1))[0]
    if len(rows):
        ya, yb = rows.min(), rows.max() + 1
        tw = max(3, round(0.6 * (yb - ya)))
        worst = None
        for x in range(0, max(1, n.shape[1] - tw + 1)):
            a, b = n[ya:yb, x:x + tw], target[ya:yb, x:x + tw]
            if max(a.sum(), b.sum()) < 1:
                continue
            tp, ti = score(a, b)
            if worst is None or tp < worst[1]:
                worst = (x, tp, ti)
        if worst:
            out["worst_tile"] = {"x": [int(origin[0] + worst[0]), int(origin[0] + worst[0] + tw)],
                                 "psnr": round(worst[1], 2), "iou": round(worst[2], 4)}
    return out


def _match_weight(img, target, mapping, reach, ink=None):
    """img's letters with their edge moved along the distance field (thinned or thickened
    evenly, by up to reach image pixels) by the amount that brings them, laid over the
    target under the mapping and averaged to 1x, closest to the target (least squares).
    With ink, the amount that gives them that share of the target's total ink instead
    (0.9: 10% lighter; a crisp edge reads heavier than the original's blurred one at the
    same ink). Returns the new coverage (0 or 1) and the move in image pixels (positive:
    bolder)."""
    import cv2
    import numpy as np
    from scipy.optimize import minimize_scalar
    ax, bx, ay, by = mapping
    b = (img >= 0.5).astype(np.uint8)
    d = (cv2.distanceTransform(1 - b, cv2.DIST_L2, cv2.DIST_MASK_PRECISE)
         - cv2.distanceTransform(b, cv2.DIST_L2, cv2.DIST_MASK_PRECISE)).astype(np.float32)
    m = np.float32([[ax, 0, ax / 2 + bx - 0.5], [0, ay, ay / 2 + by - 0.5]])
    h, w = target.shape
    d4 = cv2.warpAffine(d, m, (w * SCALE, h * SCALE), flags=cv2.INTER_LINEAR,
                        borderMode=cv2.BORDER_CONSTANT, borderValue=1e4)

    def cost(delta):
        cov = np.clip((delta - d4) * ax + 0.5, 0, 1)
        return float(((downscale(cov) - target) ** 2).mean())
    if ink is None:
        delta = minimize_scalar(cost, bounds=(-reach, reach), method="bounded", options={"xatol": 0.02}).x
    else:
        want = ink * float(target.sum())

        def total(delta):
            return float(downscale(np.clip((delta - d4) * ax + 0.5, 0, 1)).sum())
        lo, hi = -reach, reach  # total ink rises with delta: bisect for the wanted share
        for _ in range(40):
            mid = (lo + hi) / 2
            lo, hi = (mid, hi) if total(mid) < want else (lo, mid)
        delta = (lo + hi) / 2
    return (d < delta).astype(np.float32), float(delta)


def _words(img):
    """Column ranges [(u0, u1)] of the words in a fill image: runs of ink split by gaps
    wider than a quarter of the ink's height."""
    import numpy as np
    ink = img >= 0.5
    rows = np.nonzero(ink.any(axis=1))[0]
    if not len(rows):
        return []
    return find_runs(ink.any(axis=0), max(2, int(0.25 * (rows.max() - rows.min() + 1))))


def _place_words(img, ref, mapping, reach):
    """Each word of img (_words) moved on its own, by up to reach 4x pixels, so it best
    covers ref under the mapping: [(u0, u1, dx, dy)] in 4x pixels."""
    import cv2
    import numpy as np
    from scipy.optimize import minimize
    ax, bx, ay, by = mapping
    words = _words(img)
    out = []
    for i, (u0, u1) in enumerate(words):
        part = np.zeros_like(img)
        part[:, u0:u1] = img[:, u0:u1]
        # the ref window: the word's columns and half the gaps to its neighbours
        left = (words[i - 1][1] + u0) / 2 if i else 0
        right = (u1 + words[i + 1][0]) / 2 if i + 1 < len(words) else img.shape[1]
        X0, X1 = int(max(0, ax * left + bx)), int(min(ref.shape[1], ax * right + bx))
        if X1 - X0 < 4:
            out.append((u0, u1, 0.0, 0.0))
            continue
        win = ref[:, X0:X1]

        def cost(q):
            if abs(q[0]) > reach or abs(q[1]) > reach:
                return 1e9
            m = np.float32([[ax, 0, ax / 2 + bx - 0.5 + q[0] - X0], [0, ay, ay / 2 + by - 0.5 + q[1]]])
            w = cv2.warpAffine(part, m, (X1 - X0, ref.shape[0]), flags=cv2.INTER_AREA if ax < 1 else cv2.INTER_LINEAR)
            return float(((w - win) ** 2).mean())
        r = minimize(cost, np.zeros(2), method="Nelder-Mead",
                     options={"initial_simplex": [[0, 0], [1.0, 0], [0, 1.0]], "xatol": 0.05, "fatol": 1e-9})
        out.append((u0, u1, float(r.x[0]), float(r.x[1])))
    return out


def apply_fill_images(specs, fill, target, origin, box, alphamax=1.2, tolerance=0.4, as_drawn=False, log=print,
                      ink=None):
    """Replace the traced fill with clean fill images (--fill-image PNG[@x0,y0,x1,y1]).

    fill is the traced fill's 4x coverage of the region whose top-left texel is origin,
    target the original's fill coverage there at 1x. Each image covers its box (default
    box, the --box), at any scale. It is registered to the traced fill there
    (register_fill: one scale and offset); then, unless as_drawn, its strokes are thinned
    or thickened evenly, by up to half a texel, to the weight that matches the original
    best (an image model tends to draw them bolder: _match_weight), or to the share ink of
    the original's total ink when given, and each word is moved by up to a texel on its own to where the
    original has it (a long line's spacing drifts). Its outlines are fitted with potrace
    at the image's own resolution (so its smooth curves and straight edges stay as
    drawn), and their 4x fill replaces the traced one in that box. Logs the registration
    and the drift of the traced and the new fill from the original (drift)."""
    import numpy as np
    s = SCALE
    fill = fill.copy()
    for spec in specs:
        path, _, b = spec.rpartition("@") if "@" in spec and "," in spec.rpartition("@")[2] else (spec, "", "")
        bx0, by0, bx1, by1 = parse_box(b) or box
        x0, y0, x1, y1 = bx0 - origin[0], by0 - origin[1], bx1 - origin[0], by1 - origin[1]
        ref = fill[y0 * s:y1 * s, x0 * s:x1 * s]
        t = target[y0:y1, x0:x1]
        img = image_coverage(path)
        (ax, bx, ay, by), rms = register_fill(img, ref)
        texel = s / max(ax, ay)  # image pixels per texel
        note = ""
        words = [(0, img.shape[1], 0.0, 0.0)]
        if not as_drawn:
            img, delta = _match_weight(img, t, (ax, bx, ay, by), 0.5 * texel, ink)
            words = _place_words(img, ref, (ax, bx, ay, by), s)
            note = (f"; strokes {'+' if delta >= 0 else ''}{delta / texel:.2f} texels at each edge, words moved "
                    + " ".join(f"{dx / s:+.2f},{dy / s:+.2f}" for _, _, dx, dy in words) + " texels")
        pad = 4
        paths = []
        for q in potrace_paths(np.pad(img, pad), 0.5, max(int(0.5 * texel * texel), 1), alphamax, tolerance):
            u = q[:, 0] - pad
            mid = (u.min() + u.max()) / 2
            dx, dy = next(((wx, wy) for u0, u1, wx, wy in words if u0 - 0.5 <= mid <= u1 + 0.5),
                          min(((abs(mid - (u0 + u1) / 2), (wx, wy)) for u0, u1, wx, wy in words))[1])
            paths.append(np.column_stack([u * ax + bx + dx, (q[:, 1] - pad) * ay + by + dy]) / s)
        new = fill_paths(paths, y1 - y0, x1 - x0)
        before, after = drift(ref, t, (bx0, by0)), drift(new, t, (bx0, by0))
        fill[y0 * s:y1 * s, x0 * s:x1 * s] = new
        log(f"{os.path.basename(path)} -> {bx0},{by0},{bx1},{by1}: {texel:.1f} image px per texel "
            f"(x {s / ax:.2f}, y {s / ay:.2f}), registration rms {rms:.3f}{note}")
        log(f"  drift from the original's fill: traced {json.dumps(before)}")
        log(f"  drift from the original's fill: image  {json.dumps(after)}")
    return fill


def write_fill_reference(prefix, rgba, target, box, up=2, alphamax=1.2, tolerance=0.4, scale=8):
    """For a redraw elsewhere: prefix-fill.png, the fitted fill (fit_paths) over the box as
    black on white at scale x, and prefix-original.png, the original nearest-neighbour at
    scale x on white (or on a dark ground, for light letters)."""
    import numpy as np
    from PIL import Image
    x0, y0, x1, y1 = box
    fill = fill_paths(fit_paths(target[y0:y1, x0:x1], up, alphamax, tolerance), y1 - y0, x1 - x0, s=scale)
    Image.fromarray(((1 - fill) * 255 + 0.5).astype(np.uint8)).save(prefix + "-fill.png")
    part = rgba[y0:y1, x0:x1]
    # on white, or on a dark ground when the letters are light
    ink = part[..., 3] > 0.5
    lum = part[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
    ground = 0.15 if ink.any() and float(lum[ink].mean()) > 0.6 else 1.0
    flat = part[..., :3] * part[..., 3:] + ground * (1 - part[..., 3:])
    Image.fromarray((flat * 255 + 0.5).astype(np.uint8)).resize(((x1 - x0) * scale, (y1 - y0) * scale),
                                                                 Image.NEAREST).save(prefix + "-original.png")
    print(f"wrote {prefix}-fill.png and {prefix}-original.png")


def command_trace(args):
    import numpy as np
    rgba = load_rgba(args.texture)
    kind = resolve_mask(rgba, args.mask)
    cov = mask_of(rgba, kind)
    box = parse_box(args.box)
    full = (0, 0, rgba.shape[1], rgba.shape[0])
    strata = parse_strata(args.strata) if args.strata else None
    # the original's fill: the innermost layer (with alpha) or the mask
    target = np.clip(strata_membership(rgba, strata)[..., 0] * rgba[..., 3], 0, 1) if strata else cov
    if args.fill_reference:
        write_fill_reference(args.fill_reference, rgba, target, box or full, args.fit_scale, args.alphamax,
                             args.tolerance)
    if args.fill_image and strata and not args.grow:
        sys.exit("--fill-image with --strata needs --grow (the outer layers are grown from the fill)")
    if strata:
        if args.grow:
            given = [None if not g.strip() else tuple(float(v) for v in g.split(","))
                     for g in args.grow.split(";")] if args.grow != "fit" else None
            fill = None
            if args.fill_image:
                x0, y0, x1, y1 = box or full
                part = target[y0:y1, x0:x1]
                fill = apply_fill_images(args.fill_image, fit_coverage(part, args.fit_scale, args.alphamax, args.tolerance),
                                         part, (x0, y0), box or full, args.alphamax, args.tolerance,
                                         args.fill_as_drawn, ink=args.fill_ink)
            result = fit_grown_layers(rgba, strata, args.fit_scale, args.alphamax,
                                      args.tolerance, box=box, log=print, given=given, fill=fill)
        else:
            result = fit_strata(rgba, strata, args.fit_scale, args.alphamax,
                                args.tolerance, box=box)
        save_rgba(args.output, result)
        report(args.texture, args.output, kind, box)
        return
    if args.fit:
        new = fit_coverage(cov, args.fit_scale, args.alphamax, args.tolerance, box=box)
    else:
        new = trace_coverage(cov, args.esrgan, box=box)
    if args.fill_image:
        new = apply_fill_images(args.fill_image, new, cov, (0, 0), box or full, args.alphamax, args.tolerance,
                                args.fill_as_drawn, ink=args.fill_ink)
    ground = load_rgba(args.ground) if args.ground else None
    result = transfer_colour(rgba, cov, new, box=box, reach=args.reach, layers=parse_layers(args.layers), ground=ground)
    save_rgba(args.output, result)
    report(args.texture, args.output, kind, box)


# --- typeset -------------------------------------------------------------------------

def recognise_lines(gray, scale=4):
    """macOS text recognition of dark-on-light text: [(text, (x0, y0, x1, y1))] in texels."""
    import numpy as np
    from PIL import Image
    try:
        import Vision
        from Foundation import NSURL
    except ImportError:
        sys.exit("text recognition needs macOS and pyobjc-framework-Vision; or pass --text")
    h, w = gray.shape
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "ocr.png")
        img = Image.fromarray(((1 - gray) * 255).astype(np.uint8)).resize((w * scale, h * scale), Image.LANCZOS)
        img.save(path)
        handler = Vision.VNImageRequestHandler.alloc().initWithURL_options_(NSURL.fileURLWithPath_(path), None)
        request = Vision.VNRecognizeTextRequest.alloc().init()
        request.setRecognitionLevel_(0)
        request.setUsesLanguageCorrection_(True)
        handler.performRequests_error_([request], None)
        lines = []
        for obs in request.results() or []:
            text = obs.topCandidates_(1)[0].string()
            bb = obs.boundingBox()
            x0, y1 = bb.origin.x * w, (1 - bb.origin.y) * h
            x1, y0 = x0 + bb.size.width * w, y1 - bb.size.height * h
            lines.append((str(text), (x0, y0, x1, y1)))
    return lines


def find_runs(profile, gap):
    """Index ranges where profile is set, joined across gaps shorter than gap."""
    runs, start, last = [], None, None
    for i, v in enumerate(profile):
        if v:
            if start is None:
                start = i
            elif i - last > gap:
                runs.append((start, last + 1))
                start = i
            last = i
    if start is not None:
        runs.append((start, last + 1))
    return runs


def segment_lines(cov, box=None, threshold=0.25):
    """The texture's lines of lettering, top to bottom, each split into words:
    [((y0, y1), [(x0, x1), ...])] in texels."""
    import numpy as np
    x0b, y0b, x1b, y1b = box or (0, 0, cov.shape[1], cov.shape[0])
    ink = cov[y0b:y1b, x0b:x1b] > threshold
    lines = []
    for ya, yb in find_runs(ink.any(axis=1), 1):
        row = ink[ya:yb]
        height = yb - ya
        words = [(xa + x0b, xb + x0b) for xa, xb in find_runs(row.any(axis=0), max(2, int(height * 0.3)))]
        lines.append(((ya + y0b, yb + y0b), words))
    # join a line's accents or dots that came out as a line of their own
    merged = []
    for (ya, yb), words in lines:
        if merged and yb - ya < 0.35 * (merged[-1][0][1] - merged[-1][0][0]) and ya - merged[-1][0][1] <= 2:
            (pa, pb), pw = merged[-1]
            merged[-1] = ((pa, yb), pw)
        elif merged and (yb - ya) <= 3 and ya - merged[-1][0][1] <= 2:
            (pa, pb), pw = merged[-1]
            merged[-1] = ((pa, yb), pw)
        else:
            merged.append(((ya, yb), words))
    # and dots above a line (i, j) that sit as a short line just over it
    out = []
    for i, ((ya, yb), words) in enumerate(merged):
        if out and (out[-1][0][1] - out[-1][0][0]) <= 3 and ya - out[-1][0][1] <= 2:
            out[-1] = ((out[-1][0][0], yb), words)
        else:
            out.append(((ya, yb), words))
    return out


class Setter:
    """Sets a string in a font at 4x and averages it to 1x, for fitting to the original.

    Parameters p = (size, x scale, tracking, x, baseline, weight): size, tracking, x and
    baseline in 4x pixels; weight in 4x pixels of growth of every stroke's edge."""

    def __init__(self, path, index=0, over=1):
        self.path, self.index, self.over = path, index, over
        self.fonts, self.glyphs, self.scaled = {}, {}, {}

    def font(self, size):
        from PIL import ImageFont
        f = self.fonts.get(size)
        if f is None:
            f = self.fonts[size] = ImageFont.truetype(self.path, size, index=self.index)
        return f

    def glyph(self, size, ch, weight=0.0):
        """(mask, left offset, top offset from the baseline, advance) at size px, its strokes
        grown by weight px."""
        import numpy as np
        key = (size, ch, weight)
        g = self.glyphs.get(key)
        if g is None:
            f = self.font(size)
            bbox = f.getbbox(ch, anchor="ls")
            adv = f.getlength(ch)
            if bbox[2] > bbox[0] and bbox[3] > bbox[1]:
                m = f.getmask(ch, mode="L", anchor="ls")
                arr = np.asarray(m, np.float32).reshape(m.size[1], m.size[0]) / 255
                left, top = bbox[0], bbox[1]
                if weight:
                    pad = int(math.ceil(abs(weight))) + 1
                    arr = np.pad(arr, pad)
                    arr = np.clip(0.5 - signed_distance(arr) + weight, 0, 1)
                    left, top = left - pad, top - pad
            else:
                arr, left, top = np.zeros((1, 1), np.float32), 0, 0
            g = self.glyphs[key] = (arr, left, top, adv)
        return g

    def place(self, text, p, offsets=None):
        """Each glyph's scaled image and its top-left on the oversampled 4x canvas (float)."""
        import cv2
        size, sx, track, x, base, weight = p
        o = self.over
        ref = max(4, int(round(size * o)))
        k = size * o / ref
        w = round(weight * o / k * 4) / 4
        placed, pen = [], 0.0
        for i, ch in enumerate(text):
            arr, left, top, adv = self.glyph(ref, ch, w)
            dx, dy = offsets[i] if offsets is not None else (0, 0)
            if arr.size > 1:
                gw = max(1, int(round(arr.shape[1] * k * sx)))
                gh = max(1, int(round(arr.shape[0] * k)))
                key = (ref, ch, w, gw, gh)
                g = self.scaled.get(key)
                if g is None:
                    g = self.scaled[key] = cv2.resize(arr, (gw, gh), interpolation=cv2.INTER_AREA if k * sx < 1 else cv2.INTER_LINEAR)
                placed.append((g, (x + dx) * o + (pen + left * k) * sx, (base + dy) * o + top * k))
            else:
                placed.append(None)
            pen += adv * k + track * o / sx
        return placed

    @staticmethod
    def stamp(canvas, g, gx, gy):
        import cv2
        import numpy as np
        ix, iy = int(math.floor(gx)), int(math.floor(gy))
        gh, gw = g.shape
        m = np.float32([[1, 0, gx - ix], [0, 1, gy - iy]])
        g = cv2.warpAffine(g, m, (gw + 1, gh + 1), flags=cv2.INTER_LINEAR)
        h, w = canvas.shape
        ya, yb, xa, xb = max(iy, 0), min(iy + gh + 1, h), max(ix, 0), min(ix + gw + 1, w)
        if ya < yb and xa < xb:
            np.maximum(canvas[ya:yb, xa:xb], g[ya - iy:yb - iy, xa - ix:xb - ix], out=canvas[ya:yb, xa:xb])

    def render(self, text, p, shape, offsets=None):
        """The set text on a 4x canvas of shape (h, w)."""
        import numpy as np
        o = self.over
        canvas = np.zeros((shape[0] * o, shape[1] * o), np.float32)
        for item in self.place(text, p, offsets):
            if item is not None:
                self.stamp(canvas, *item)
        return downscale(canvas, o) if o > 1 else canvas


def initial_params(setter, text, target):
    import numpy as np
    s = SCALE
    ys, xs = np.nonzero(target > 0.3)
    if len(xs) == 0:
        return None
    ink_w, ink_h = (xs.max() - xs.min() + 1) * s, (ys.max() - ys.min() + 1) * s
    bb = setter.font(100).getbbox(text, anchor="ls")
    ref_w, ref_h = max(bb[2] - bb[0], 1), max(bb[3] - bb[1], 1)
    size = 100 * ink_h / ref_h
    sx = ink_w / (ref_w * size / 100)
    return np.array([size, sx, 0.0, xs.min() * s - bb[0] * size / 100 * sx, ys.min() * s - bb[1] * size / 100, 0.0])


def fit_word(setter, text, target, iters=300, weights=True, p0=None):
    """Fit (size, x scale, tracking, x, baseline, weight) so the 1x average of the set text
    matches target, a coverage crop. Returns the parameters (4x pixels, relative to the
    crop) and the mean squared error."""
    import numpy as np
    from scipy.optimize import minimize
    shape = (target.shape[0] * SCALE, target.shape[1] * SCALE)
    p0 = initial_params(setter, text, target) if p0 is None else p0
    if p0 is None:
        return None, 1e9

    def cost(p):
        if p[0] < 3 or not 0.4 < p[1] < 2.5 or not -3 <= p[5] <= 8:
            return 1e9
        return float(((downscale(setter.render(text, p, shape)) - target) ** 2).mean())

    def nm(p, free, n):
        def c(q):
            full = p.copy()
            full[free] = q
            return cost(full)
        steps = np.array([p[0] * 0.06, 0.06, 2.0, 3.0, 3.0, 0.5])[free]
        q0 = p[free]
        r = minimize(c, q0, method="Nelder-Mead", options={
            "maxiter": n, "xatol": 0.02, "fatol": 1e-8,
            "initial_simplex": [q0] + [q0 + d for d in np.diag(steps)]})
        full = p.copy()
        full[free] = r.x
        return full, r.fun

    p, e = nm(p0, [0, 1, 2, 3, 4], iters)
    if weights:
        best = (e, 0.0)
        for w in np.arange(-2.0, 6.01, 0.5):
            q = p.copy()
            q[5] = w
            best = min(best, (cost(q), w))
        p[5] = best[1]
        p, e = nm(p, [0, 1, 2, 3, 4, 5], iters // 2)
    return p, e


def refine_glyphs(setter, text, p, target, reach=3, passes=2):
    """Move each glyph by up to reach 4x pixels across (and one up or down) to follow the
    original's own spacing; returns the offsets and the mean squared error."""
    import numpy as np
    s, o = SCALE, setter.over
    shape = (target.shape[0] * s * o, target.shape[1] * s * o)
    offsets = [(0.0, 0.0)] * len(text)
    placed = setter.place(text, p)

    def ink(item):
        g, gx, _ = item
        cols = np.nonzero(g.max(axis=0) > 0.5)[0]
        return (gx + cols[0], gx + cols[-1]) if len(cols) else None

    # a glyph may not close the gap to its neighbours' ink below three quarters of what
    # the fitted line gives: the fit would otherwise slide a thin letter (the i of 'will')
    # onto the next, and two read as one
    seq = [i for i, item in enumerate(placed) if item is not None and ink(item)]
    min_gap = {}
    for a, b in zip(seq, seq[1:]):
        min_gap[(a, b)] = 0.75 * (ink(placed[b])[0] - ink(placed[a])[1])
    for _ in range(passes):
        for i, item in enumerate(placed):
            if item is None:
                continue
            others = np.zeros(shape, np.float32)
            for j, other in enumerate(placed):
                if j != i and other is not None:
                    setter.stamp(others, *other)
            g, gx, gy = item
            # the window this glyph can reach, in whole texels
            xa = max(int((gx - reach * o) // (s * o)) * s * o, 0)
            xb = min(int(math.ceil((gx + g.shape[1] + reach * o + 2) / (s * o))) * s * o, shape[1])
            if xb <= xa:
                continue
            tgt = target[:, xa // (s * o):xb // (s * o)]
            best = None
            k = seq.index(i) if i in seq else None
            left = placed[seq[k - 1]] if k else None
            right = placed[seq[k + 1]] if k is not None and k + 1 < len(seq) else None
            here = ink(item)
            for dx in range(-reach, reach + 1):
                if here and left is not None and here[0] + dx * o - ink(left)[1] < min_gap[(seq[k - 1], i)]:
                    continue
                if here and right is not None and ink(right)[0] - (here[1] + dx * o) < min_gap[(i, seq[k + 1])]:
                    continue
                for dy in (-1, 0, 1):
                    win = others[:, xa:xb].copy()
                    setter.stamp(win, g, gx + dx * o - xa, gy + dy * o)
                    e = float(((downscale(win, s * o) - tgt) ** 2).sum())
                    if best is None or e < best[0] - 1e-9:
                        best = (e, dx, dy)
            if best and (best[1] or best[2]):
                placed[i] = (g, gx + best[1] * o, gy + best[2] * o)
                offsets[i] = (offsets[i][0] + best[1], offsets[i][1] + best[2])
    canvas = np.zeros(shape, np.float32)
    for item in placed:
        if item is not None:
            setter.stamp(canvas, *item)
    return offsets, float(((downscale(canvas, s * o) - target) ** 2).mean())


def parse_font(spec):
    path, _, index = spec.partition("#")
    return path, int(index or 0)


def command_typeset(args):
    import numpy as np
    rgba = load_rgba(args.texture)
    kind = resolve_mask(rgba, args.mask)
    cov = mask_of(rgba, kind)
    box = parse_box(args.box)
    lines = segment_lines(cov, box)
    texts = None
    if args.text:
        with open(args.text) as f:
            texts = [l.rstrip("\n") for l in f if l.strip()]
    else:
        found = recognise_lines(cov)
        texts = []
        for (ya, yb), words in lines:
            mid = (ya + yb) / 2
            cand = [t for t, bb in found if bb[1] - 2 <= mid <= bb[3] + 2
                    and bb[2] >= words[0][0] - 2 and bb[0] <= words[-1][1] + 2]
            texts.append(" ".join(c for c in cand))
        with open(args.output + ".txt", "w") as f:
            f.write("\n".join(texts) + "\n")
    if len(texts) != len(lines):
        sys.exit(f"{len(lines)} lines of lettering but {len(texts)} lines of text")
    s = SCALE
    jobs = []
    for ((ya, yb), words), text in zip(lines, texts):
        pieces = text.split()
        groups = [(words[0][0], words[-1][1], text)]
        if args.per_word and len(words) > 1 and len(pieces) == len(words):
            groups = [(xa, xb, t) for (xa, xb), t in zip(words, pieces)]
        for xa, xb, t in groups:
            pad = 3
            cy0, cy1 = max(ya - pad, 0), min(yb + pad, cov.shape[0])
            cx0, cx1 = max(xa - pad, 0), min(xb + pad, cov.shape[1])
            jobs.append((t, (cx0, cy0, cx1, cy1)))
    fonts = [parse_font(f) for f in args.font]
    if len(fonts) > args.top:
        # rank the fonts on the longest piece of text, then fit the best few everywhere
        t, (cx0, cy0, cx1, cy1) = max(jobs, key=lambda j: len(j[0]))
        target = cov[cy0:cy1, cx0:cx1]
        ranked = []
        for path, index in fonts:
            _, e = fit_word(Setter(path, index), t, target, iters=150)
            ranked.append((e, path, index))
            print(f"  {os.path.basename(path)}#{index}: rmse {math.sqrt(e):.4f} on the longest line")
        ranked.sort()
        fonts = [(p, i) for _, p, i in ranked[:args.top]]
    results = []
    for path, index in fonts:
        setter = Setter(path, index)
        new = np.zeros((cov.shape[0] * s, cov.shape[1] * s), np.float32)
        total, log = 0.0, []
        for t, (cx0, cy0, cx1, cy1) in jobs:
            target = cov[cy0:cy1, cx0:cx1]
            p, e = fit_word(setter, t, target)
            if p is None:
                continue
            offsets, e2 = refine_glyphs(setter, t, p, target) if args.refine else ([(0, 0)] * len(t), e)
            fine = Setter(path, index, over=2)
            r = fine.render(t, p, ((cy1 - cy0) * s, (cx1 - cx0) * s), offsets)
            new[cy0 * s:cy1 * s, cx0 * s:cx1 * s] = np.maximum(new[cy0 * s:cy1 * s, cx0 * s:cx1 * s], r)
            total += e2 * target.size
            log.append({"characters": len(t), "box": [cx0, cy0, cx1, cy1], "size_texels": round(p[0] / s, 2),
                        "x_scale": round(p[1], 3), "tracking_texels": round(p[2] / s, 3),
                        "weight_texels": round(p[5] / s, 3), "fit_rmse": round(math.sqrt(e), 4),
                        "after_glyph_moves": round(math.sqrt(e2), 4),
                        "glyph_moves_texels": [round(o[0] / s, 2) for o in offsets]})
        results.append((total, path, index, new, log))
        print(f"{os.path.basename(path)}#{index}: error {total:.2f}")
    results.sort(key=lambda r: r[0])
    total, path, index, new, log = results[0]
    if box is not None:
        keep = np.clip(upscale(cov), 0, 1)
        x0, y0, x1, y1 = [v * s for v in box]
        keep[y0:y1, x0:x1] = new[y0:y1, x0:x1]
        new = keep
    result = transfer_colour(rgba, cov, new, box=box, reach=args.reach, layers=parse_layers(args.layers))
    save_rgba(args.output, result)
    with open(args.output + ".json", "w") as f:
        json.dump({"font": path, "index": index, "mask": kind,
                   "ranking": [{"font": os.path.basename(r[1]), "index": r[2], "error": round(r[0], 3)} for r in results],
                   "lines": log}, f, indent=1)
    print(f"chose {os.path.basename(path)}#{index}")
    report(args.texture, args.output, kind, box)


# --- compare -------------------------------------------------------------------------

def scores(texture, redraw, kind, box=None):
    """PSNR (dB) and SSIM of the redraw's 1x average against the original: on coverage
    under the mask rule, and on the premultiplied colour."""
    import numpy as np
    from skimage.metrics import structural_similarity
    a = load_rgba(texture)
    b = load_rgba(redraw)
    if b.shape[0] != a.shape[0] * SCALE:
        import cv2
        b = cv2.resize(b, (a.shape[1] * SCALE, a.shape[0] * SCALE), interpolation=cv2.INTER_AREA)
    b1 = downscale(b)
    ca, cb = mask_of(a, kind), mask_of(b1, kind)
    if kind != "alpha":
        cb = mask_of(b1, kind) if kind.startswith(("bright", "dark:")) else None
        if cb is None:
            # the same luminance scale as the original's, so the two compare
            lum = lambda x: x[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
            la, lb = lum(a), lum(b1)
            lo, hi = np.percentile(la, 0.5), np.percentile(la, 99.5)
            ca = np.clip((la - lo) / max(hi - lo, 1e-6), 0, 1)
            cb = np.clip((lb - lo) / max(hi - lo, 1e-6), 0, 1)
    if box is not None:
        x0, y0, x1, y1 = box
        ca, cb, a, b1 = ca[y0:y1, x0:x1], cb[y0:y1, x0:x1], a[y0:y1, x0:x1], b1[y0:y1, x0:x1]
    pa, pb = a[..., :3] * a[..., 3:], b1[..., :3] * b1[..., 3:]

    def psnr(x, y):
        m = float(((x - y) ** 2).mean())
        return 99.0 if m < 1e-10 else 10 * math.log10(1 / m)
    return {"coverage_psnr": round(psnr(ca, cb), 2),
            # SSIM's window is 7 texels; a narrower box (a sliver redrawn on its own) takes the largest odd one that fits
            "coverage_ssim": round(float(structural_similarity(ca, cb, data_range=1.0, win_size=max(3, min(7, (min(ca.shape) - 1) | 1)))), 4)
            if min(ca.shape) >= 3 else None,
            "colour_psnr": round(psnr(np.concatenate([pa, a[..., 3:]], 2), np.concatenate([pb, b1[..., 3:]], 2)), 2)}


def report(texture, redraw, kind, box):
    print(json.dumps(scores(texture, redraw, kind, box)))


def command_compare(args):
    """original nearest 4x | current (pack image or the original as the game magnifies it,
    bilinear) | each redraw; and below, the same at 100% for a crop."""
    import cv2
    import numpy as np
    from PIL import Image, ImageDraw
    rgba = load_rgba(args.texture)
    kind = resolve_mask(rgba, args.mask)
    h, w = rgba.shape[:2]
    s = SCALE
    box = parse_box(args.box) or (0, 0, w, h)
    x0, y0, x1, y1 = box
    bg = tuple(int(args.background[i:i + 2], 16) / 255 for i in (0, 2, 4))
    cols = [("original, nearest 4x", cv2.resize(rgba, (w * s, h * s), interpolation=cv2.INTER_NEAREST))]
    if args.current:
        cur = load_rgba(args.current)
        cols.append(("current pack", cv2.resize(cur, (w * s, h * s), interpolation=cv2.INTER_AREA)))
    else:
        cols.append(("in game now (bilinear)", np.clip(cv2.resize(rgba, (w * s, h * s), interpolation=cv2.INTER_LINEAR), 0, 1)))
    metrics = {}
    for spec in args.redraw:
        name, path = spec.split("=", 1)
        img = load_rgba(path)
        cols.append((name, cv2.resize(img, (w * s, h * s), interpolation=cv2.INTER_AREA) if img.shape[0] != h * s else img))
        metrics[name] = scores(args.texture, path, kind, parse_box(args.box))

    def flat(img):
        return img[..., :3] * img[..., 3:] + np.array(bg, np.float32) * (1 - img[..., 3:])

    crops = [flat(c[y0 * s:y1 * s, x0 * s:x1 * s]) for _, c in cols]
    zoom = parse_box(args.zoom)
    font = _label_font(18)
    cw, ch = crops[0].shape[1], crops[0].shape[0]
    limit = args.width // len(cols)
    f = min(1.0, limit / cw)
    tw, th = int(cw * f), int(ch * f)
    zh = 0
    if zoom:
        zx0, zy0, zx1, zy1 = [v * s for v in zoom]
        zw, zh = zx1 - zx0, zy1 - zy0
    sheet = Image.new("RGB", (max(tw, zoom and zw or 0) * len(cols) + 10 * len(cols), 30 + th + (zh + 40 if zoom else 0) + 30), (20, 20, 20))
    d = ImageDraw.Draw(sheet)
    colw = max(tw, zoom and zw or 0) + 10
    for i, ((name, img), crop) in enumerate(zip(cols, crops)):
        tile = Image.fromarray((crop * 255).astype(np.uint8)).resize((tw, th), Image.LANCZOS)
        sheet.paste(tile, (i * colw, 30))
        label = name + (f"  cov PSNR {metrics[name]['coverage_psnr']} dB, SSIM {metrics[name]['coverage_ssim']}" if name in metrics else "")
        d.text((i * colw + 4, 6), label, fill=(255, 230, 120), font=font)
        if zoom:
            z = flat(img[zy0:zy1, zx0:zx1])
            sheet.paste(Image.fromarray((z * 255).astype(np.uint8)), (i * colw, 30 + th + 30))
            d.text((i * colw + 4, 30 + th + 8), "100% crop (4x texels)", fill=(180, 180, 180), font=font)
    sheet.save(args.output)
    with open(os.path.splitext(args.output)[0] + ".json", "w") as fjson:
        json.dump(metrics, fjson, indent=1)
    print(json.dumps(metrics))


# --- batch: a pack's worth of redraws from one recipe file -----------------------------

def _spill(original, redraw, rects, kind, redrawn=None):
    """Where the redraw's ink crosses the edge of a sprite's rectangle (a UV rectangle the
    game draws from) further than the original's does: ink in the texel row or column just
    outside an edge, next to ink just inside it, that the original doesn't have. Where it
    lands in another sprite's rectangle it shows at that sprite's edge ("bleed"); elsewhere
    the edge cuts it off in game, a flat-topped outline ("cut"). Returns [(rect, edge,
    "bleed" or "cut", ink in texels)]: bleeds above a quarter texel, cuts above one. redrawn
    (texels, bool) limits it to what the redraw changed."""
    import numpy as np
    a = mask_of(original, kind)
    b = mask_of(downscale(redraw), kind) if kind != "alpha" else downscale(redraw)[..., 3]
    h, w = a.shape
    box = [(max(0, round(r[0])), max(0, round(r[1])), min(w, round(r[2])), min(h, round(r[3]))) for r in rects]
    out = []
    for r, (x0, y0, x1, y1) in zip(rects, box):
        if x1 - x0 < 2 or y1 - y0 < 2:
            continue
        # the other sprites: rectangles that neither hold this one nor lie inside it
        inany = np.zeros((h, w), bool)
        for X0, Y0, X1, Y1 in box:
            if not ((X0 <= x0 and Y0 <= y0 and X1 >= x1 and Y1 >= y1) or (X0 >= x0 and Y0 >= y0 and X1 <= x1 and Y1 <= y1)):
                inany[Y0:Y1, X0:X1] = True
        mine = np.zeros((h, w), bool)
        mine[y0:y1, x0:x1] = True
        for edge, inside, outside in (("top", np.s_[y0, x0:x1], np.s_[y0 - 1, x0:x1]),
                                      ("bottom", np.s_[y1 - 1, x0:x1], np.s_[y1 % h, x0:x1]),
                                      ("left", np.s_[y0:y1, x0], np.s_[y0:y1, x0 - 1]),
                                      ("right", np.s_[y0:y1, x1 - 1], np.s_[y0:y1, x1 % w])):
            # an edge on the texture's border is clamped or wraps: nothing beyond it
            if (edge == "top" and y0 == 0) or (edge == "bottom" and y1 == h) or \
               (edge == "left" and x0 == 0) or (edge == "right" and x1 == w):
                continue
            added = np.clip(b[outside] - a[outside], 0, None) * (b[inside] > 0.25)
            if redrawn is not None:
                added = added * redrawn[outside]
            other = inany[outside] & ~mine[outside]
            bleed, cut = float((added * other).sum()), float((added * ~other).sum())
            if bleed > 0.25:
                out.append((list(r), edge, "bleed", round(bleed, 2)))
            if cut > 1.0:
                out.append((list(r), edge, "cut", round(cut, 2)))
    return out


def _keep_to_cells(region, cov, box, rects):
    """A redrawn region of an atlas with each sprite's ink kept to its own rectangle: a 4x
    pixel inside one rectangle (a cell) whose nearest letter in the original (coverage
    above half, in cov at 1x) lies in another cell is cleared, so an outline grown or a
    stroke drawn past a cell's edge doesn't show at the edge of the next sprite."""
    import numpy as np
    from scipy import ndimage
    s = SCALE
    x0, y0, x1, y1 = box
    h, w = region.shape[:2]
    ink = np.repeat(np.repeat(cov[y0:y1, x0:x1] > 0.5, s, 0), s, 1)
    if not ink.any():
        return region
    # the cell each 4x pixel lies in (-1: none), by its centre in texels
    yy, xx = np.mgrid[0:h, 0:w]
    tx, ty = x0 + (xx + 0.5) / s, y0 + (yy + 0.5) / s
    cell = np.full((h, w), -1, np.int32)
    # the smallest rectangle wins where they overlap (a panel holding smaller sprites)
    for i, r in sorted(enumerate(rects), key=lambda ir: (ir[1][2] - ir[1][0]) * (ir[1][3] - ir[1][1])):
        cell[(tx >= r[0]) & (tx < r[2]) & (ty >= r[1]) & (ty < r[3]) & (cell < 0)] = i
    _, (iy, ix) = ndimage.distance_transform_edt(~ink, return_indices=True)
    owner = cell[iy, ix]
    clear = (cell >= 0) & (owner != cell)
    out = region.copy()
    out[clear, 3] = 0
    return out


def run_part(texture, part, root, margin=24, ground=None):
    """One trace of a batch recipe's part, run on the texture cropped to the part's box and
    margin texels around it (the reach of a halo and of the colour sampling), so a label
    on a large atlas doesn't redraw the whole atlas: (the crop's 4x RGBA, the crop's
    top-left texel, the trace's log). Fill images' boxes are moved into the crop; ground
    (the texture's 4x ground, ruled_lines) is cropped with it."""
    from PIL import Image
    x0, y0, x1, y1 = part["box"]
    with Image.open(texture) as im:
        w, h = im.size
        cx0, cy0, cx1, cy1 = max(0, x0 - margin), max(0, y0 - margin), min(w, x1 + margin), min(h, y1 + margin)
        crop = im.convert("RGBA").crop((cx0, cy0, cx1, cy1))
    move = lambda b: ",".join(str(v - (cx0, cy0)[i % 2]) for i, v in enumerate(b))
    with tempfile.TemporaryDirectory() as tmp:
        src, out = os.path.join(tmp, "crop.png"), os.path.join(tmp, "part.png")
        crop.save(src)
        cmd = [sys.executable, os.path.abspath(__file__), "trace", src, "-o", out, "--box", move(part["box"])] + list(part.get("args", []))
        if ground is not None:
            gpath = os.path.join(tmp, "ground.png")
            save_rgba(gpath, ground[cy0 * SCALE:cy1 * SCALE, cx0 * SCALE:cx1 * SCALE])
            cmd += ["--ground", gpath]
        for img in part.get("fill_images", []):
            path, _, at = img.partition("@")
            cmd += ["--fill-image", os.path.join(root, path) + (f"@{move(parse_box(at))}" if at else "")]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError(f"trace failed for {texture} {part['box']}:\n{r.stdout}\n{r.stderr}")
        return load_rgba(out), (cx0, cy0), r.stdout


def _parse_trace_log(text):
    """The drift lines and the final scores of a trace's output, for the record."""
    images, scores_ = [], None
    for line in text.splitlines():
        if " -> " in line and "image px per texel" in line:
            images.append({"line": line.strip()})
        elif "drift from the original's fill:" in line and images:
            which, _, js = line.partition(":")[2].strip().partition(" ")
            images[-1][which] = json.loads(js.strip())
        elif line.startswith("{"):
            scores_ = json.loads(line)
    return images, scores_


def redraw_texture(entry, root, originals, pack, outdir):
    """One texture of a batch recipe: each part traced over its box and laid into the base
    (the pack's image for this texture, or the original's bilinear or bicubic upscale), moved by its
    shift if it has one. Returns the record of what was done."""
    import numpy as np
    s = SCALE
    lookup = entry["lookup"]
    texture = os.path.join(originals, lookup)
    rgba = load_rgba(texture)
    h, w = rgba.shape[:2]
    base = None
    if entry.get("base") == "pack":
        cur = load_rgba(os.path.join(pack, lookup))
        if cur.shape[:2] != (h * s, w * s):
            import cv2
            cur = cv2.resize(cur, (w * s, h * s), interpolation=cv2.INTER_AREA if cur.shape[0] > h * s else cv2.INTER_CUBIC)
        base = cur
    elif entry.get("base") == "bilinear":
        # what the game showed before the pack had this texture: the original filtered
        # bilinearly. A sprite whose rectangle reaches into a transparent gap and is drawn
        # stretched (the field menu's panels, 10x) fades over that texel as it did at 1x;
        # a bicubic base steps there half a texel later and leaves a hole in the corner.
        import cv2
        base = cv2.resize(rgba, (w * s, h * s), interpolation=cv2.INTER_LINEAR)
    else:
        base = np.clip(upscale(rgba), 0, 1)
    record = {"parts": []}
    ground = None
    if entry.get("ruled_lines"):
        # the ruled lines straight and the old letters gone from the ground (ruled_lines.py);
        # it is the base too, so a line runs on unchanged past its part's box
        import ruled_lines
        if entry.get("base") != "bilinear":
            raise ValueError("ruled_lines needs the bilinear base")
        log = []
        ground, lines = ruled_lines.ground(rgba, entry["ruled_lines"], entry.get("mask", "auto"),
                                           [p["box"] for p in entry["parts"]], log=log.append)
        base = ground.copy()
        record["ruled_lines"] = log
    for part in entry["parts"]:
        x0, y0, x1, y1 = part["box"]
        if part.get("pixels"):
            # square pixel art (a 1-texel '#'): its texels as they are, nearest, since
            # tracing rounds the corners a rectilinear sprite is drawn with
            region = np.repeat(np.repeat(rgba[y0:y1, x0:x1], s, 0), s, 1)
            log = ""
        else:
            img, (cx, cy), log = run_part(texture, part, root, ground=ground)
            region = img[(y0 - cy) * s:(y1 - cy) * s, (x0 - cx) * s:(x1 - cx) * s]
        if part.get("cells"):
            # the sprites' rectangles inside this part, whole texels
            cells = [r for r in entry.get("rects", []) if r[0] < x1 and r[2] > x0 and r[1] < y1 and r[3] > y0
                     and (r[2] - r[0]) * (r[3] - r[1]) >= 16]
            region = _keep_to_cells(region, mask_of(rgba, resolve_mask(rgba, entry.get("mask", "auto"))),
                                    part["box"], cells)
        if part.get("shift"):
            dx, dy = part["shift"]
            region = shifted(region, dx * s, dy * s)
        base[y0 * s:y1 * s, x0 * s:x1 * s] = region
        images, sc = _parse_trace_log(log)
        # the worst tiles' x ranges are in the crop's texels: back to the texture's
        for im in images:
            for k in ("traced", "image"):
                if "worst_tile" in im.get(k, {}):
                    im[k]["worst_tile"]["x"] = [v + cx for v in im[k]["worst_tile"]["x"]]
        record["parts"].append({"box": part["box"], "fill_images": images, "scores": sc})
    out = os.path.join(outdir, lookup)
    save_rgba(out, base)
    kind = resolve_mask(rgba, entry.get("mask", "auto"))
    record["scores"] = scores(texture, out, kind)
    # the sprites the parts redrew (the rest is the base, as it was)
    rects = [r for r in entry.get("rects", []) if any(r[0] < p["box"][2] and r[2] > p["box"][0] and r[1] < p["box"][3]
                                                       and r[3] > p["box"][1] for p in entry["parts"])]
    if rects:
        redrawn = np.zeros((h, w), bool)
        for p in entry["parts"]:
            redrawn[p["box"][1]:p["box"][3], p["box"][0]:p["box"][2]] = True
        record["spill"] = _spill(rgba, base, rects, kind, redrawn)
    return record


def command_batch(args):
    """Redraw every texture a recipe file lists (see docs/texture-packs.md, "A whole pack's
    lettering"), writing each 4x image under its lookup name to -o, and the record of each
    (scores, each fill image's registration and drift, ink spilled at sprite edges) back
    into the recipe file under "result" unless --no-record."""
    from concurrent.futures import ThreadPoolExecutor
    with open(args.recipes) as f:
        spec = json.load(f)
    root = os.path.dirname(os.path.abspath(args.recipes))
    originals = os.path.join(root, spec.get("originals", "orig"))
    pack = spec.get("pack")
    os.makedirs(args.output, exist_ok=True)
    todo = [e for e in spec["textures"] if e.get("parts") and (not args.only or any(o in e["lookup"] or o == e.get("name") for o in args.only))]

    def one(e):
        try:
            rec = redraw_texture(e, root, originals, pack, args.output)
        except Exception as ex:  # report and go on with the others
            return e, {"error": str(ex)}
        return e, rec
    with ThreadPoolExecutor(max_workers=args.jobs) as ex:
        for e, rec in ex.map(one, todo):
            e["result"] = rec
            if "error" in rec:
                print(f"{e['lookup']}: FAILED {rec['error']}")
                continue
            worst = min((im["image"]["psnr"] for p in rec["parts"] for im in p["fill_images"] if "image" in im), default=None)
            print(f"{e.get('name', '')} {e['lookup']}: {json.dumps(rec['scores'])}"
                  + (f", worst drawn line {worst} dB" if worst is not None else "")
                  + (f", spill {rec['spill']}" if rec.get("spill") else ""))
    if not args.no_record:
        with open(args.recipes + ".tmp", "w") as f:
            json.dump(spec, f, indent=1)
        os.replace(args.recipes + ".tmp", args.recipes)


def command_pack(args):
    """A pack with a batch's redraws in it: -o becomes a copy of --base made of hard links
    (no space, and the base is never written: a redraw goes in as a new file, renamed over
    the link), each redraw under its lookup name, and manifest.json listing what was added
    or replaced, from which recipe. compress.py build then converts only the redraws into
    a hard-linked copy of the base's compressed pack (an unchanged link keeps its mtime)."""
    with open(args.recipes) as f:
        spec = json.load(f)
    base, out = os.path.abspath(args.base), os.path.abspath(args.output)
    if os.path.exists(out) and os.listdir(out) and not os.path.exists(os.path.join(out, "manifest.json")):
        sys.exit(f"{out} exists and was not made by this command")
    linked = 0
    for dirpath, dirnames, filenames in os.walk(base):
        rel = os.path.relpath(dirpath, base)
        os.makedirs(os.path.join(out, rel), exist_ok=True)
        for name in filenames:
            dst = os.path.join(out, rel, name)
            if not os.path.exists(dst):
                os.link(os.path.join(dirpath, name), dst)
                linked += 1
    entries = []
    for e in spec["textures"]:
        src = os.path.join(args.redraws, e["lookup"])
        if not e.get("parts") or not os.path.exists(src):
            continue
        # the base's file, wherever in its tree it is; else the top level
        dst = next((os.path.join(out, os.path.relpath(d, base), e["lookup"]) for d, _, fs in os.walk(base)
                    if e["lookup"] in fs), os.path.join(out, e["lookup"]))
        replaced = os.path.exists(os.path.join(base, os.path.relpath(dst, out)))
        tmp = dst + ".tmp"
        shutil.copyfile(src, tmp)
        os.replace(tmp, dst)
        entries.append({"name": e.get("name"), "lookup": e["lookup"], "path": os.path.relpath(dst, out),
                        "replaces_base": replaced, "route": e.get("route")})
    manifest = {"base": base, "recipes": os.path.abspath(args.recipes), "redraws": os.path.abspath(args.redraws),
                "files": entries}
    with open(os.path.join(out, "manifest.json.tmp"), "w") as f:
        json.dump(manifest, f, indent=1)
    os.replace(os.path.join(out, "manifest.json.tmp"), os.path.join(out, "manifest.json"))
    print(f"{linked} files linked from the base; {len(entries)} redraws "
          f"({sum(x['replaces_base'] for x in entries)} replacing the base's)")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("survey", help="gather dumps, leave out 3D models, note where each is drawn")
    p.add_argument("--run", action="append", required=True, help="NAME=DIR (DIR/texture_dumps, DIR/trace2d.tsv)")
    p.add_argument("--index", help="pack.py index output (model file of each texture)")
    p.add_argument("--exclude", action="append", default=None, help="model file prefixes to leave out")
    p.add_argument("--pack", help="a pack folder: note which textures it replaces")
    p.add_argument("-o", "--output", required=True)
    p.set_defaults(func=command_survey)
    p = sub.add_parser("sheet", help="contact sheets of a survey")
    p.add_argument("--survey", required=True)
    p.add_argument("-o", "--output", required=True)
    p.add_argument("--only-2d", action="store_true", help="only textures drawn in 2D")
    p.add_argument("--not-2d", action="store_true", help="only textures never drawn in 2D")
    p.add_argument("--tile", type=int, default=256)
    p.add_argument("--cols", type=int, default=6)
    p.add_argument("--rows", type=int, default=5)
    p.set_defaults(func=command_sheet)
    for name, func, helptext in (("typeset", command_typeset, "set the lettering again in a font, fitted to the original"),
                                 ("trace", command_trace, "upscale the original's own letter shapes with a crisp edge")):
        p = sub.add_parser(name, help=helptext)
        p.add_argument("texture", help="a texture dump or original-size PNG")
        p.add_argument("-o", "--output", required=True, help="the 4x PNG to write")
        p.add_argument("--mask", default="auto", help="how to read the lettering's coverage: auto, alpha, dark, light, bright or bright:T (see mask_of)")
        p.add_argument("--box", help="x0,y0,x1,y1 in texels: redraw only this region (an atlas)")
        p.add_argument("--reach", type=float, default=12.0, help="texels from the letters that outline, glow or shadow may reach")
        p.add_argument("--layers", help="outlines and shadow as crisp rings: 'R;R2;R2@DX,DY' in texels (see parse_layers); "
                                        "default: whatever lies around the letters is carried over soft, as a glow")
        if name == "typeset":
            p.add_argument("--font", action="append", required=True,
                           help="font file (path#index for a collection); several: the best fit wins")
            p.add_argument("--text", help="the lines' text, one per line (default: text recognition)")
            p.add_argument("--per-word", action="store_true", help="fit each word on its own (atlases of separate words)")
            p.add_argument("--top", type=int, default=3, help="fonts fitted in full after ranking on one line")
            p.add_argument("--no-refine", dest="refine", action="store_false", help="don't move glyphs one by one")
        else:
            p.add_argument("--esrgan", help="realesrgan-ncnn-vulkan binary (default: bicubic)")
            p.add_argument("--fit", action="store_true",
                           help="fit smooth outlines to the letters (potrace) instead of sharpening the upscale")
            p.add_argument("--fit-scale", type=int, default=2,
                           help="--fit: bitmap scale the outlines are fitted at: 2, or 3 for small words whose "
                                "counters close up at 2x (the battle commands)")
            p.add_argument("--strata", help="layered lettering redrawn layer by layer from its colours, "
                                            "innermost first: 'RRGGBB+RRGGBB;RRGGBB;...' (see parse_strata)")
            p.add_argument("--grow", nargs="?", const="fit",
                           help="--strata: build each outer layer from the fill, grown and swept "
                                "(whole outlines; see fit_grown_layers); optionally each outer "
                                "layer's 'R,DX,DY' in texels, ';'-separated, empty to fit it")
            p.add_argument("--fill-image", action="append", metavar="PNG[@x0,y0,x1,y1]",
                           help="a clean drawing of the letters' fill (black on white, or alpha) over the "
                                "box given (default --box), at any scale: registered to the traced fill and "
                                "used in its place, with the drift from the original printed "
                                "(see apply_fill_images); repeat for several words")
            p.add_argument("--fill-as-drawn", action="store_true",
                           help="--fill-image: keep the image's stroke weight and word spacing (by default "
                                "the strokes are evened to the original's weight and each word placed on its own)")
            p.add_argument("--fill-ink", type=float, metavar="K",
                           help="--fill-image: even the strokes to K times the original's total ink instead of "
                                "its best match (0.9: 10%% lighter, for a crisp edge that reads as light as the "
                                "original's blurred one)")
            p.add_argument("--fill-reference", metavar="PREFIX",
                           help="write PREFIX-fill.png (the fitted fill, black on white, 8x) and "
                                "PREFIX-original.png (nearest 8x) over the box, the reference for a fill image")
            p.add_argument("--ground", metavar="PNG",
                           help="a 4x ground to lay the new letters on instead of carrying the old letters' "
                                "surroundings over (ruled_lines.py: a ground whose ruled lines must stay straight)")
            p.add_argument("--alphamax", type=float, default=1.2, help="--fit: potrace corner threshold (higher: rounder)")
            p.add_argument("--tolerance", type=float, default=0.4, help="--fit: potrace curve tolerance")
        p.set_defaults(func=func)
    p = sub.add_parser("batch", help="redraw every texture a recipe file lists, for a pack")
    p.add_argument("recipes", help="the recipe file (JSON): see command_batch")
    p.add_argument("-o", "--output", required=True, help="folder for the 4x images, under their lookup names")
    p.add_argument("--only", action="append", help="only textures whose lookup contains this, or with this name")
    p.add_argument("--jobs", type=int, default=4, help="textures redrawn at once")
    p.add_argument("--no-record", action="store_true", help="don't write the results back into the recipe file")
    p.set_defaults(func=command_batch)
    p = sub.add_parser("pack", help="a hard-linked copy of a pack with a batch's redraws dropped in")
    p.add_argument("recipes", help="the recipe file the batch ran")
    p.add_argument("--redraws", required=True, help="the batch's output folder")
    p.add_argument("--base", required=True, help="the pack to copy (never written)")
    p.add_argument("-o", "--output", required=True, help="the new pack folder")
    p.set_defaults(func=command_pack)
    p = sub.add_parser("compare", help="side-by-side sheet and scores")
    p.add_argument("texture")
    p.add_argument("--current", help="the pack's image for this texture, if it has one")
    p.add_argument("--redraw", action="append", default=[], help="NAME=PNG")
    p.add_argument("--mask", default="auto", help="as for typeset and trace")
    p.add_argument("--box", help="x0,y0,x1,y1 in texels: the region to show and score")
    p.add_argument("--zoom", help="x0,y0,x1,y1 in texels: a crop to show at 100%% of the 4x images")
    p.add_argument("--background", default="808080", help="RRGGBB under transparent texels")
    p.add_argument("--width", type=int, default=3200, help="sheet width for the full views")
    p.add_argument("-o", "--output", required=True)
    p.set_defaults(func=command_compare)
    args = ap.parse_args()
    if getattr(args, "exclude", "x") is None:
        args.exclude = ["field/", "bchara/"]
    args.func(args)


if __name__ == "__main__":
    main()
