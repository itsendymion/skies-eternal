"""Ruled lines on a lettered ground: find them in the 1x original, take them and the old
letters out of the ground, and paint the lines back straight at 4x.

The field menu's labels sit on parchment ruled with thin straight lines (the divider
between two rows of labels, the column lines beside them, the green underline under Exp.).
A lettering redraw that copies the ground around its new letters from the ground around the
old ones (text_redraw.transfer_colour's halo) carries a line beside a letter to wherever the
new letter's edge is the same distance away, so the line follows the letters' outlines and
wobbles (Endymion, 2026-11-26). With `ruled_lines` in a recipe, text_redraw's batch builds
the ground here instead: every line in the listed regions found (find), the lines and the
letters' texels filled from the parchment beside them at 1x (clean), the result upscaled as
the base is, and the lines painted on it straight, anti-aliased, in their own colour, width
and strength (paint). The trace then lays its letters over that ground (--ground).

    ruled_lines.py find <texture> --region x0,y0,x1,y1 ... [-o overlay.png]
    ruled_lines.py ground <recipes.json> <name> -o ground.png
"""
import argparse
import json
import sys

SCALE = 4
LUMA = (0.299, 0.587, 0.114)


def _luma(rgb):
    import numpy as np
    return rgb @ np.array(LUMA, dtype=np.float32)


def _candidates(lum, opaque):
    """Texels darker than the ground two and three texels above and below them (the
    lighter of the two on each side): the texels of a horizontal line one to three texels
    thick on a light ground, but not the edge of a letter or of a darker panel (strict).
    Where a letter lies on one side, darker than the line, that side counts as clear, so a
    line runs on beside a letter (loose); a span of loose texels alone is a letter's edge."""
    import numpy as np
    def sh(k):
        out = np.full_like(lum, np.nan)
        if k > 0:
            out[k:] = lum[:-k]
        else:
            out[:k] = lum[-k:]
        return out
    above = np.fmax(sh(2), sh(3))
    below = np.fmax(sh(-2), sh(-3))
    with np.errstate(invalid="ignore"):
        ok = (lum > 0.18) & opaque
        clear_a, clear_b = above - lum > 0.07, below - lum > 0.07
        light_a, light_b = above > 0.45, below > 0.45
        strict = ok & clear_a & clear_b & light_a & light_b
        ink_a, ink_b = above < lum - 0.1, below < lum - 0.1
        loose = ok & ((clear_a & light_a & ink_b) | (clear_b & light_b & ink_a))
    return strict, strict | loose


def _spans(strict, any_, max_gap, min_len, min_seed):
    """Runs of candidate texels in a row joined over gaps up to max_gap (a letter laid
    over the line hides it), kept when min_len long with min_seed strict texels."""
    xs = any_.nonzero()[0]
    if not len(xs):
        return []
    out, s, last = [], xs[0], xs[0]
    for x in xs[1:]:
        if x - last - 1 > max_gap:
            out.append((s, last + 1))
            s = x
        last = x
    out.append((s, last + 1))
    return [(a, b) for a, b in out if b - a >= min_len and strict[a:b].sum() >= min_seed]


def find(rgba, regions, min_len=16, max_gap=14, min_seed=6):
    """The ruled lines in the regions (texel boxes, each a panel: a line stops at its
    region's edge): a list of dicts with axis ('h' or 'v'), span [start, end) along the
    line in texels, rows [r0, r1] (columns for 'v') it covers, and after measure() its
    centre, width, colour and strength along it."""
    import numpy as np
    lum = _luma(rgba[..., :3])
    opaque = rgba[..., 3] > 0.99
    lines = []
    for axis in ("h", "v"):
        L = lum if axis == "h" else lum.T
        O = opaque if axis == "h" else opaque.T
        strict, any_ = _candidates(L, O)
        for x0, y0, x1, y1 in regions:
            if axis == "v":
                x0, y0, x1, y1 = y0, x0, y1, x1
            rows = {}
            for r in range(y0, y1):
                sp = [(a + x0, b + x0) for a, b in _spans(strict[r, x0:x1], any_[r, x0:x1], max_gap, min_len, min_seed)]
                if sp:
                    rows[r] = sp
            # adjacent rows whose spans overlap are one line a texel or two thick
            used = set()
            for r in sorted(rows):
                for sp in rows[r]:
                    if (r, sp) in used:
                        continue
                    used.add((r, sp))
                    a, b, r0, r1 = sp[0], sp[1], r, r
                    for r2 in (r + 1, r + 2):
                        nxt = [q for q in rows.get(r2, []) if (r2, q) not in used
                               and min(b, q[1]) - max(a, q[0]) >= 0.5 * min(b - a, q[1] - q[0])]
                        if not nxt:
                            break
                        q = nxt[0]
                        used.add((r2, q))
                        a, b, r1 = min(a, q[0]), max(b, q[1]), r2
                    lines.append({"axis": axis, "span": [int(a), int(b)], "rows": [int(r0), int(r1)]})
    for ln in lines:
        r0, r1 = ln["rows"]
        ln["row"] = (r0 + r1) // 2
    return lines


