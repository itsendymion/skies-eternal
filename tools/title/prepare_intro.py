#!/usr/bin/env python3
"""Cut the Eternal logo into the pieces the boot intro's fly-in animates (docs/title-logo.md).

    tools/title/prepare_intro.py [--check]

Reads assets/title/eternal-logo.png (made by prepare_logo.py from the master) and
writes, under assets/title/intro/:

  pieces.png       an atlas of the pieces: the logo's pixels split among the
                   intro's 14 animated parts (S K I E S OF A R C A D I A, then
                   "Eternal" with the wing), each in its own cell
  flight.png       the pieces' alpha while they fly in (grey, same cells): each piece
                   alone, fading out softly inside its cuts instead of running on
                   into its neighbours' art (intro_logo.cpp swaps in pieces.png as a
                   letter lands)
  silhouettes.png  the same atlas in white over the art (the outline strokes and the
                   faces, light or dark blue, not the dark glow), for each letter's white flash
  edges.png        the logo's white outline strokes, cut the same way and tinted, for
                   the light trails behind the letters
  outline.png      the whole logo's outline strokes, tinted, for the light trail of the
                   logo as a whole (stretched to 2:1)
  mask.png         the closing flash: the art, grown a little, framed by the margin the flash
                   quad has round the logo quad
and src/features/logo/intro_logo_pieces.h, each piece's rectangle in the logo (0-1) and
its cell in the atlases (0-1).

Each pixel of the logo goes to one piece, so the pieces put back together are the logo
exactly, and the cuts run between the glyphs rather than across them. The glyphs' black
rims are given to the piece whose seed boxes (below) reach them first through the art
(a geodesic flood that crosses dark lines and glow only at a cost), and every other
pixel goes to the piece of its nearest rim: the faces and strokes inside a glyph to its
own, the light halo between two glyphs split down its middle. --check rebuilds in memory
and fails if the committed files differ.
"""
import io
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prepare_logo import bleed  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LOGO = os.path.join(ROOT, "assets/title/eternal-logo.png")
MASTER = os.path.join(ROOT, "assets/title/eternal-logo-master.png")  # the seed boxes' frame
OUT = os.path.join(ROOT, "assets/title/intro")
HEADER = os.path.join(ROOT, "src/features/logo/intro_logo_pieces.h")

# Seed boxes (x0, y0, x1, y1) in the original master's pixels (1875x839; scaled to the
# prepared logo), inside each piece's glyphs, one list per piece, in the order of the
# intro's letters (left to right) and then its banner ("Eternal" and the wing, whose
# crescent runs down beside the F and the last A, so it has a seed every 50 pixels or so).
PIECES = [
    ("S", [(285, 132, 465, 408)]),
    ("K", [(566, 253, 668, 377)]),
    ("I", [(759, 306, 791, 394)]),
    ("E", [(860, 318, 940, 402)]),
    ("S", [(1030, 318, 1090, 402)]),
    ("OF", [(1215, 330, 1275, 410), (1330, 300, 1400, 390)]),
    ("A", [(446, 540, 534, 635)]),
    ("R", [(620, 541, 700, 629)]),
    ("C", [(796, 540, 864, 625)]),
    ("A", [(948, 541, 1032, 629)]),
    ("D", [(1132, 541, 1203, 629)]),
    ("I", [(1278, 555, 1328, 635)]),
    ("A", [(1440, 570, 1530, 680)]),
    ("Eternal", [(700, 725, 1150, 800), (1120, 715, 1180, 765), (1205, 690, 1245, 765), (1550, 250, 1720, 420), (1235, 85, 1330, 112), (1380, 140, 1420, 165),
                 (1560, 150, 1640, 240), (1478, 255, 1486, 265), (1498, 295, 1506, 305), (1510, 335, 1518, 345),
                 (1522, 395, 1530, 405), (1518, 455, 1526, 465), (1500, 495, 1508, 505)]),
]
ATLAS_WIDTH = 4096
PAD = 4  # transparent texels round each cell
FLASH_MARGIN = 13 / 584  # the flash quad's margin round the logo quad, per logo width
HALO = 0.012  # the glow the cards keep round the art, per logo height
FEATHER = 0.012  # two box blurs of this radius (per logo height); a piece fades out
# past its cut over about 0.6 of it
FLIGHT_FADE = 0.02  # two box blurs of this radius (per logo height); in flight a piece
# fades out inside its cuts over about this distance
BRIGHT = 90  # the art's bright parts: luminance above this
RIM = 90  # the glyphs' black rims and inner lines: red + green + blue under this
FLOOD_DARK = 10  # what crossing a pixel of dark line or glow costs the seed flood, over art's 1
MIXED = 0.8  # a rim the flood gave to two pieces stays whole when one has this share of it
TRAIL_RGB = (28, 33, 42)  # the trails add light: a dim pale sapphire (near #CFE4FF), which the
# drawing scales by about 1.6 where the slices overlap (intro_logo.cpp draws it untinted)
STROKE = 200  # the logo's white outline strokes: every channel above this
CORE = 0.004  # wider white than twice this, per logo height, is fill, not outline
EDGE_BLUR = 0.0015  # the trail outlines' softening, per logo height


