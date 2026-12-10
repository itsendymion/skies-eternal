#!/usr/bin/env python3
"""Draw an autopilot skymap (the ship's own sky test over a square of points) as a PNG.

    tools/routes/skymap.py sky.txt out.png [--pos pos.txt] [--path path.txt]

One pixel per point, +x to the right and +z down. Open sky is blue; a refused point is
coloured by why: orange for a barrier surface the ship's class can't pass (flags 0x8000
with type 1, 3, 5, 7 or 30), grey for anything else (ground above the ship, a solid
volume, or no sky surface at all). A --trace-pos file is drawn in red and an "x z" path
file in yellow. Needs no libraries (navmap.py writes the PNG).
"""

import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from navmap import read_trace, write_png  # noqa: E402

BARRIERS = {1, 3, 5, 7, 30}


def read_sky(path):
    points = []
    with open(path) as file:
        for line in file:
            if line.startswith("#") or not line.strip():
                continue
            x, z, ok, surface, surface_y, flags = line.split()
            points.append((float(x), float(z), int(ok), int(surface), float(surface_y), int(flags, 16)))
    return points


def colour(ok, surface, flags):
    if ok:
        return (60, 110, 190)
    if surface and flags & 0x8000 and (flags >> 8) & 0x7F in BARRIERS:
        return (230, 140, 40)
    return (90, 90, 90) if surface else (30, 30, 30)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("map")
    parser.add_argument("out")
    parser.add_argument("--pos", help="a --trace-pos file to draw over the map")
    parser.add_argument("--path", help="an \"x z\" per line path to draw over the map")
    args = parser.parse_args()

    points = read_sky(args.map)
    xs = sorted({p[0] for p in points})
    zs = sorted({p[1] for p in points})
    spacing = xs[1] - xs[0] if len(xs) > 1 else 1.0
    width, height = len(xs), len(zs)
    rows = [[0, 0, 0] * width for _ in range(height)]

    def pixel(x, z):
        return int(round((x - xs[0]) / spacing)), int(round((z - zs[0]) / spacing))

    def put(x, z, rgb):
        px, pz = pixel(x, z)
        if 0 <= px < width and 0 <= pz < height:
            rows[pz][3 * px:3 * px + 3] = rgb

    for x, z, ok, surface, _, flags in points:
        put(x, z, colour(ok, surface, flags))
    for x, z in read_trace(args.pos) if args.pos else []:
        put(x, z, (230, 40, 40))
    if args.path:
        with open(args.path) as file:
            for line in file:
                fields = line.split()
                if len(fields) >= 2 and not line.startswith("#"):
                    put(float(fields[0]), float(fields[1]), (240, 220, 60))
    write_png(args.out, width, height, rows)
    open_count = sum(p[2] for p in points)
    print(f"{args.out}: {width}x{height}, {open_count} of {len(points)} points open")


if __name__ == "__main__":
    main()