def _along(arr, line):
    """The texture seen with the line horizontal."""
    return arr if line["axis"] == "h" else arr.swapaxes(0, 1)


def measure(rgba, line, letters):
    """The line's cross profile, from its core row and the row either side (its soft edge):
    its colour (the strongest row's, where letters leave it clear), its centre and width in
    texels (each row's coverage of that colour over the ground two and three rows out,
    summed), and its strength along the span, 0..1: evened over a few texels so the
    parchment's grain doesn't make it uneven, but as measured in the two texels at each end
    (a fade). Where letters (a boolean texel mask) lie over the line the strength is taken
    from either side; where they lie only beside it, the ground from the other side."""
    import numpy as np
    from scipy import ndimage
    A = _along(rgba, line)
    I = _along(letters, line)
    a, b = line["span"]
    r = line["row"]
    H = A.shape[0]
    lo, hi = max(0, r - 1), min(H - 1, r + 1)
    rgb = A[..., :3]
    sides = [k for k in (r - 3, r - 2, r + 2, r + 3) if 0 <= k < H]
    srgb = np.stack([rgb[k, a:b] for k in sides])                    # (s, n, 3)
    sok = ~np.stack([I[k, a:b] for k in sides])
    ground = (srgb * sok[..., None]).sum(axis=0) / np.maximum(sok.sum(axis=0), 1)[:, None]
    rows = rgb[lo:hi + 1, a:b]                                         # (3, n, 3)
    covered = I[lo:hi + 1, a:b].any(axis=0) | ~sok.any(axis=0)
    gl, rl = _luma(ground), _luma(rows)
    dev = gl[None] - rl                                                # each row's darkening
    clear = ~covered
    if clear.sum() < 3:
        clear = np.ones_like(clear)
    core = rows[r - lo]
    colour = np.median(core[clear], axis=0)
    depth = np.maximum(gl - _luma(colour), 0.05)
    cov = np.clip(dev / depth[None], 0, 1.2)                           # each row's coverage
    cov[cov < 0.12] = 0                                                # grain, not line
    total = cov.sum(axis=0)
    idx = np.arange(lo, hi + 1, dtype=np.float32)[:, None] + 0.5
    centre_t = (cov * idx).sum(axis=0) / np.maximum(total, 1e-6)
    good = clear & (total > 0.3)
    if not good.any():
        good = total > 0.3
    centre = float(np.median(centre_t[good])) if good.any() else r + 0.5
    width = float(np.median(total[good])) if good.any() else 1.0
    strength = np.clip(total / max(width, 1e-6), 0, 1.0)
    xs = np.arange(b - a)
    if clear.any() and not clear.all():
        strength = np.interp(xs, xs[clear], strength[clear])
    ends = np.zeros_like(strength, bool)
    ends[:2] = ends[-2:] = True
    mid = float(np.median(strength[~ends])) if (~ends).any() else float(np.median(strength))
    even = ndimage.gaussian_filter1d(np.clip(strength, mid * 0.85, 1.0), 2.0, mode="nearest")
    strength = np.where(ends, np.minimum(strength, even), even)
    line.update(colour=[float(v) for v in colour], centre=centre, width=width,
                strength=[round(float(v), 3) for v in strength], clean=[int(lo), int(hi)])
    return line


