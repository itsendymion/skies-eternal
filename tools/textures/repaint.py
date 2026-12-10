#!/usr/bin/env python3
"""Repaint model-file textures at 4x without moving anything (docs/texture-packs.md).

Each texture goes through a chain that keeps the original's layout:

  1. Real-ESRGAN realesr-animevideov3 4x (realesrgan-ncnn-vulkan), colour and alpha
     upscaled separately, each from a padded copy: an edge that continues into another
     texture of the model file (a panorama's halves) is padded with that texture, an edge
     that tiles with the far one is wrapped, and any other is mirrored. This upscale is
     the layout reference.
  2. A repaint by Codex (codex exec with image generation) that traces the upscale, with
     the original texels as the content reference.
  3. A drift check at native size against the original: SSIM, edge overlap, the worst
     32x32 tile, tile shift and mean colour difference, all masked by the original's
     alpha. A failed repaint is retried once; if the retry fails too, the upscale is used.
     A repaint is blended into the upscale over the last 8 texels toward an edge shared
     with another texture, so both sides of the join end on the upscale's matching edge.

  run    --dir <dir> [--workers 3] [--quota-stop 60] [--only AREA]
      Process <dir>/selection.json ({"textures": [{lookup, file, texture, area}, ...]}),
      writing <dir>/out/<lookup>. Resumable: <dir>/state.json records each texture's
      outcome and a rerun skips the finished ones. Scheduling stops when Codex's weekly
      quota reaches --quota-stop percent (after a reset, --after-reset-stop percent) or
      the disk has less than --disk-min GB free; with --wait-for-reset it sleeps through a
      quota stop until the weekly reset (or an early one, checked every --quota-check
      minutes) and carries on. <dir>/status.txt summarises the run.
      Textures named in <dir>/skip.txt or by --skip (texture name or lookup) keep the
      upscale. SIGTERM stops it cleanly: the Codex runs in progress finish and are kept.
      With --index index.json, a texture in more than 100 model files (a party member's
      atlas) is never joined to a neighbour (seams always reads the index for this).
  status --dir <dir>
  seams  --pack <pack dir> --index index.json [--dry-run] [--report found.json] [--file F]
      For a pack made before edges were padded with their neighbours: find its textures
      that share an edge with another texture of their model file and redo that edge
      (an upscale is made again; a repaint is blended into the new upscale). Writes new
      files in place of the pack's, leaving the run folders and other packs that share
      the hard links as they were. Run it again after a merge rebuilds the pack.
  drift  <original.png> <candidate.png>
      The drift numbers for one image.
  merge  --out <pack dir> <dir> [<dir> ...]
      Hard-link one result per texture into <pack dir>. A later run's result (a redo with
      another model, say) replaces an earlier one only when it is a repaint that passed
      the drift check; a later fallback never replaces anything.

Codex keeps a session log (every image inlined) and the generated images for each run,
about 20 MB; the run reads the quota from the log, then deletes both. Everything this
reads or writes comes from the user's disc and stays on the user's machine.
"""

import argparse
import concurrent.futures
import glob
import json
import os
import re
import shutil
import signal
import subprocess
import tempfile
import threading
import time

import numpy as np
from PIL import Image, ImageFilter

import pack

EXTRACTED = os.path.expanduser("~/projects/skiesrebuilt-direct/extracted")
CODEX_HOME = os.path.expanduser("~/.codex")
PAD = 16
SMALL = 32  # at or below this size the upscale is kept: too few texels to repaint
# Codex's words when the image tool's safety filter refuses a texture (a false positive: field/a008a.mld
# tc041001, a pink atlas, is refused as sexual content every time). Retrying never helps.
FILTERED = re.compile(r"safety (filter|system|flag|check)|content polic|moderation|policy violation|sexual content",
                      re.I)
# A repaint passes when, at native size and masked by the original's alpha:
LIMITS = {"ssim": 0.88, "edge": 0.92, "tile_ssim_min": 0.75, "mean_diff": 12.0}


# --- Original texels --------------------------------------------------------------------


def _565(v):
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return [(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)]