NONE = 15  # no piece (yet)
FAR = 1 << 40


def flood(label, cost):
    """Grows labelled pixels (label < NONE) into the rest, each pixel to the label that
    reaches it at the least summed cost (4-connected paths, ties to the lower label).
    Repeated row and column sweeps, each a running minimum, until nothing changes."""
    dist = np.where(label < NONE, 0, FAR).astype(np.int64)
    label = label.astype(np.int64)

    def sweep(d, l, c):
        run = np.cumsum(c, axis=1)
        packed = np.where(d < FAR, ((d - run) << 4) | l, FAR << 4)
        best = np.minimum.accumulate(packed, axis=1)
        nd = np.where(best < FAR << 4, run + (best >> 4), FAR)
        better = nd < d
        return np.where(better, nd, d), np.where(better, best & 15, l), better.any()

    views = [lambda x: x, lambda x: x[:, ::-1], lambda x: x.T, lambda x: x.T[:, ::-1]]
    undo = [lambda x: x, lambda x: x[:, ::-1], lambda x: x.T, lambda x: x[:, ::-1].T]
    for _ in range(100):
        changed = False
        for v, u in zip(views, undo):
            d, l, c = sweep(v(dist), v(label), v(cost))
            dist, label = u(d), u(l)
            changed |= c
        if not changed:
            break
    return np.ascontiguousarray(label)


def labels(logo, art, offset, scale):
    h, w = logo.shape[:2]
    r, g, b, a = (logo[..., i].astype(np.int32) for i in range(4))
    # 1. From the seed boxes, a flood through the art (at half size), where dark lines and
    # glow cost more: it decides which glyph each part of the art belongs to.
    hs, ws = h // 2, w // 2
    art_half = np.asarray(Image.fromarray(art.astype(np.uint8) * 255).resize((ws, hs), Image.BOX)) / 255.0
    seeds = np.full((hs, ws), NONE, np.int64)
    for k, (_, boxes) in enumerate(PIECES):
        for x0, y0, x1, y1 in boxes:
            X0, X1 = int((x0 * scale + offset[0]) / 2), int((x1 * scale + offset[0]) / 2)
            Y0, Y1 = int((y0 * scale + offset[1]) / 2), int((y1 * scale + offset[1]) / 2)
            box = seeds[Y0:Y1, X0:X1]
            box[art_half[Y0:Y1, X0:X1] > 0.5] = k
    first = flood(seeds, np.round(1 + FLOOD_DARK * (1 - art_half)).astype(np.int64))
    first = np.asarray(Image.fromarray(first.astype(np.uint8)).resize((w, h), Image.NEAREST)).astype(np.int64)
    # 2. The black rims and inner lines, each connected line to the piece that has most of
    # it (rims of glyphs that touch, where no piece has MIXED of the line, pixel by pixel).
    rim = (a > 128) & (r + g + b < RIM)
    lines = Image.fromarray(rim.astype(np.int32), "I")
    ys, xs = np.nonzero(rim)
    count = 1
    for y, x in zip(ys.tolist(), xs.tolist()):
        if lines.getpixel((x, y)) == 1:
            count += 1
            ImageDraw.floodfill(lines, (x, y), count)
    line = np.asarray(lines).astype(np.int64)
    votes = np.zeros((count + 1, NONE + 1), np.int64)
    np.add.at(votes, (line[rim], first[rim]), 1)
    share = votes.max(1) / np.maximum(votes.sum(1), 1)
    whole = share >= MIXED
    seeds = np.full((h, w), NONE, np.int64)
    seeds[rim] = np.where(whole[line[rim]], votes.argmax(1)[line[rim]], first[rim])
    # 3. Everything else to the piece of its nearest rim (at half size): a glyph keeps its
    # faces and strokes, and the halo between two glyphs is cut down its middle.
    half = np.asarray(Image.fromarray(seeds.astype(np.uint8)).resize((ws, hs), Image.NEAREST)).astype(np.int64)
    label = flood(half, np.ones((hs, ws), np.int64))
    return np.asarray(Image.fromarray(label.astype(np.uint8)).resize((w, h), Image.NEAREST)).astype(np.int32)