def clean(rgba, lines, letters):
    """The original at 1x with its lines taken out: each line's rows (its core and soft
    edge) filled by blending the ground beside them across the band (from one side where
    a letter lies on the other), with the grain of the texels the same distance outside
    it (none next to a letter). Returns the image and the texels with letters on both
    sides, left for inpainting."""
    import numpy as np
    out = rgba.copy()
    unknown = np.zeros(rgba.shape[:2], bool)
    for ln in lines:
        A = _along(out, ln)
        I = _along(letters, ln)
        U = _along(unknown, ln)
        a, b = ln["span"]
        lo, hi = ln["clean"]
        H = A.shape[0]
        top, bot = max(0, lo - 1), min(H - 1, hi + 1)
        tok, bok = ~I[top, a:b, None], ~I[bot, a:b, None]
        n = hi - lo + 1
        for k, r in enumerate(range(lo, hi + 1)):
            t = (k + 1) / (n + 1)
            wt, wb = (1 - t) * tok, t * bok
            base = (wt * A[top, a:b, :3] + wb * A[bot, a:b, :3]) / np.maximum(wt + wb, 1e-6)
            src = top - (r - lo) - 1 if t <= 0.5 else bot + (hi - r) + 1
            src = min(max(src, 1), H - 2)
            nb = 0.5 * (A[src - 1, a:b, :3] + A[src + 1, a:b, :3])
            near = I[src - 1:src + 2, a:b].any(axis=0)
            grain = np.where(near[:, None], 0, A[src, a:b, :3] - nb)
            A[r, a:b, :3] = np.clip(base + 0.5 * grain, 0, 1)
            U[r, a:b] |= ~(tok | bok)[:, 0]
    return out, unknown


def paint(img4, lines, s=SCALE):
    """The lines painted on a 4x image: a band of the line's width about its centre, its
    edges anti-aliased by exact pixel coverage, in its colour, at its strength along it."""
    import numpy as np
    for ln in lines:
        A = _along(img4, ln)
        a, b = ln["span"]
        c, w = ln["centre"] * s, ln["width"] * s
        p0, p1 = int(np.floor(c - w / 2)), int(np.ceil(c + w / 2))
        px = np.arange(p0, p1)
        cov = np.clip(np.minimum(px + 1, c + w / 2) - np.maximum(px, c - w / 2), 0, 1)
        along = np.repeat(np.asarray(ln["strength"], np.float32), s)
        alpha = cov[:, None] * along[None]
        seg = A[p0:p1, a * s:b * s]
        col = np.asarray(ln["colour"], np.float32)
        seg[..., :3] = seg[..., :3] * (1 - alpha[..., None]) + col * alpha[..., None]
    return img4


def _mask(rgba, kind):
    import os
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from text_redraw import mask_of
    return mask_of(rgba, kind)


def _within(m, rects):
    import numpy as np
    keep = np.zeros_like(m)
    for x0, y0, x1, y1 in rects:
        keep[y0:y1, x0:x1] = True
    return m & keep


def parse_lines(spec):
    """Recipe lines: ["h", row, x0, x1] (a line on texel row `row` from column x0 to x1,
    exclusive) or ["v", column, y0, y1]."""
    return [{"axis": a, "row": int(r), "span": [int(s0), int(s1)]} for a, r, s0, s1 in spec]


def ground(rgba, spec, kind, boxes, log=None):
    """The 4x ground a lettering redraw lays its letters on (spec: the recipe's
    ruled_lines, {"regions": [...], "lines": [...]}): the original with its ruled lines
    and, in the parts' boxes within the regions, its letters taken out (the letters by
    inpainting), upscaled bilinearly as the base is, and the lines painted back straight.
    Returns (ground, lines)."""
    import cv2
    import numpy as np
    from scipy import ndimage
    regions = spec["regions"]
    lines = parse_lines(spec["lines"])
    # the letters' bodies (half covered and over, grown a texel): a line's own texels
    # stay under half the mask, so they are not taken for letters
    letters = _within(ndimage.binary_dilation(_mask(rgba, kind) > 0.5, iterations=1), regions)
    for ln in lines:
        measure(rgba, ln, letters)
    flat, unknown = clean(rgba, lines, letters)
    # the letters, found again with the lines gone: everything the mask touches, grown a texel
    ink = np.zeros(letters.shape, bool)
    cov = _mask(flat, kind)
    for x0, y0, x1, y1 in boxes:
        ink[y0:y1, x0:x1] = cov[y0:y1, x0:x1] > 0.05
    ink = _within(ndimage.binary_dilation(ink, iterations=1), regions) | unknown
    if ink.any():
        rgb8 = (flat[..., :3] * 255 + 0.5).astype(np.uint8)
        rgb8 = cv2.inpaint(rgb8, ink.astype(np.uint8), 2, cv2.INPAINT_TELEA)
        flat[..., :3] = np.where(ink[..., None], rgb8.astype(np.float32) / 255, flat[..., :3])
    h, w = rgba.shape[:2]
    g = cv2.resize(flat, (w * SCALE, h * SCALE), interpolation=cv2.INTER_LINEAR)
    paint(g, lines)
    if log:
        for ln in lines:
            st = ln["strength"]
            log(f"line {ln['axis']} {ln['row']} {ln['span'][0]}..{ln['span'][1]}: centre {ln['centre']:.2f} "
                f"width {ln['width']:.2f} colour #{''.join(f'{int(v * 255 + 0.5):02x}' for v in ln['colour'])} "
                f"strength {min(st):.2f}..{max(st):.2f}")
    return np.clip(g, 0, 1), lines


