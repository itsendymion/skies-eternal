#!/usr/bin/env python3
"""Find letters a 4x lettering redraw runs together, or breaks or bites into, where the 1x
original keeps them clean.

    letter_gaps.py tags  --orig DIR --redraws DIR --names NAMES.json [-o report.json] [--sheet flagged.png]
    letter_gaps.py recipe <recipes.json> --redraws DIR [-o report.json] [--sheet flagged.png]
    letter_gaps.py font  <strip.json> --strip-image STRIP.png --redraws DIR [-o report.json] [--pairs]

Each word (an enemy name tag's name strip, a recipe texture's redrawn boxes, a font glyph or
two glyphs set side by side) is compared as coverage: the original's at 1x (cut at half), the
redraw's at 4x (cut at half). The original's ink falls into connected pieces, its letters
(an i's dot is a piece of its own; letters the original's design joins are one piece); every
4x pixel belongs to the nearest piece, except that a piece of the redraw's ink covering one of
the original's is wholly that letter (one drawn a pixel or two off its place is not split by the
midline to its neighbour). Flagged:

- touching: one piece of the redraw's ink covers two of the original's pieces that stand
  apart there (or a faint bridge, coverage over a quarter, joins them), so the letters read
  as one (Guard's a and r, Sentry's r and y joined by the r's arm);
- close: two of the original's pieces a texel or more apart whose redrawn ink comes within
  --gap texels (default 1): the game draws the 4x tag at about 3.3 pixels a texel at
  1920x1440, so a one-texel gap is three pixels, which the filtering and the crisp edges
  make read as touching (Zivilyn Bane's B and a, 2026-11-25);
- broken: one of the original's pieces drawn as two or more pieces of real size (a stroke
  lost);
- notch: a speck or bite clear of ink in the redraw (filled by closing its ink by half a
  texel, or a hole inside it), where the original is solid well inside a letter (more than
  --notch-depth texels from its edge, default 0.6): the dark bite where Zivilyn Bane's B
  and a run together, the slit between Mage Warden's g and e; not a sliver a pixel or two
  thick along open space (a light redraw's counter a little larger than the original's),
  nor the tip of an acute corner inside a letter (an M's crotch);
- fragmented: the original's letters fall into half as many pieces again as the redraw's
  (thin or small lettering, where a piece is a stroke, not a letter): the pair flags are
  dropped and the word is listed to be looked at by eye;
- count: with the word's text known, the redraw's pieces against the number its characters
  give (i and j two, : ; ! % " two or three); reported, and flagged only when the redraw has
  fewer pieces than both the text and the original.

Needs numpy, scipy and Pillow. See docs/texture-packs.md, "Letters that touch".
"""

import argparse
import json
import os
import sys

SCALE = 4
# connected pieces each character draws in a plain face (default 1)
PIECES = {" ": 0, "i": 2, "j": 2, ":": 2, ";": 2, "!": 2, "?": 2, "\"": 2, "%": 3, "=": 2, "…": 3}


def expected_pieces(text):
    return sum(PIECES.get(c, 1) for c in text)


def load_rgba(path):
    import numpy as np
    from PIL import Image
    return np.asarray(Image.open(path).convert("RGBA"), dtype=np.float32) / 255.0


def alpha_of(rgba):
    return rgba[..., 3]


def _labels(mask, diagonal=True):
    import numpy as np
    from scipy import ndimage
    lab, n = ndimage.label(mask, structure=np.ones((3, 3), int) if diagonal else None)
    return lab, n


def _gap(mask_a, mask_b):
    """Distance from the nearest ink of a to the nearest ink of b, edge to edge, in pixels of
    the masks (0: they touch, 8-connected)."""
    import numpy as np
    from scipy import ndimage
    if not mask_a.any() or not mask_b.any():
        return float("inf")
    d = ndimage.distance_transform_edt(~mask_a)
    return max(0.0, float(d[mask_b].min()) - 1.0)