def build():
    logo_img = Image.open(LOGO).convert("RGBA")
    logo = np.asarray(logo_img)
    h, w = logo.shape[:2]
    master = Image.open(MASTER).convert("RGBA")
    # The art's box in the master and in the prepared logo place the seed boxes.
    box = logo_img.getchannel("A").point(lambda v: 255 if v > 16 else 0).getbbox()
    mbox = master.getchannel("A").point(lambda v: 255 if v > 16 else 0).getbbox()
    scale = (box[2] - box[0]) / (mbox[2] - mbox[0])
    offset = (box[0] - mbox[0] * scale, box[1] - mbox[1] * scale)
    alpha = logo[..., 3]
    lum = (logo[..., 0].astype(np.int32) * 3 + logo[..., 1].astype(np.int32) * 6 + logo[..., 2]) // 10
    blue = logo[..., 2].astype(np.int32)
    # The art: its bright parts (strokes, light faces, the light halo round the glyphs) and
    # the dark blue faces of ARCADIA and Eternal (luminance under BRIGHT, but saturated
    # blue, unlike the navy glow round the logo).
    art_img = Image.fromarray(np.where(((lum > BRIGHT) | ((blue > 140) & (blue - logo[..., 0] > 60))) & (alpha > 200),
                                       255, 0).astype(np.uint8)).filter(ImageFilter.MedianFilter(5))
    art = np.asarray(art_img) > 0
    label = labels(logo, art, offset, scale)
    # The cards keep only the glow close round the art: the logo's wide outer glow, cut into
    # pieces, shows as boxes when the ghost copies enlarge a card.
    halo = np.asarray(art_img.filter(ImageFilter.MaxFilter(2 * round(HALO * h) + 1)).filter(
        ImageFilter.GaussianBlur(HALO * h / 2))).astype(np.int32)
    keep_art = np.maximum(np.where(art, 255, 0), halo)
    cells = []
    flights = []
    for k in range(len(PIECES)):
        # Each piece is whole up to its cut and fades out past it, over its neighbours'
        # pixels: put back together the pieces are the logo exactly (where two overlap,
        # each has the logo's own colour), and a card drawn alone (or enlarged, as the
        # ghost copies are) has no hard edges.
        mine = Image.fromarray(np.where(label == k, 255, 0).astype(np.uint8))
        soft = np.asarray(mine.filter(ImageFilter.BoxBlur(FEATHER * h)).filter(ImageFilter.BoxBlur(FEATHER * h)))
        reach = np.where(label == k, 255, np.clip(4 * soft.astype(np.int32) - 255, 0, 255))
        keep = reach * keep_art // 255
        piece_alpha = alpha.astype(np.int32) * keep // 255
        ys, xs = np.nonzero(piece_alpha > 0)
        x0, y0, x1, y1 = xs.min(), ys.min(), xs.max() + 1, ys.max() + 1
        piece = logo[y0:y1, x0:x1].copy()
        piece[..., 3] = piece_alpha[y0:y1, x0:x1]
        cells.append(((x0, y0, x1, y1), piece))
        # In flight a piece is drawn alone, and its art runs on to the cut and past it, into
        # its neighbours' strokes and the blue they share: the cut showed as a torn edge with
        # scraps of the next letter (2026-12-07). So the card a letter flies in with has only
        # its own pixels, fading out inside the cut.
        inner = np.asarray(mine.filter(ImageFilter.BoxBlur(FLIGHT_FADE * h)).filter(
            ImageFilter.BoxBlur(FLIGHT_FADE * h))).astype(np.float32) / 255.0
        t = np.clip(2 * inner - 1, 0, 1)
        own = np.where(label == k, alpha.astype(np.int32) * keep_art // 255, 0)
        flights.append(np.round(own * (t * t * (3 - 2 * t))).astype(np.uint8)[y0:y1, x0:x1])

    # Shelf packing, tallest first.
    order = sorted(range(len(cells)), key=lambda k: -(cells[k][1].shape[0]))
    x = y = shelf = 0
    place = {}
    for k in order:
        ph, pw = cells[k][1].shape[:2]
        if x + pw + 2 * PAD > ATLAS_WIDTH:
            x, y, shelf = 0, y + shelf, 0
        place[k] = (x + PAD, y + PAD)
        x += pw + 2 * PAD
        shelf = max(shelf, ph + 2 * PAD)
    height = y + shelf
    height = 1 << (height - 1).bit_length()
    atlas = Image.new("RGBA", (ATLAS_WIDTH, height), (0, 0, 0, 0))
    for k, (_, piece) in enumerate(cells):
        atlas.paste(Image.fromarray(piece, "RGBA"), place[k])
    near = np.asarray(atlas.getchannel("A").point(lambda v: 255 if v else 0).filter(ImageFilter.MaxFilter(17))) > 0
    a = np.asarray(bleed(atlas)).copy()
    a[~near] = 0  # colour only near the art, where filtering reaches; the rest compresses away
    atlas = Image.fromarray(a, "RGBA")
    flight = Image.new("L", atlas.size, 0)  # lies inside each piece's own alpha, so pieces.png has its colours
    for k, cell in enumerate(flights):
        flight.paste(Image.fromarray(cell), place[k])
    # The art (the strokes and the faces, not the dark glow round them), for the white
    # flashes.
    def per_piece(full):
        """Cuts a logo-sized mask along the pieces into an atlas-sized one."""
        out = Image.new("L", atlas.size, 0)
        for k, ((x0, y0, x1, y1), _) in enumerate(cells):
            out.paste(Image.fromarray(np.where(label[y0:y1, x0:x1] == k, full[y0:y1, x0:x1], 0).astype(np.uint8)),
                      place[k])
        return np.asarray(out)

    white = np.zeros_like(a)
    white[..., :3] = 255
    white[..., 3] = per_piece(np.asarray(art_img.filter(ImageFilter.GaussianBlur(EDGE_BLUR * h))))
    silhouettes = Image.fromarray(white, "RGBA")
    # Outlines: the logo's own white outline strokes, cut along the pieces like the art, so
    # a stack of them reads as the walls of the glyph trails.
    stroke = Image.fromarray(np.where((logo[..., :3].min(axis=2) > STROKE) & (alpha > 200), 255, 0).astype(np.uint8))
    # Solid white areas (the wing, the S's highlight) keep only their rims.
    core = stroke.filter(ImageFilter.MinFilter(2 * round(CORE * h) + 1))
    stroke = (np.asarray(stroke, np.int32) - np.asarray(core, np.int32)).clip(0, 255).astype(np.uint8)
    stroke = np.asarray(Image.fromarray(stroke).filter(ImageFilter.GaussianBlur(EDGE_BLUR * h)))
    edges_rgba = np.zeros_like(a)
    edges_rgba[..., :3] = TRAIL_RGB
    edges_rgba[..., 3] = per_piece(stroke)
    edges = Image.fromarray(edges_rgba, "RGBA")
    # The whole logo's outline strokes, uncut, for the light trail of the logo as a whole.
    whole = np.zeros((h, w, 4), np.uint8)
    whole[..., :3] = TRAIL_RGB
    whole[..., 3] = stroke
    ow = 1024
    outline = Image.fromarray(whole, "RGBA").resize((ow, ow // 2), Image.LANCZOS)  # stretched, as the mask

    # The flash: the art, grown a little and softened, on a canvas larger by the flash
    # quad's margin.
    margin = round(FLASH_MARGIN * w)
    canvas = Image.new("L", (w + 2 * margin, h + 2 * margin), 0)
    canvas.paste(art_img, (margin, margin))
    canvas = canvas.filter(ImageFilter.MaxFilter(2 * (margin // 4) + 1)).filter(ImageFilter.GaussianBlur(margin / 4))
    mw = 512
    mask_alpha = canvas.resize((mw, mw // 2), Image.LANCZOS)  # the quad takes the whole texture: a power-of-two size, stretched
    mask = Image.merge("RGBA", (Image.new("L", mask_alpha.size, 255),) * 3 + (mask_alpha,))

    lines = [
        "/* Generated by tools/title/prepare_intro.py; do not edit. The intro fly-in's pieces",
        " * of the Eternal logo: each piece's rectangle in the logo (0-1) and its cell in",
        " * assets/title/intro/pieces.png and silhouettes.png (0-1). */",
        "#pragma once",
        f"#define SKIES_INTRO_PIECES {len(PIECES)}",
        f"#define SKIES_INTRO_FLASH_MARGIN {margin / w:.6f}f /* per logo width, each side */",
        "static const struct { const char *name; float logo[4]; float cell[4]; } skies_intro_pieces[] = {",
    ]
    for k, (name, _) in enumerate(PIECES):
        (x0, y0, x1, y1), piece = cells[k]
        cx, cy = place[k]
        ph, pw = piece.shape[:2]
        lines.append(
            f'    {{"{name}", {{{x0 / w:.6f}f, {y0 / h:.6f}f, {x1 / w:.6f}f, {y1 / h:.6f}f}}, '
            f"{{{cx / ATLAS_WIDTH:.6f}f, {cy / height:.6f}f, {(cx + pw) / ATLAS_WIDTH:.6f}f, {(cy + ph) / height:.6f}f}}}},"
        )
    lines.append("};")
    header = "\n".join(lines) + "\n"
    return {"pieces.png": atlas, "flight.png": flight, "silhouettes.png": silhouettes, "edges.png": edges, "outline.png": outline, "mask.png": mask}, header, label


def png_bytes(image):
    b = io.BytesIO()
    image.save(b, "PNG", optimize=True)
    return b.getvalue()


def main():
    images, header, label = build()
    if "--check" in sys.argv:
        bad = [n for n, im in images.items()
               if not os.path.exists(os.path.join(OUT, n))
               or np.asarray(Image.open(os.path.join(OUT, n)).convert(im.mode)).tobytes() != np.asarray(im).tobytes()]
        if open(HEADER).read() != header:
            bad.append(HEADER)
        if bad:
            sys.exit(f"stale: {', '.join(bad)}; run tools/title/prepare_intro.py")
        return
    for n, im in images.items():
        im.save(os.path.join(OUT, n), optimize=True)
        print(f"{n}: {im.size[0]}x{im.size[1]}")
    with open(HEADER, "w") as f:
        f.write(header)
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        rng = np.random.default_rng(3)
        colours = rng.integers(60, 255, (len(PIECES), 3))
        logo = np.asarray(Image.open(LOGO).convert("RGBA"))
        tint = colours[label]
        view = (logo[..., :3] * 0.5 + tint * 0.5) * (logo[..., 3:4] / 255.0)
        Image.fromarray(view.astype(np.uint8)).save(out)


if __name__ == "__main__":
    main()