def command_find(args):
    """Candidates for a recipe's line list: each long, thin, darker run in the regions,
    printed as ["h", row, x0, x1] with its measured profile. It also picks up letters'
    edges and panel frames: look at the overlay and keep the ruled lines."""
    import numpy as np
    from PIL import Image, ImageDraw
    from scipy import ndimage
    sys.path.insert(0, __import__("os").path.dirname(__file__))
    from text_redraw import load_rgba, parse_box
    rgba = load_rgba(args.texture)
    regions = [parse_box(r) for r in args.region]
    lines = find(rgba, regions)
    letters = _within(ndimage.binary_dilation(_mask(rgba, args.mask) > 0.5, iterations=1), regions)
    for ln in lines:
        measure(rgba, ln, letters)
        print(json.dumps([ln["axis"], ln["row"], *ln["span"]]),
              f"centre {ln['centre']:.2f} width {ln['width']:.2f} "
              f"#{''.join(f'{int(v * 255 + 0.5):02x}' for v in ln['colour'])}")
    if args.output:
        img = Image.fromarray((rgba[..., :3] * 255).astype(np.uint8)).convert("RGB")
        img = img.resize((img.width * 2, img.height * 2), Image.NEAREST)
        d = ImageDraw.Draw(img)
        for ln in lines:
            c = ln["centre"] * 2
            a, b = (v * 2 for v in ln["span"])
            d.line([(a, c), (b, c)] if ln["axis"] == "h" else [(c, a), (c, b)],
                   fill=(255, 0, 0) if ln["axis"] == "h" else (0, 0, 255))
        for r in regions:
            d.rectangle([v * 2 for v in r], outline=(0, 200, 0))
        img.save(args.output)


def command_ground(args):
    """The ground a recipe texture's ruled_lines give, written as a 4x PNG, with the
    lines' measured profiles printed."""
    sys.path.insert(0, __import__("os").path.dirname(__file__))
    from text_redraw import load_rgba, save_rgba
    with open(args.recipes) as f:
        spec = json.load(f)
    e = next(t for t in spec["textures"] if t.get("name") == args.name or t["lookup"] == args.name)
    import os
    rgba = load_rgba(os.path.join(os.path.dirname(os.path.abspath(args.recipes)), spec.get("originals", "orig"), e["lookup"]))
    g, _ = ground(rgba, e["ruled_lines"], e.get("mask", "auto"), [p["box"] for p in e["parts"]], log=print)
    save_rgba(args.output, g)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("find", help="candidate ruled lines in regions of a texture, with an overlay")
    p.add_argument("texture")
    p.add_argument("--region", action="append", required=True, help="x0,y0,x1,y1 in texels")
    p.add_argument("--mask", default="dark:0.3", help="the letters' mask (letters beside a line hide it)")
    p.add_argument("-o", "--output", help="the texture at 2x with the lines drawn (red rows, blue columns)")
    p.set_defaults(func=command_find)
    p = sub.add_parser("ground", help="write the ground a recipe texture's ruled_lines give")
    p.add_argument("recipes")
    p.add_argument("name", help="the texture's name or lookup in the recipe")
    p.add_argument("-o", "--output", required=True)
    p.set_defaults(func=command_ground)
    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