def decode_cmpr(data, width, height):
    """GX CMPR: 8x8 tiles of four 4x4 DXT1 blocks, big-endian, indices MSB first."""
    out = np.zeros((height, width, 4), np.uint8)
    pos = 0
    for by in range(0, height, 8):
        for bx in range(0, width, 8):
            for sy in (0, 4):
                for sx in (0, 4):
                    c0 = int.from_bytes(data[pos:pos + 2], "big")
                    c1 = int.from_bytes(data[pos + 2:pos + 4], "big")
                    bits = int.from_bytes(data[pos + 4:pos + 8], "big")
                    pos += 8
                    p0, p1 = _565(c0), _565(c1)
                    if c0 > c1:
                        palette = [p0 + [255], p1 + [255],
                                   [(2 * a + b) // 3 for a, b in zip(p0, p1)] + [255],
                                   [(a + 2 * b) // 3 for a, b in zip(p0, p1)] + [255]]
                    else:
                        palette = [p0 + [255], p1 + [255], [(a + b) // 2 for a, b in zip(p0, p1)] + [255],
                                   [0, 0, 0, 0]]
                    for k in range(16):
                        y, x = by + sy + k // 4, bx + sx + k % 4
                        if y < height and x < width:
                            out[y, x] = palette[(bits >> (30 - 2 * k)) & 3]
    return Image.fromarray(out, "RGBA")


def decode_rgb5a3(data, width, height):
    """GX RGB5A3: 4x4 tiles of big-endian 16-bit texels; top bit set is RGB555 (opaque),
    clear is 3-bit alpha and RGB444."""
    v = np.frombuffer(data[:width * height * 2], ">u2").astype(np.uint32)
    tiles = v.reshape(height // 4, width // 4, 4, 4).transpose(0, 2, 1, 3).reshape(height, width)
    opaque = (tiles & 0x8000) != 0
    out = np.zeros((height, width, 4), np.uint8)
    for i, (s555, s444) in enumerate(((10, 8), (5, 4), (0, 0))):
        c5 = (tiles >> s555) & 31
        c4 = (tiles >> s444) & 15
        out[..., i] = np.where(opaque, (c5 << 3) | (c5 >> 2), (c4 << 4) | c4)
    a3 = (tiles >> 12) & 7
    out[..., 3] = np.where(opaque, 255, (a3 << 5) | (a3 << 2) | (a3 >> 1))
    return Image.fromarray(out, "RGBA")


DECODERS = {0xE: decode_cmpr, 0x5: decode_rgb5a3}

_archive = {}


def _load_archive(model_file, extracted):
    if model_file not in _archive:
        with open(os.path.join(extracted, model_file), "rb") as f:
            data = pack.aklz(f.read())
        _archive.clear()
        _archive[model_file] = {name: (fmt, w, h, texels)
                                for name, _, fmt, _, w, h, texels in pack.textures_in_mld(data)}
    return _archive[model_file]


def original(model_file, texture, extracted=EXTRACTED):
    """The texture's base level from the model file (CMPR or RGB5A3)."""
    fmt, width, height, texels = _load_archive(model_file, extracted)[texture]
    if fmt not in DECODERS:
        raise ValueError(f"{model_file} {texture}: format {fmt} is not decoded (CMPR and RGB5A3 are)")
    return DECODERS[fmt](texels, width, height)


def originals(model_file, extracted=EXTRACTED):
    """Every decodable texture of the model file, by name."""
    return {name: DECODERS[fmt](texels, w, h)
            for name, (fmt, w, h, texels) in _load_archive(model_file, extracted).items() if fmt in DECODERS}


# --- Upscale ----------------------------------------------------------------------------


def wrap_pad(image, p):
    w, h = image.size
    out = Image.new(image.mode, (w + 2 * p, h + 2 * p))
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            out.paste(image, (p + dx * w, p + dy * h))
    return out


def _esrgan(image, esrgan, tmp):
    src, dst = os.path.join(tmp, "in.png"), os.path.join(tmp, "out.png")
    image.save(src)
    subprocess.run([esrgan, "-i", src, "-o", dst, "-n", "realesr-animevideov3", "-s", "4", "-f", "png",
                    "-m", os.path.join(os.path.dirname(esrgan), "models")],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return Image.open(dst).convert("RGB")


def bleed(image):
    """The RGB with each transparent texel given the colour of the nearest opaque ones, so
    an upscale doesn't pull the black under cut-outs into their edges (dark fringes)."""
    texels = np.asarray(image, np.float64)
    rgb, known = texels[..., :3].copy(), texels[..., 3] > 0
    if known.all() or not known.any():
        return image.convert("RGB")
    for _ in range(max(image.size)):
        total, count = np.zeros_like(rgb), np.zeros(known.shape)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                k = np.roll(np.roll(known, dy, 0), dx, 1)
                total += np.roll(np.roll(rgb, dy, 0), dx, 1) * k[..., None]
                count += k
        grow = ~known & (count > 0)
        if not grow.any():
            break
        rgb[grow] = total[grow] / count[grow][:, None]
        known = known | grow
    return Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), "RGB")


# --- What lies beyond each edge ----------------------------------------------------------
#
# Padding every texture with its own wrapped edges suits a texture that tiles, but not one
# that is half of a bigger picture. The title screen's day sky is two 256x256 textures side
# by side (title/title0.mld ts900113 | ts900114): the left half's right edge continues into
# the right half's left edge (mean difference 1.3 levels, about the texture's own column to
# column change) and not into its own left edge (23.8). Upscaled from wrapped copies, each
# half's edge was pulled toward its own far side, the two 4x edges differed by 8.7 levels,
# and the sky showed a thin light line down the middle of the screen (docs/lessons-learned.md,
# "A texture that is half of a picture"). So each edge is padded with what continues it.

SIDES = ("left", "right", "top", "bottom")
OPPOSITE = {"left": "right", "right": "left", "top": "bottom", "bottom": "top"}
EDGE_TOLERANCE = 2.0  # levels added to the limits below, for flat textures
EDGE_STEPS = 3.0  # an edge continues another when they differ by at most this many of the textures' typical steps
EDGE_WRAP = 0.5  # ... and by at most this share of what either texture's own opposite edges differ by
EDGE_FLAT = 4.0  # an edge whose middle half of luminances spans less than this (a border, black under
                 # a cut-out, a flat colour) on either side matches anything: no neighbour
EDGE_CORRELATION = 0.9  # and the two edges' luminance must rise and fall together along their length
EDGE_ALPHA = 8.0  # and their cut-outs must agree: mean alpha difference along the edge at most this
SHARED_FILES = 100  # a texture in more model files than this is a party member's atlas (tm000007, Vyse's,
                    # is in 243; tm001004 in 234), drawn in every scene they walk in: never joined


def _edge(rgb, side, depth=0):
    """The row or column of texels `depth` in from that side, as floats."""
    return {"left": rgb[:, depth], "right": rgb[:, -1 - depth],
            "top": rgb[depth], "bottom": rgb[-1 - depth]}[side]


def edge_profile(image):
    """What neighbours() compares of a texture: its four edges as floats (colour times
    alpha, so cut-outs compare as black on both sides), each edge's alpha, and its typical
    change from one column (or row) to the next, the median over the texture."""
    rgba = np.asarray(image.convert("RGBA"), np.float64)
    texels = rgba[..., :3] * rgba[..., 3:] / 255
    profile = {side: _edge(texels, side) for side in SIDES}
    profile["alpha"] = {side: _edge(rgba[..., 3], side) for side in SIDES}
    profile["typical_x"] = float(np.median(np.abs(np.diff(texels, axis=1)).mean(axis=(0, 2))))
    profile["typical_y"] = float(np.median(np.abs(np.diff(texels, axis=0)).mean(axis=(1, 2))))
    profile["size"] = image.size
    return profile


def _typical(profile, side):
    return profile["typical_x" if side in ("left", "right") else "typical_y"]


def _wrap(profile, side):
    return np.abs(profile[side] - profile[OPPOSITE[side]]).mean()


def _flat(edge):
    """An edge whose middle half of luminances spans less than EDGE_FLAT."""
    low, high = np.percentile(edge.mean(axis=1), (25, 75))
    return high - low < EDGE_FLAT


def shared_atlases(index):
    """The lookups of textures used by more than SHARED_FILES model files of `index` (pack.py
    index rows): a party member's atlas, which the scan otherwise matched by chance to one
    scene's texture (field/a013bf24.mld tc063703 over Vyse's tm000007)."""
    files = {}
    for row in index:
        files.setdefault(row["lookup"], set()).add(row["file"])
    return {lookup for lookup, where in files.items() if len(where) > SHARED_FILES}


def _best_continuation(texture, side, profiles, unjoined=()):
    """The texture among `profiles` whose opposite edge best continues `texture`'s `side`,
    and their mean difference, or (None, None). Every test is the same from either
    texture (both edges not flat, the same cut-out, limits from both)."""
    own = profiles[texture]
    edge = own[side]
    if texture in unjoined or _flat(edge):
        return None, None
    along = 1 if side in ("left", "right") else 0  # the edge's length: height or width
    luma = edge.mean(axis=1)
    own_wrap = _wrap(own, side)
    best, best_name = None, None
    for name, other in profiles.items():
        if name == texture or name in unjoined or other["size"][along] != own["size"][along]:
            continue
        facing = other[OPPOSITE[side]]
        difference = np.abs(edge - facing).mean()
        # Limits that are the same from either texture, so two halves pad each other;
        # both textures must be smooth enough at the join for the test to mean anything.
        limit = EDGE_STEPS * min(_typical(own, side), _typical(other, side)) + EDGE_TOLERANCE
        if difference > limit or difference > EDGE_WRAP * min(own_wrap, _wrap(other, side)) or \
                (best is not None and difference >= best):
            continue
        # An atlas piece that ends in black beside another's empty cut-out compares as equal
        # colour (field/a013eq24.mld tm001004 over tc910808): the cut-outs must agree too.
        if np.abs(own["alpha"][side] - other["alpha"][OPPOSITE[side]]).mean() > EDGE_ALPHA or _flat(facing):
            continue
        facing_luma = facing.mean(axis=1)
        if facing_luma.std() > 0 and np.corrcoef(luma, facing_luma)[0, 1] >= EDGE_CORRELATION:
            best, best_name = difference, name
    return best_name, best


def neighbours(texture, textures, profiles=None, scores=None, unjoined=()):
    """What lies beyond each side of `texture` among `textures` (name -> RGBA image, the
    model file's other textures): {side: name} for a texture whose opposite edge continues
    this edge where this texture's own opposite edge does not (a panorama's halves), else
    "wrap" when the texture tiles across that side, else "mirror". Every test is the same
    from either side, so both halves of a join are padded or neither is; the texture padding
    one may still be a third that continues it better (interchangeable planks: a033a tt33a055
    continues both tt33a050 and tt33a054). Textures in `unjoined` (shared_atlases) are never joined. `profiles` may hold the textures' edge_profile() already, for a caller
    asking about every texture; `scores`, if given, gets the mean difference across each
    shared edge."""
    if profiles is None:
        profiles = {name: edge_profile(image) for name, image in textures.items()}
    own = profiles[texture]
    result = {}
    for side in SIDES:
        name, difference = _best_continuation(texture, side, profiles, unjoined)
        if name is not None:
            result[side] = name
            if scores is not None:
                scores[side] = round(float(difference), 2)
        elif _wrap(own, side) <= EDGE_STEPS * _typical(own, side) + EDGE_TOLERANCE:
            result[side] = "wrap"
        else:
            result[side] = "mirror"
    return result


def context_pad(image, p, sides, textures):
    """`image` with a border of p texels on every side, filled as `sides` says (see
    neighbours): from the neighbouring texture, from the texture's own far side (wrap) or
    mirrored. Corners come from the padded rows and columns beside them."""
    w, h = image.size

    def strip(side, source):
        kind = sides.get(side, "wrap")
        sw, sh = source.size
        if kind == "mirror":
            box = {"left": (0, 0, p, sh), "right": (sw - p, 0, sw, sh),
                   "top": (0, 0, sw, p), "bottom": (0, sh - p, sw, sh)}[side]
            flip = Image.FLIP_LEFT_RIGHT if side in ("left", "right") else Image.FLIP_TOP_BOTTOM
            return source.crop(box).transpose(flip)
        other = source if kind == "wrap" else textures[kind].convert(image.mode)
        ow, oh = other.size
        if kind != "wrap" and side in ("top", "bottom") and ow != sw:
            # A neighbour above or below has no padding of its own: mirror its sides.
            other = context_pad(other, p, {"left": "mirror", "right": "mirror"}, {}).crop((0, p, ow + 2 * p, oh + p))
            ow, oh = other.size
        reps = 1 + p // max(1, min(ow, oh))  # a neighbour narrower than the padding repeats
        tiled = Image.new(image.mode, (ow * reps, oh * reps))
        for i in range(reps):
            for j in range(reps):
                tiled.paste(other, (i * ow, j * oh))
        tw, th = tiled.size
        return {"left": tiled.crop((tw - p, 0, tw, sh)), "right": tiled.crop((0, 0, p, sh)),
                "top": tiled.crop((0, th - p, sw, th)), "bottom": tiled.crop((0, 0, sw, p))}[side]

    wide = Image.new(image.mode, (w + 2 * p, h))
    wide.paste(strip("left", image), (0, 0))
    wide.paste(image, (p, 0))
    wide.paste(strip("right", image), (p + w, 0))
    out = Image.new(image.mode, (w + 2 * p, h + 2 * p))
    out.paste(strip("top", wide), (0, 0))
    out.paste(wide, (0, p))
    out.paste(strip("bottom", wide), (0, p + h))
    return out


def upscale(image, esrgan, sides=None, textures=None):
    """4x Real-ESRGAN of the texture, colour and alpha apart. `sides` and `textures` (see
    neighbours) say what to pad each edge with; without them every edge wraps."""
    w, h = image.size
    p = min(PAD, w, h)
    box = (4 * p, 4 * p, 4 * (p + w), 4 * (p + h))
    sides = sides or {}
    textures = textures or {}

    def pad(source, mode):
        if not sides:
            return wrap_pad(source, p)
        return context_pad(source, p, sides, {name: mode(t) for name, t in textures.items()})

    with tempfile.TemporaryDirectory() as tmp:
        rgb = _esrgan(pad(bleed(image), bleed), esrgan, tmp).crop(box)
        alpha = image.getchannel("A")
        if alpha.getextrema() != (255, 255):
            alpha = _esrgan(pad(alpha.convert("RGB"), lambda t: t.getchannel("A").convert("RGB")),
                            esrgan, tmp).convert("L").crop(box)
            alpha = alpha.point(lambda v: 255 if v >= 128 else 0)  # CMPR alpha is 1-bit
        else:
            alpha = Image.new("L", rgb.size, 255)
    rgb.putalpha(alpha)
    return rgb


SEAM_BAND = 8  # native texels over which a repaint is blended into the upscale at a shared edge


def join_seams(image, layout, sides):
    """`image` (a repaint at 4x) blended into `layout` (the upscale padded with its
    neighbours) toward each side shared with another texture, so the edge is the upscale's,
    which matches the neighbour's own: a repaint redraws its edge on its own, without the
    picture beyond it."""
    shared = [side for side in SIDES if sides.get(side) not in (None, "wrap", "mirror")]
    if not shared:
        return image
    a = np.asarray(image.convert("RGBA"), np.float64)
    b = np.asarray(layout.convert("RGBA"), np.float64)
    h, w = a.shape[:2]
    band = 4 * SEAM_BAND
    weight = np.zeros((h, w))
    ramp_x = np.clip(1 - np.arange(w) / band, 0, 1)
    ramp_y = np.clip(1 - np.arange(h) / band, 0, 1)
    for side in shared:
        ramp = {"left": ramp_x[None, :], "right": ramp_x[::-1][None, :],
                "top": ramp_y[:, None], "bottom": ramp_y[::-1][:, None]}[side]
        weight = np.maximum(weight, np.broadcast_to(ramp, (h, w)))
    out = a * (1 - weight[..., None]) + b * weight[..., None]
    out[..., 3] = a[..., 3]  # the cut-out stays the image's
    return Image.fromarray(np.clip(np.round(out), 0, 255).astype(np.uint8), "RGBA")


# --- Drift ------------------------------------------------------------------------------


def _ssim(a, b, k=8):
    c1, c2 = (0.01 * 255) ** 2, (0.03 * 255) ** 2
    h, w = a.shape
    values = []
    for y in range(0, h - k + 1, 4):
        for x in range(0, w - k + 1, 4):
            p, q = a[y:y + k, x:x + k], b[y:y + k, x:x + k]
            mp, mq = p.mean(), q.mean()
            cov = ((p - mp) * (q - mq)).mean()
            values.append(((2 * mp * mq + c1) * (2 * cov + c2)) / ((mp * mp + mq * mq + c1) * (p.var() + q.var() + c2)))
    return float(np.mean(values))


def _sobel(a):
    p = np.pad(a, 1, mode="wrap")
    gx = (p[:-2, 2:] + 2 * p[1:-1, 2:] + p[2:, 2:]) - (p[:-2, :-2] + 2 * p[1:-1, :-2] + p[2:, :-2])
    gy = (p[2:, :-2] + 2 * p[2:, 1:-1] + p[2:, 2:]) - (p[:-2, :-2] + 2 * p[:-2, 1:-1] + p[:-2, 2:])
    return np.hypot(gx, gy)


def _dilate(m):
    out = m.copy()
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            out |= np.roll(np.roll(m, dy, 0), dx, 1)
    return out


def _shift(ea, eb):
    """Displacement (texels) that best aligns two edge maps, by phase correlation."""
    r = np.fft.fft2(ea - ea.mean()) * np.conj(np.fft.fft2(eb - eb.mean()))
    c = np.fft.ifft2(r / (np.abs(r) + 1e-9)).real
    y, x = np.unravel_index(np.argmax(c), c.shape)
    n = c.shape[0]
    return float(np.hypot(x - n if x > n // 2 else x, y - n if y > n // 2 else y))


def drift(orig, cand):
    """ssim: grey SSIM; edge: share of the original's strongest edges the candidate has
    within a texel; tile_ssim_min: the worst 32x32 tile (a redrawn ornament shows here);
    tiles_moved: tiles whose edges line up best at a shift of a texel or more;
    mean_diff: mean colour difference, 0-255."""
    size = orig.size
    if cand.mode == "RGBA":
        # Average only the texels that show: a plain box filter would blend the colour
        # painted under the cut-outs into thin opaque lines.
        c = np.asarray(cand, np.float64)
        weight = np.asarray(cand.getchannel("A").resize(size, Image.BOX), np.float64)[..., None]
        summed = [np.asarray(Image.fromarray(c[..., k] * c[..., 3] / 255).resize(size, Image.BOX), np.float64)
                  for k in range(3)]
        rgb_b = np.where(weight > 0, np.stack(summed, -1) * 255 / np.maximum(weight, 1e-9), 0)
        cand = Image.fromarray(np.clip(rgb_b, 0, 255).astype(np.uint8), "RGB")
    else:
        cand = cand.convert("RGB").resize(size, Image.BOX)
        rgb_b = np.asarray(cand, np.float64)
    mask = np.asarray(orig.getchannel("A"), np.float64) / 255  # cut-outs never show
    rgb_a = np.asarray(orig.convert("RGB"), np.float64)
    a = np.asarray(orig.convert("RGB").convert("L"), np.float64) * mask
    b = np.asarray(cand.convert("L"), np.float64) * mask
    ea, eb = _sobel(a), _sobel(b)
    ma, mb = ea > np.percentile(ea, 85), eb > np.percentile(eb, 85)
    tiles, moved = [], 0
    t = min(32, size[0], size[1])
    for y in range(0, size[1], t):
        for x in range(0, size[0], t):
            ta, tb = ea[y:y + t, x:x + t], eb[y:y + t, x:x + t]
            if ta.std() > 20:
                moved += _shift(ta, tb) >= 1
                tiles.append(_ssim(a[y:y + t, x:x + t], b[y:y + t, x:x + t]))
    return {"ssim": round(_ssim(a, b), 3),
            "edge": round(float((ma & _dilate(mb)).sum() / max(ma.sum(), 1)), 3),
            "tile_ssim_min": round(min(tiles), 3) if tiles else 1.0,
            "tiles_moved": int(moved),
            "mean_diff": round(float((np.abs(rgb_a - rgb_b) * mask[..., None]).sum() / max(mask.sum() * 3, 1)), 2)}


def failures(d):
    fails = [k for k in ("ssim", "edge", "tile_ssim_min") if d[k] < LIMITS[k]]
    if d["mean_diff"] > LIMITS["mean_diff"]:
        fails.append("mean_diff")
    if d["tiles_moved"]:
        fails.append("tiles_moved")
    return fails


# --- Repaint ----------------------------------------------------------------------------

PROMPT = """Texture repaint task for a GameCube game's 3D environment texture ({name}, a {w}x{h} texture atlas mapped onto level geometry by fixed UV coordinates).

Attached, in order:
1. layout.png: an AI 4x upscale of the original. This is the LAYOUT reference. Your output must trace it exactly.
2. original.png: the original texels, nearest-neighbour enlarged. This is the CONTENT reference (colours, materials, what each region depicts).

Use image generation to produce a clean, sharp, hand-painted square repaint of this texture that a modern remaster would ship, under these hard constraints:
- Every edge, region boundary, plank line, ornament, border and pattern stays exactly where it is in the layout reference: same positions, same sizes, same counts. Do not add, remove, redesign, restyle, move or reinterpret any ornament, motif, symbol, plank, stone or pattern element. Do not change any shape's outline.
- Where the original is noisy or dithered texels (borders, grime, foliage, speckle), keep it a faithful noisy texture with the same scale of noise. Never turn noise into an invented pattern, motif or ornament.
- Paint at the full 4x resolution: no visible square texel blocks, staircase edges or compression artefacts from the original; edges of shapes are clean and smooth, and noise is fine-grained paint, not enlarged pixels.
- Keep the colours and values of the original; do not relight, recolour or change contrast. Keep it a flat albedo texture: no perspective, no added lighting, no frame, no border, no text, no watermark.
- Only add fine surface detail (wood grain, leaf and moss detail, metal wear, fabric weave, carving crispness) inside the existing shapes, and remove the upscaler's smears and artefacts.
- The image must fill the whole square edge to edge, since UVs reach the edges and textures tile; regions along the edges must continue to the edge.
{alpha}
Save the final image as result.png in this workspace (square PNG). Do not write any other files except scratch files under scratch/. If the first generation moved or changed any element compared with the layout reference, generate again (at most twice) and keep the most faithful one.
"""
ALPHA_NOTE = ("- This texture has a cut-out alpha mask; the mask will be taken from the original afterwards, "
              "so paint opaque colour everywhere (continue the nearby colour into the cut-out areas).")
FACE_NOTE = ("- This texture is a character's face. Keep the eyes exactly as painted: the same iris and pupil "
             "shapes and sizes, the same soft glassy gradient and specular highlight; no outlines around the eyes, "
             "irises or pupils, no added whites, no added lashes, no wavy or redrawn eye shapes. Keep the hair's "
             "strands and texture as painted, and the mouth, brows and nose unchanged. Only smooth away the square "
             "texel blocks; do not add detail to a face.")
# tile_ssim_min is over 16x16 texel tiles (an eye is a few); contrast_gain is how much more local
# contrast the repaint has than a soft upscale of the original, in grey levels, averaged over its
# three worst 16x16 output-pixel tiles: added whites and ink outlines around eyes raise it. Astra's
# face repaints (2026-11) had a median of 119; the wavy-eyed a005 tc020610 had 150.
FACE_LIMITS = {"ssim": 0.92, "tile_ssim_min": 0.85, "contrast_gain": 110}
FACE_GAIN_LIMIT = [FACE_LIMITS["contrast_gain"]]  # --face-gain-limit sets it for a run


def face_failures(orig, cand):
    """The stricter check for faces: whole-texture SSIM, and the worst 16x16 tile among those
    with detail (eyes, brows, mouth), where a redrawn eye shows."""
    size = orig.size
    mask = np.asarray(orig.getchannel("A"), np.float64) / 255
    a = np.asarray(orig.convert("RGB").convert("L"), np.float64) * mask
    b = np.asarray(cand.convert("RGB").resize(size, Image.BOX).convert("L"), np.float64) * mask
    tiles = [_ssim(a[y:y + 16, x:x + 16], b[y:y + 16, x:x + 16])
             for y in range(0, size[1] - 15, 8) for x in range(0, size[0] - 15, 8)
             if a[y:y + 16, x:x + 16].std() > 12]
    w, h = size
    ref = np.asarray(orig.convert("RGB").resize((w * 4, h * 4), Image.BICUBIC)
                     .filter(ImageFilter.GaussianBlur(2)).convert("L"), np.float64)
    big = np.asarray(cand.convert("RGB").resize((w * 4, h * 4)).convert("L"), np.float64)
    gains = []
    for y in range(0, h * 4 - 15, 8):
        for x in range(0, w * 4 - 15, 8):
            ra = np.ptp(np.percentile(ref[y:y + 16, x:x + 16], (3, 97)))
            if ra > 25:
                gains.append(np.ptp(np.percentile(big[y:y + 16, x:x + 16], (3, 97))) - ra)
    d = {"face_ssim": round(_ssim(a, b), 3), "face_tile_min": round(min(tiles), 3) if tiles else 1.0,
         "contrast_gain": round(float(np.mean(sorted(gains)[-3:])), 1) if gains else 0.0}
    fails = []
    if d["contrast_gain"] > FACE_GAIN_LIMIT[0]:
        fails.append("contrast_gain")
    if d["face_ssim"] < FACE_LIMITS["ssim"]:
        fails.append("face_ssim")
    if d["face_tile_min"] < FACE_LIMITS["tile_ssim_min"]:
        fails.append("face_tile_min")
    return d, fails


RETRY_NOTE = ("\nRETRY NOTE: the previous attempt failed a drift check ({fails}): match the layout reference's shapes "
              "and the original's brightness and colour exactly; the downscaled result must look like the original "
              "texture, only sharper.")


def quota_probe():
    """(weekly quota percent, reset time) from Codex's app server (account/rateLimits/read), which
    reads the account's limits without starting a turn, so it costs no quota; None if it fails."""
    try:
        server = subprocess.Popen(["codex", "app-server"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL, text=True)
    except OSError:
        return None
    timer = threading.Timer(60, server.kill)
    timer.start()
    try:
        for message in ({"id": 1, "method": "initialize", "params": {"clientInfo": {"name": "repaint", "version": "1"}}},
                        {"method": "initialized"}, {"id": 2, "method": "account/rateLimits/read", "params": None}):
            server.stdin.write(json.dumps(message) + "\n")
        server.stdin.flush()
        for line in server.stdout:
            reply = json.loads(line)
            if reply.get("id") == 2:
                primary = reply["result"]["rateLimits"]["primary"]
                return float(primary["usedPercent"]), int(primary["resetsAt"])
    except (OSError, ValueError, KeyError, TypeError):
        pass
    finally:
        timer.cancel()
        server.kill()
    return None


def codex(work, prompt, model, effort, delete_thread=False, images=("layout.png", "original.png")):
    """One repaint in <work>, attaching <images> from it in order (tools/textures/mouths.py
    passes its own); returns (seconds, (weekly quota percent, reset time), token usage,
    Codex's last message or error)."""
    start = time.time()
    events = os.path.join(work, "events.jsonl")
    command = ["codex", "-a", "never", "exec", "-m", model, "-c", f"model_reasoning_effort={effort}",
               "--enable", "image_generation", "--sandbox", "workspace-write", "--skip-git-repo-check",
               "-C", work, "--json"]
    for image in images:
        command += ["-i", os.path.join(work, image)]
    command.append("-")
    with open(events, "w") as out:
        try:
            subprocess.run(command, input=prompt, text=True, stdout=out, stderr=subprocess.DEVNULL, timeout=1800)
        except subprocess.TimeoutExpired:
            pass
    thread = usage = message = None
    for line in open(events):
        try:
            event = json.loads(line)
        except ValueError:
            continue
        if event.get("type") == "thread.started":
            thread = event.get("thread_id")
        elif event.get("type") == "turn.completed":
            usage = event.get("usage")
        elif event.get("type") in ("error", "turn.failed"):
            message = str(event.get("message") or event.get("error"))[:500]
        elif event.get("type") == "item.completed" and event.get("item", {}).get("type") == "agent_message":
            message = event["item"].get("text", "")[:500]
    quota = None
    if thread:
        for log in glob.glob(os.path.join(CODEX_HOME, "sessions", "*", "*", "*", f"*{thread}.jsonl")):
            with open(log, errors="replace") as f:
                found = re.findall(r'"primary":\{"used_percent":([0-9.]+),"window_minutes":\d+,"resets_at":(\d+)',
                                   f.read())
            if found:
                quota = (float(found[-1][0]), int(found[-1][1]))
            os.remove(log)
        shutil.rmtree(os.path.join(CODEX_HOME, "generated_images", thread), ignore_errors=True)
        if delete_thread:
            # Codex also copies the whole run, images inlined, into its thread history database
            # (about 7 MB a texture); this run's thread is the job's own, so remove it there too.
            try:
                subprocess.run(["codex", "delete", "--force", thread], stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, timeout=120)
            except subprocess.TimeoutExpired:
                pass
    return time.time() - start, quota, usage, message


class Run:
    def __init__(self, args):
        self.args = args
        self.dir = os.path.abspath(args.dir)
        self.state_path = os.path.join(self.dir, "state.json")
        self.lock = threading.Lock()
        self.stop = threading.Event()
        self.no_image_streak = 0
        self.backoff_until = 0.0
        self.stopping = False  # SIGTERM
        self.state = {"textures": {}, "quota": None, "paused": False}
        self.skip = set(getattr(args, "skip", None) or [])
        self.unjoined = {}  # model file -> names of its textures that are shared atlases
        if getattr(args, "index", None):
            with open(args.index) as f:
                index = json.load(f)
            shared = shared_atlases(index)
            for row in index:
                if row["lookup"] in shared:
                    self.unjoined.setdefault(row["file"], set()).add(row["texture"])
        skip_file = os.path.join(self.dir, "skip.txt")
        if os.path.exists(skip_file):
            with open(skip_file) as f:
                self.skip |= {line.split("#")[0].strip() for line in f} - {""}
        if os.path.exists(self.state_path):
            with open(self.state_path) as f:
                self.state = json.load(f)

    def log(self, message):
        line = time.strftime("%Y-%m-%d %H:%M:%S ") + message
        with self.lock, open(os.path.join(self.dir, "log.txt"), "a") as f:
            f.write(line + "\n")
        print(line, flush=True)

    def wait_for_backoff(self):
        while time.time() < self.backoff_until and not self.stop.is_set():
            time.sleep(min(30, self.backoff_until - time.time()))

    def count_no_image(self, no_image):
        """After --no-image-limit Codex runs in a row without an image (an outage, a
        limit), hold every worker for --backoff minutes instead of spending quota on more."""
        with self.lock:
            if not no_image:
                self.no_image_streak = 0
                return
            self.no_image_streak += 1
            if self.no_image_streak < self.args.no_image_limit or time.time() < self.backoff_until:
                return
            self.no_image_streak = 0
            self.backoff_until = time.time() + self.args.backoff * 60
        self.log(f"{self.args.no_image_limit} Codex runs in a row made no image; waiting {self.args.backoff} minutes")

    def save(self):
        tmp = self.state_path + ".tmp"
        with open(tmp, "w") as f:
            json.dump(self.state, f, indent=1)
        os.replace(tmp, self.state_path)

    def texture(self, t):
        args = self.args
        if self.stop.is_set():  # paused: leave the queued textures for the next run
            return None
        work = os.path.join(self.dir, "work", t["lookup"].rsplit(".", 1)[0])
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        record = {"area": t.get("area"), "file": t["file"], "texture": t["texture"], "attempts": []}
        try:
            orig = original(t["file"], t["texture"], args.extracted)
            w, h = orig.size
            textures = originals(t["file"], args.extracted)
            sides = neighbours(t["texture"], textures, unjoined=self.unjoined.get(t["file"], ()))
            if any(kind not in ("wrap", "mirror") for kind in sides.values()):
                record["neighbours"] = {side: kind for side, kind in sides.items() if kind not in ("wrap", "mirror")}
            layout = upscale(orig, args.esrgan, sides, textures)
            layout.save(os.path.join(work, "layout.png"))
            alpha = layout.getchannel("A")
            result = None
            texels = np.asarray(orig, np.float64)
            shown = texels[..., 3] > 0
            if t["texture"] in self.skip or t["lookup"] in self.skip:
                record["method"] = "upscale (skipped)"
                result = layout
            elif w <= SMALL or h <= SMALL:
                record["method"] = "upscale (small)"
                result = layout
            elif not shown.any() or texels[shown][:, :3].std(0).max() < 2:
                record["method"] = "upscale (flat)"  # blank or one colour: nothing to repaint
                result = layout
            else:
                orig.resize((w * 4, h * 4), Image.NEAREST).save(os.path.join(work, "original.png"))
                prompt = PROMPT.format(name=t["texture"], w=w, h=h,
                                       alpha=ALPHA_NOTE if alpha.getextrema() != (255, 255) else "")
                face = t.get("face") and args.face_rule  # opt in: selection entries marked "face": true
                if face:
                    prompt = prompt.replace("\nSave the final image", FACE_NOTE + "\nSave the final image", 1)
                for attempt in (1, 2):
                    if self.stop.is_set() and attempt == 1:
                        return None
                    text = prompt if attempt == 1 else prompt + RETRY_NOTE.format(
                        fails=", ".join(record["attempts"][-1]["fails"]))
                    candidate = os.path.join(work, "result.png")
                    if os.path.exists(candidate):
                        os.remove(candidate)
                    self.wait_for_backoff()
                    if self.stop.is_set() and attempt == 1:
                        return None
                    seconds, quota, usage, message = codex(work, text, args.model, args.effort, args.delete_threads)
                    made = os.path.exists(candidate)
                    filtered = not made and bool(message and FILTERED.search(message))
                    self.count_no_image(not made and not filtered)
                    info = {"attempt": attempt, "seconds": round(seconds), "quota": quota and quota[0],
                            "tokens": usage and {k: usage.get(k) for k in ("input_tokens", "output_tokens")}}
                    if quota is not None:
                        self.state["quota"], self.state["quota_resets_at"] = quota
                    if not made:
                        info["fails"] = ["filtered" if filtered else "no output"]
                        info["codex"] = message  # why it made nothing, as far as Codex said
                        record["attempts"].append(info)
                        if filtered:
                            break  # the filter refuses the same texture again
                        continue
                    image = Image.open(candidate).convert("RGB").resize((w * 4, h * 4), Image.LANCZOS)
                    image.putalpha(alpha)
                    info["drift"] = drift(orig, image)
                    info["fails"] = failures(info["drift"])
                    if face:
                        extra, face_fails = face_failures(orig, image)
                        info["drift"].update(extra)
                        info["fails"] += face_fails
                        if info["fails"] and args.keep_rejects:
                            # Keep the rejected face for review (its metrics are in state.json).
                            os.makedirs(os.path.join(self.dir, "rejects"), exist_ok=True)
                            image.save(os.path.join(self.dir, "rejects",
                                                    f"{t['lookup'].rsplit('.', 1)[0]}-a{attempt}.png"))
                    record["attempts"].append(info)
                    if not info["fails"]:
                        record["method"] = "repaint" if attempt == 1 else "repaint (retry)"
                        result = join_seams(image, layout, sides)
                        break
                if result is None and record["attempts"][-1]["fails"] == ["filtered"]:
                    record["method"] = "upscale (filtered)"
                    result = layout
                elif result is None and all(a["fails"] == ["no output"] for a in record["attempts"]):
                    # Codex never produced an image (a dropped connection, an outage): not
                    # a verdict on the texture, so leave it for the next run.
                    raise RuntimeError("Codex produced no image in any attempt")
                if result is None:
                    record["method"] = "upscale (fallback)"
                    result = layout
            result.save(os.path.join(self.dir, "out", t["lookup"]))
            record["status"] = "done"
        except Exception as e:  # one bad texture must not stop the run
            record["status"] = "error"
            record["error"] = repr(e)[:300]
        finally:
            shutil.rmtree(work, ignore_errors=True)
        return record

    def run(self):
        args = self.args
        with open(os.path.join(self.dir, "selection.json")) as f:
            selection = json.load(f)["textures"]
        if args.only:
            selection = [t for t in selection if t.get("area") == args.only]
        signal.signal(signal.SIGTERM, self.request_stop)
        while not self.stopping:
            probe = quota_probe()
            if probe is not None:
                self.state["quota"], self.state["quota_resets_at"] = probe
            if probe is not None and probe[0] >= args.quota_stop:
                # Already at the limit (other Codex work counts too): don't start a texture.
                self.state["paused"] = f"the weekly Codex quota is at {probe[0]}% (stop at {args.quota_stop}%)"
                self.log(f"PAUSED: {self.state['paused']}")
                hit_quota = True
            else:
                hit_quota = self.run_once(selection)
            if not hit_quota or not args.wait_for_reset or self.stopping:
                break
            resets_at = self.state.get("quota_resets_at")
            if not resets_at:
                break
            # Wait for the weekly window to roll over, then go on with the quota limit. OpenAI
            # sometimes resets everyone's quota early, so look again every --quota-check minutes.
            wake = resets_at + 300
            self.log(f"waiting for the Codex quota reset at {time.strftime('%Y-%m-%d %H:%M', time.localtime(resets_at))}"
                     f", checking every {args.quota_check:g} minutes for an early one")
            self.write_status(selection, finished=True,
                              waiting=time.strftime("%Y-%m-%d %H:%M", time.localtime(wake)))
            checked = time.time()
            while time.time() < wake and not self.stopping:
                time.sleep(min(60, max(1, wake - time.time())))
                if time.time() - checked >= args.quota_check * 60:
                    checked = time.time()
                    probe = quota_probe()
                    if probe is not None and probe[0] < args.quota_stop:
                        self.log(f"the Codex quota was reset early: {probe[0]}% now")
                        break
            if self.stopping:
                break
            self.stop.clear()
            self.state["quota"] = self.state["quota_peak"] = None
            if args.after_reset_stop is not None:
                args.quota_stop = args.after_reset_stop
        if self.stopping:
            self.log("stopped on request (SIGTERM)")
        self.status()
        self.write_status(selection, finished=True)

    def request_stop(self, signum, frame):
        """SIGTERM: schedule nothing more, let the Codex runs in progress finish, then exit."""
        self.stopping = True  # only flags here: the main thread may hold self.lock
        if not self.stop.is_set():
            self.stop.set()
            self.state["paused"] = "stop requested"

    def run_once(self, selection):
        """One pass over what's left; True when it stopped at the quota limit."""
        args = self.args
        todo = [t for t in selection if self.state["textures"].get(t["lookup"], {}).get("status") != "done"]
        os.makedirs(os.path.join(self.dir, "out"), exist_ok=True)
        self.state["paused"] = False
        self.log(f"run: {len(todo)} to do of {len(selection)}; {args.workers} workers; {args.model} {args.effort}; "
                 f"stop at {args.quota_stop}% of the weekly quota")
        count = 0
        hit_quota = False
        with concurrent.futures.ThreadPoolExecutor(args.workers) as pool:
            futures = {pool.submit(self.texture, t): t for t in todo}
            for future in concurrent.futures.as_completed(futures):
                t, record = futures[future], future.result()
                if record is None:
                    continue
                count += 1
                with self.lock:
                    self.state["textures"][t["lookup"]] = record
                    self.save()
                last = record["attempts"][-1] if record["attempts"] else {}
                self.log(f"{count}/{len(todo)} {t.get('area')} {t['texture']} {record['status']} "
                         f"{record.get('method', '')} ssim={last.get('drift', {}).get('ssim', '-')} "
                         f"fails={','.join(last.get('fails', [])) or '-'} quota={self.state['quota']}% "
                         f"{record.get('error', '')}")
                quota = self.state["quota"]
                if quota is not None:
                    peak = self.state.get("quota_peak") or quota
                    if args.after_reset_stop is not None and quota < peak - 20:
                        # The quota was reset (a weekly window or a one-off reset by OpenAI).
                        self.log(f"quota reset: {peak}% -> {quota}%; stop now at {args.after_reset_stop}%")
                        args.quota_stop = args.after_reset_stop
                        peak = quota
                    self.state["quota_peak"] = max(peak, quota)
                free = shutil.disk_usage(self.dir).free / (1 << 30)
                reason = None
                if quota is not None and quota >= args.quota_stop:
                    reason = f"the weekly Codex quota is at {quota}% (stop at {args.quota_stop}%)"
                    hit_quota = True
                elif free < args.disk_min:
                    reason = f"{free:.1f} GB free on the disk (stop under {args.disk_min} GB)"
                if reason and not self.stop.is_set():
                    self.stop.set()
                    self.state["paused"] = reason
                    self.save()
                    self.log(f"PAUSED: {reason}")
                self.write_status(selection)
        return hit_quota

    def write_status(self, selection, finished=False, waiting=None):
        """status.txt: a summary a later session can read without parsing the log."""
        areas = {}
        for t in selection:
            done = self.state["textures"].get(t["lookup"], {}).get("status") == "done"
            total, count = areas.get(t.get("area"), (0, 0))
            areas[t.get("area")] = (total + 1, count + done)
        records = list(self.state["textures"].values())
        methods = {}
        for r in records:
            key = r.get("method", r["status"]) if r["status"] == "done" else r["status"]
            methods[key] = methods.get(key, 0) + 1
        done = sum(count for _, count in areas.values())
        state = ("finished" if not self.state["paused"] else f"paused: {self.state['paused']}") if finished else \
            f"running (pid {os.getpid()})"
        if waiting:
            state += f"; resumes after the quota reset, about {waiting} (pid {os.getpid()})"
        lines = [f"updated {time.strftime('%Y-%m-%d %H:%M:%S')}: {state}",
                 f"done {done} of {len(selection)}; {methods}",
                 f"weekly Codex quota {self.state['quota']}%, stop at {self.args.quota_stop}%; "
                 f"{shutil.disk_usage(self.dir).free / (1 << 30):.1f} GB free",
                 "areas (done/total, in run order):"]
        lines += [f"  {area}: {count}/{total}" for area, (total, count) in areas.items()]
        tmp = os.path.join(self.dir, "status.txt.tmp")
        with open(tmp, "w") as f:
            f.write("\n".join(lines) + "\n")
        os.replace(tmp, os.path.join(self.dir, "status.txt"))

    def status(self):
        records = list(self.state["textures"].values())
        methods = {}
        for r in records:
            key = r.get("method", r["status"]) if r["status"] == "done" else r["status"]
            methods[key] = methods.get(key, 0) + 1
        seconds = [a["seconds"] for r in records for a in r["attempts"]]
        mean = round(sum(seconds) / len(seconds)) if seconds else 0
        self.log(f"status: {len(records)} recorded {methods}; {len(seconds)} Codex runs, mean {mean} s; "
                 f"quota {self.state['quota']}%; paused {self.state['paused']}")


def merge(out, dirs):
    chosen = {}  # lookup -> (dir, method)
    for d in dirs:
        with open(os.path.join(d, "state.json")) as f:
            records = json.load(f)["textures"]
        for lookup, record in records.items():
            method = record.get("method", "")
            if record["status"] == "done" and (lookup not in chosen or method.startswith("repaint")):
                chosen[lookup] = (d, method)
    os.makedirs(out, exist_ok=True)
    counts = {}
    for lookup, (d, method) in chosen.items():
        target = os.path.join(out, lookup)
        if os.path.lexists(target):
            os.remove(target)
        os.link(os.path.join(d, "out", lookup), target)
        key = f"{os.path.basename(os.path.normpath(d))}: {method}"
        counts[key] = counts.get(key, 0) + 1
    for key, count in sorted(counts.items()):
        print(f"{count:6} {key}")


def seams(pack_dir, index_path, esrgan, extracted=EXTRACTED, dry_run=False, report=None, only=None):
    """Redo the shared edges of a pack's textures that continue another texture of their
    model file (see neighbours). An image that is the plain upscale is made again from
    padding with its neighbours; any other (a repaint) is blended into that upscale toward
    the shared edges (join_seams). Each changed image is written as a new file in place of
    the pack's, never through the hard link a merged pack shares with its run folders and
    other packs. Returns the list of what it found."""
    with open(index_path) as f:
        index = json.load(f)
    unjoined = shared_atlases(index)
    present = set(os.listdir(pack_dir))
    files = {}
    for row in index:
        if row["lookup"] in present and (only is None or row["file"] in only):
            files.setdefault(row["file"], set()).add(row["lookup"])
    found, seen = [], set()
    for number, model_file in enumerate(sorted(files)):
        if not files[model_file] - seen:
            continue
        try:
            with open(os.path.join(extracted, model_file), "rb") as f:
                data = pack.aklz(f.read())
        except OSError:
            continue
        # Keyed by lookup, not name: a file can repeat a name with other pixels.
        textures = {}
        for name, _, fmt, _, w, h, texels in pack.textures_in_mld(data):
            if fmt in DECODERS:
                textures.setdefault(pack.lookup_name(fmt, w, h, pack.xxh64(texels)),
                                    (name, DECODERS[fmt](texels, w, h)))
        images = {lookup: image for lookup, (_, image) in textures.items()}
        profiles = {lookup: edge_profile(image) for lookup, image in images.items()}
        for lookup in sorted(files[model_file] - seen):
            if lookup not in images:
                continue
            scores = {}
            sides = neighbours(lookup, images, profiles, scores, unjoined)
            shared = {side: kind for side, kind in sides.items() if kind not in ("wrap", "mirror")}
            if not shared:
                continue
            seen.add(lookup)
            entry = {"file": model_file, "texture": textures[lookup][0], "lookup": lookup,
                     "neighbours": {side: {"texture": textures[kind][0], "lookup": kind, "difference": scores[side],
                                           "replaced": kind in present} for side, kind in shared.items()}}
            found.append(entry)
            path = os.path.join(pack_dir, lookup)
            current = Image.open(path).convert("RGBA")
            orig = images[lookup]
            if current.size != (4 * orig.width, 4 * orig.height):
                entry["skipped"] = f"pack image is {current.size[0]}x{current.size[1]}, not 4x"
                continue
            if dry_run:
                continue
            plain = upscale(orig, esrgan)
            joined = upscale(orig, esrgan, sides, images)
            was_upscale = np.abs(np.asarray(current, np.float64) - np.asarray(plain, np.float64)).mean() < 0.5
            entry["was"] = "upscale" if was_upscale else "repaint"
            result = joined if was_upscale else join_seams(current, joined, sides)
            tmp = path + ".seams.png"
            result.save(tmp)
            os.replace(tmp, path)  # a new file: the old one may be hard-linked elsewhere
            print(f"{model_file} {entry['texture']} {lookup}: {entry['was']}, "
                  + ", ".join(f"{side} {n['texture']}" for side, n in entry["neighbours"].items()), flush=True)
    if report:
        with open(report, "w") as f:
            json.dump(found, f, indent=1)
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("run", "status"):
        p = sub.add_parser(name)
        p.add_argument("--dir", required=True)
        p.add_argument("--extracted", default=EXTRACTED)
        p.add_argument("--esrgan", default=shutil.which("realesrgan-ncnn-vulkan"))
        p.add_argument("--workers", type=int, default=3)
        p.add_argument("--quota-stop", type=float, default=80)
        p.add_argument("--after-reset-stop", type=float,
                       help="when the quota drops by 20 points or more (a reset), stop at this percent from then on")
        p.add_argument("--disk-min", type=float, default=10, help="stop when less than this many GB are free")
        p.add_argument("--no-image-limit", type=int, default=6,
                       help="Codex runs in a row without an image before backing off")
        p.add_argument("--backoff", type=float, default=30, help="minutes to back off for")
        p.add_argument("--delete-threads", action="store_true",
                       help="after each Codex run, delete its thread (codex delete) from Codex's history")
        p.add_argument("--quota-check", type=float, default=60,
                       help="while waiting for a reset, minutes between quota checks (they cost no quota)")
        p.add_argument("--wait-for-reset", action="store_true",
                       help="at the quota limit, sleep until the weekly quota resets, then carry on")
        p.add_argument("--model", default="gpt-6.2-sol")
        p.add_argument("--effort", default="low")
        p.add_argument("--only")
        p.add_argument("--face-rule", action="store_true",
                       help="for selection entries marked \"face\": true, add the face rule to the prompt "
                            "and the stricter face check")
        p.add_argument("--face-gain-limit", type=float, default=FACE_LIMITS["contrast_gain"],
                       help="the face check's contrast_gain limit (Endymion chose 120 after the 2026-11-15 face redo)")
        p.add_argument("--keep-rejects", action="store_true",
                       help="with --face-rule, save each rejected face attempt under <dir>/rejects/")
        p.add_argument("--skip", action="append", help="texture name or lookup to keep at the upscale (repeatable)")
        p.add_argument("--index", help="pack.py index: textures in many model files (party atlases) are never joined")
    p = sub.add_parser("merge")
    p.add_argument("--out", required=True)
    p.add_argument("dirs", nargs="+", help="run folders, earliest first")
    p = sub.add_parser("seams")
    p.add_argument("--pack", required=True)
    p.add_argument("--index", required=True)
    p.add_argument("--extracted", default=EXTRACTED)
    p.add_argument("--esrgan", default=shutil.which("realesrgan-ncnn-vulkan"))
    p.add_argument("--dry-run", action="store_true", help="list the textures, change nothing")
    p.add_argument("--report", help="write what was found as JSON")
    p.add_argument("--file", action="append", help="only this model file (repeatable)")
    p = sub.add_parser("drift")
    p.add_argument("original")
    p.add_argument("candidate")
    args = parser.parse_args()
    if getattr(args, "face_gain_limit", None) is not None:
        FACE_GAIN_LIMIT[0] = args.face_gain_limit
    if args.command == "drift":
        print(json.dumps(drift(Image.open(args.original).convert("RGBA"), Image.open(args.candidate))))
    elif args.command == "run":
        Run(args).run()
    elif args.command == "merge":
        merge(args.out, args.dirs)
    elif args.command == "seams":
        found = seams(args.pack, args.index, args.esrgan, args.extracted, args.dry_run, args.report, args.file)
        print(f"{len(found)} textures share an edge with another texture of their model file")
    else:
        Run(args).status()


if __name__ == "__main__":
    main()