def analyse(orig, redraw, text=None, gap=1.0, notch_depth=0.6, min_piece=1, solid=0.7, cells=None, s=SCALE):
    """Compare a word's original coverage (1x, h x w) with its redraw (s x). Returns
    {"pieces": .., "flags": [...]}; each flag has a kind, the x range in original texels and
    a note."""
    import numpy as np
    from scipy import ndimage
    h, w = orig.shape
    # the original's letters: texels at least `solid` covered, joined only edge to edge (two
    # letters meeting at a corner, or through a half-covered texel, read apart once filtered)
    o = orig >= solid
    olab, on = _labels(o, diagonal=False)
    sizes = ndimage.sum(np.ones_like(olab), olab, range(1, on + 1)) if on else []
    keep = [i + 1 for i, a in enumerate(sizes) if a >= min_piece]
    r = redraw[:h * s, :w * s] >= 0.5
    soft = redraw[:h * s, :w * s] >= 0.25
    flags = []
    out = {"pieces_original": len(keep), "flags": flags}
    if not keep:
        return out
    # every 4x pixel's nearest original piece
    seeds = np.zeros((h * s, w * s), np.int32)
    up = np.kron(olab, np.ones((s, s), np.int32))
    for i in keep:
        seeds[up == i] = i
    _, (iy, ix) = ndimage.distance_transform_edt(seeds == 0, return_indices=True)
    owner = seeds[iy, ix]
    rlab, rn = _labels(r)
    rsizes = ndimage.sum(np.ones_like(rlab), rlab, range(1, rn + 1)) if rn else []
    real = [j + 1 for j, a in enumerate(rsizes) if a >= 0.5 * s * s]  # specks under half a texel left out
    out["pieces_redraw"] = len(real)
    if text is not None:
        out["text"] = text
        out["pieces_text"] = expected_pieces(text)

    def xr(m):  # a mask's x range in original texels (m at 1x, or at s x)
        k = s if m.shape[1] > w else 1
        xs = np.nonzero(m.any(axis=0))[0]
        return [round(float(xs.min()) / k, 2), round(float(xs.max() + 1) / k, 2)] if len(xs) else None
    piece = {i: olab == i for i in keep}

    def piece_any(i):
        return piece[i].any(axis=0)
    ogap = {}

    span = {}
    for i in keep:
        xs = np.nonzero(piece_any(i))[0]
        span[i] = (int(xs.min()), int(xs.max()) + 1)

    def cell(i):
        mid = sum(span[i]) / 2
        return next((k for k, (c0, c1) in enumerate(cells) if c0 <= mid < c1), -1)

    def distinct(a, b):
        """Pieces of two letters: side by side (overlapping in x by at most a quarter of the
        narrower one: the strokes of a w or the bowl and stem of a dim letter overlap more),
        and in two cells when the word is cells (the font)."""
        if cells is not None and cell(a) == cell(b):
            return False
        (a0, a1), (b0, b1) = span[a], span[b]
        return max(0, min(a1, b1) - max(a0, b0)) <= 0.25 * min(a1 - a0, b1 - b0)

    def gap_o(a, b):
        k = (min(a, b), max(a, b))
        if k not in ogap:
            ogap[k] = _gap(piece[a], piece[b])
        return ogap[k]
    # which original pieces each redraw piece covers: a third of the piece's own texels (or
    # two texels' worth), so a letter drawn a little wide into its neighbour's half doesn't count
    cover = {}
    area = {i: int((up == i).sum()) for i in keep}
    for j in real:
        ids, counts = np.unique(up[rlab == j], return_counts=True)
        cover[j] = [int(i) for i, c in zip(ids, counts) if i in area and c >= min(area[i] / 3, 2 * s * s)]
    seen = set()
    for j, ids in cover.items():
        for x in range(len(ids)):
            for y in range(x + 1, len(ids)):
                a, b = ids[x], ids[y]
                g = gap_o(a, b)
                if g >= 1.0 and (a, b) not in seen and distinct(a, b):
                    seen.add((a, b))
                    flags.append({"kind": "touching", "x": xr(piece[a] | piece[b]),
                                  "note": f"original gap {g:.1f} texels, redraw joins them"})
    # faint bridges: separate at half coverage, joined at a quarter
    slab, _ = _labels(soft)
    by_soft = {}
    for j in real:
        sid = int(np.bincount(slab[rlab == j]).argmax())
        by_soft.setdefault(sid, []).append(j)
    for sid, js in by_soft.items():
        if len(js) < 2:
            continue
        ids = sorted({i for j in js for i in cover[j]})
        for x in range(len(ids)):
            for y in range(x + 1, len(ids)):
                a, b = ids[x], ids[y]
                if gap_o(a, b) >= 1.0 and (a, b) not in seen and distinct(a, b) and not any(a in cover[j] and b in cover[j] for j in js):
                    seen.add((a, b))
                    flags.append({"kind": "touching", "x": xr(piece[a] | piece[b]),
                                  "note": f"original gap {gap_o(a, b):.1f} texels, a faint bridge joins them"})
    # close: neighbouring pieces whose redrawn ink comes within the gap. A redrawn piece that
    # covers one original piece is that letter's whole, even where it reaches past the midline
    # to its neighbour (a letter drawn or spaced a pixel or two off the original's place);
    # only ink covering two pieces, or none, is split by the nearest piece
    assign = owner.copy()
    for j in real:
        if len(cover[j]) == 1:
            assign[rlab == j] = cover[j][0]
    mine = {i: r & (assign == i) for i in keep}
    near = ndimage.binary_dilation
    for a in keep:
        grown = near(piece[a], np.ones((3, 3), bool), iterations=3)
        for b in keep:
            if b <= a or not (grown & piece[b]).any() or (a, b) in seen:
                continue
            g = gap_o(a, b)
            if g < 1.0 or not distinct(a, b):
                continue
            gr = _gap(mine[a], mine[b]) / s
            if gr <= gap:
                seen.add((a, b))
                flags.append({"kind": "close", "x": xr(piece[a] | piece[b]),
                              "note": f"original gap {g:.1f} texels, redraw {gr:.2f}"})
    # broken: an original piece drawn as several real pieces
    for i in keep:
        parts = [j for j in real if i in cover[j] and len(cover[j]) == 1]
        if len(parts) >= 2 and piece[i].sum() >= 3:
            flags.append({"kind": "broken", "x": xr(piece[i]), "note": f"one piece drawn as {len(parts)}"})
    # notches: a speck or a bite clear of ink in the redraw's own shape (what closing it by
    # half a texel fills: a lighter or narrower letter than the original is no notch), where
    # the original's letter is solid
    smooth = np.clip(ndimage.zoom(orig, s, order=1), 0, 1)[:h * s, :w * s]
    inside = ndimage.distance_transform_edt(smooth >= 0.5) >= notch_depth * s
    disk = ndimage.distance_transform_edt(np.pad([[0]], s // 2, constant_values=1)) <= s / 2
    closed = ndimage.binary_closing(np.pad(r, s), structure=disk)[s:-s, s:-s]
    # enclosed clear regions; one that takes in a clear texel of the original is a counter
    # the original has too (drawn larger by a lighter redraw: a D's or q's bowl), no speck
    enclosed, _ = _labels(ndimage.binary_fill_holes(r) & ~soft)
    has_counter = np.unique(enclosed[(smooth < 0.5) & (enclosed > 0)])
    specks = (enclosed > 0) & ~np.isin(enclosed, has_counter)
    hole = ((closed & ~soft & ~np.isin(enclosed, has_counter[has_counter > 0])) | specks) & inside
    hl, hn = _labels(hole)
    for k in range(1, hn + 1):
        m = hl == k
        if m.sum() < 0.5 * s * s:
            continue
        # a sliver a pixel or two thick lying along open space (a counter larger than the bold
        # original's, in the square-ended light redraw's B, A and o, 2026-11-25) is the closing
        # smoothing the 4x pixel steps of its edge; a slit (Mage's g and e) is shut on both
        # sides, and a bite or speck is over half a texel across. The closing also fills the
        # tip of an acute corner inside a letter (an M's crotch, which the bold original fills
        # at 1x): thin and no longer than two and a half texels, against a slit's letter height
        thin = ndimage.distance_transform_edt(np.pad(m, 1)).max() <= s / 2
        open_rim = ndimage.binary_dilation(m, np.ones((3, 3), bool)) & ~soft & ~closed
        ys, xs = np.nonzero(m)
        corner = thin and max(ys.max() - ys.min(), xs.max() - xs.min()) + 1 <= 2.5 * s
        if not (thin and open_rim.sum() >= 0.5 * m.sum()) and not corner:
            flags.append({"kind": "notch", "x": xr(m), "note": f"{int(m.sum())} pixels clear inside a solid letter"})
    if len(keep) > 1.5 * max(len(real), 1) and (text is None or len(keep) > 1.5 * out["pieces_text"]):
        # thin or small lettering whose letters fall apart at 1x (the staff roll's 10-texel
        # serif): its pieces are strokes, not letters, so the pairs say nothing
        flags[:] = [f for f in flags if f["kind"] not in ("touching", "close")]
        flags.append({"kind": "fragmented", "x": None,
                      "note": f"the original's letters fall into {len(keep)} pieces, the redraw's into {len(real)}: "
                              "look at it by eye"})
    if text is not None and len(real) < min(out["pieces_text"], len(keep)):
        flags.append({"kind": "count", "x": None,
                      "note": f"{len(real)} pieces, the text gives {out['pieces_text']}, the original {len(keep)}"})
    return out


# --- the sources ----------------------------------------------------------------------

def tag_strip(img, s=1):
    """An enemy name tag's name as the game sets it: row 32-48, then row 48-64's left half."""
    import numpy as np
    return np.concatenate([img[32 * s:48 * s, 0:64 * s], img[48 * s:64 * s, 0:32 * s]], 1)


def words_tags(args):
    with open(args.names) as f:
        names = json.load(f)
    for lookup, text in sorted(names.items(), key=lambda kv: kv[1]):
        o, r = os.path.join(args.orig, lookup), os.path.join(args.redraws, lookup)
        if not (os.path.exists(o) and os.path.exists(r)):
            continue
        orig, red = load_rgba(o), load_rgba(r)
        k = red.shape[0] // orig.shape[0]
        yield {"lookup": lookup, "text": text}, alpha_of(tag_strip(orig)), alpha_of(tag_strip(red, k)), text, None


def words_recipe(args):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import text_redraw
    with open(args.recipes) as f:
        spec = json.load(f)
    root = os.path.dirname(os.path.abspath(args.recipes))
    originals = os.path.join(root, spec.get("originals", "orig"))
    for e in spec["textures"]:
        path = os.path.join(originals, e["lookup"])
        red = os.path.join(args.redraws, e["lookup"])
        if not e.get("parts") or not os.path.exists(path) or not os.path.exists(red):
            continue
        rgba, new = load_rgba(path), load_rgba(red)
        kind = text_redraw.resolve_mask(rgba, e.get("mask", "auto"))
        o = text_redraw.mask_of(rgba, kind)
        n = text_redraw.mask_of(new, kind)
        for p in e["parts"]:
            x0, y0, x1, y1 = p["box"]
            yield ({"lookup": e["lookup"], "name": e.get("name"), "box": p["box"]}, o[y0:y1, x0:x1],
                   n[y0 * SCALE:y1 * SCALE, x0 * SCALE:x1 * SCALE], None, None)


def words_font(args):
    import numpy as np
    with open(args.strip) as f:
        spec = json.load(f)
    strip = alpha_of(load_rgba(args.strip_image))
    cells = []
    for slot in spec["slots"]:
        path = os.path.join(args.redraws, slot["name"])
        if not os.path.exists(path):
            continue
        red = load_rgba(path)[..., 3]
        for k, (x0, y0, x1, y1) in enumerate(slot["cells"]):
            ch = slot["chars"][k] if k < len(slot["chars"]) else "?"
            lx = x0 - slot["x"]
            cells.append((ch, strip[y0:y1, x0:x1], red[y0 * SCALE:y1 * SCALE, lx * SCALE:(lx + x1 - x0) * SCALE]))
    for ch, o, r in cells:
        yield {"chars": ch}, o, r, ch, [(0, o.shape[1])]
    if args.pairs:  # every two characters side by side, as the monospaced text sets them
        for a, oa, ra in cells:
            for b, ob, rb in cells:
                if a.strip() and b.strip():
                    yield ({"chars": a + b}, np.concatenate([oa, ob], 1), np.concatenate([ra, rb], 1), a + b,
                           [(0, oa.shape[1]), (oa.shape[1], oa.shape[1] + ob.shape[1])])


# --- report ---------------------------------------------------------------------------

def draw_sheet(path, flagged, scale=2):
    """Each flagged word: the original nearest-neighbour above the redraw, at the redraw's
    scale times scale/4, flagged x ranges marked in red under both."""
    import numpy as np
    from PIL import Image, ImageDraw
    rows = []
    for rec, o, r in flagged:
        h, w = o.shape
        top = np.kron(o, np.ones((SCALE, SCALE)))
        both = np.concatenate([top, np.zeros((6, w * SCALE)), r[:h * SCALE, :w * SCALE], np.zeros((6, w * SCALE))], 0)
        im = Image.fromarray((np.clip(both, 0, 1) * 255).astype(np.uint8)).convert("RGB")
        d = ImageDraw.Draw(im)
        for f in rec["flags"]:
            if f["x"]:
                a, b = f["x"][0] * SCALE, f["x"][1] * SCALE
                for y in (h * SCALE + 1, im.height - 4):
                    d.rectangle([a, y, b, y + 2], fill=(255, 40, 40))
        rows.append(im.resize((im.width * scale // 2, im.height * scale // 2), Image.LANCZOS))
    if not rows:
        return
    sheet = Image.new("RGB", (max(i.width for i in rows) + 8, sum(i.height + 6 for i in rows) + 2), (40, 28, 20))
    y = 4
    for im in rows:
        sheet.paste(im, (4, y))
        y += im.height + 6
    sheet.save(path)


def run(args, words):
    results, flagged, total = [], [], 0
    for rec, o, r, text, cells in words:
        total += 1
        res = analyse(o, r, text, gap=args.gap, notch_depth=args.notch_depth, cells=cells)
        rec.update(res)
        results.append(rec)
        if res["flags"]:
            flagged.append((rec, o, r))
    kinds = {}
    for rec, _, _ in flagged:
        for f in rec["flags"]:
            kinds[f["kind"]] = kinds.get(f["kind"], 0) + 1
        label = rec.get("text") or rec.get("chars") or rec.get("name") or rec["lookup"]
        print(f"{label}: " + "; ".join(f"{f['kind']} at {f['x']} ({f['note']})" for f in rec["flags"]))
    print(f"{len(flagged)} of {total} words flagged: " + ", ".join(f"{v} {k}" for k, v in sorted(kinds.items())))
    if args.output:
        with open(args.output, "w") as f:
            json.dump({"words": total, "flagged": len(flagged), "kinds": kinds, "results": results}, f, indent=1,
                      ensure_ascii=False)
    if args.sheet:
        draw_sheet(args.sheet, flagged)
    return 1 if flagged and args.strict else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="command", required=True)

    def common(p):
        p.add_argument("-o", "--output", help="the report, JSON")
        p.add_argument("--sheet", help="a PNG of the flagged words, original over redraw, flags in red")
        p.add_argument("--gap", type=float, default=1.0, help="close: flag a redrawn gap of this many texels or less (default 1)")
        p.add_argument("--notch-depth", type=float, default=0.6,
                       help="notch: how far inside the original's letter, in texels (default 0.6)")
        p.add_argument("--strict", action="store_true", help="exit 1 when anything is flagged")
    p = sub.add_parser("tags", help="enemy name tags: each tag's name strip")
    p.add_argument("--orig", required=True, help="folder of the 1x tag textures")
    p.add_argument("--redraws", required=True, help="folder of the 4x redraws, same names")
    p.add_argument("--names", required=True, help="JSON {lookup: name text}")
    common(p)
    p.set_defaults(words=words_tags)
    p = sub.add_parser("recipe", help="a text_redraw.py batch recipe: each part's box, in its mask")
    p.add_argument("recipes")
    p.add_argument("--redraws", required=True, help="the batch's output folder")
    common(p)
    p.set_defaults(words=words_recipe)
    p = sub.add_parser("font", help="font.py strip glyphs: each cell, and with --pairs every two side by side")
    p.add_argument("strip", help="font.py strip's strip.json")
    p.add_argument("--strip-image", required=True, help="the 1x strip PNG")
    p.add_argument("--redraws", required=True, help="folder of the 96x96 glyph textures (font.py split)")
    p.add_argument("--pairs", action="store_true", help="also every two characters side by side")
    common(p)
    p.set_defaults(words=words_font)
    args = ap.parse_args(argv)
    return run(args, args.words(args))


if __name__ == "__main__":
    sys.exit(main())
