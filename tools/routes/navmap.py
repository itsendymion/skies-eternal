#!/usr/bin/env python3
"""Draw an autopilot navmap (the "x z y" points the player can walk to) as a PNG.

    tools/routes/navmap.py map.txt out.png [--pos pos.txt] [--scale 2]

Each walkable point is a pixel shaded by its floor height (dark low, light high); a
--trace-pos file is drawn over it in red, so a session's path and a planned walk can be
checked against the ground the game's collision allows. Needs no libraries: the PNG is
written with zlib.
"""

import argparse
import struct
import zlib


def read_points(path):
    points = []
    with open(path) as file:
        for line in file:
            if line.startswith("#") or not line.strip():
                continue
            x, z, y = map(float, line.split()[:3])
            points.append((x, z, y))
    return points


def read_trace(path):
    trace = []
    with open(path) as file:
        for line in file:
            fields = line.split()
            if len(fields) >= 4:
                trace.append((float(fields[1]), float(fields[3])))
    return trace


def write_png(path, width, height, rows):
    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n")
        file.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
        file.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        file.write(chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("map")
    parser.add_argument("out")
    parser.add_argument("--pos", help="a --trace-pos file to draw over the map")
    parser.add_argument("--scale", type=float, default=1.0, help="pixels per world unit")
    args = parser.parse_args()

    points = read_points(args.map)
    trace = read_trace(args.pos) if args.pos else []
    xs = [p[0] for p in points] + [t[0] for t in trace]
    zs = [p[1] for p in points] + [t[1] for t in trace]
    ys = [p[2] for p in points] or [0.0]
    x0, z0 = min(xs) - 8, min(zs) - 8
    width = int((max(xs) + 8 - x0) * args.scale) + 1
    height = int((max(zs) + 8 - z0) * args.scale) + 1
    low, high = min(ys), max(ys)
    rows = [[24, 24, 32] * width for _ in range(height)]

    def put(x, z, rgb, size):
        px, pz = int((x - x0) * args.scale), int((z - z0) * args.scale)
        for dz in range(size):
            for dx in range(size):
                if 0 <= px + dx < width and 0 <= pz + dz < height:
                    rows[pz + dz][3 * (px + dx):3 * (px + dx) + 3] = rgb

    spacing = 4.0
    cell = max(1, int(spacing * args.scale))
    for x, z, y in sorted(points, key=lambda p: p[2]):
        shade = 70 + int(170 * (y - low) / (high - low)) if high > low else 160
        put(x - spacing / 2, z - spacing / 2, (shade // 2, shade, shade // 2), cell)
    for x, z in trace:
        put(x, z, (230, 40, 40), max(1, int(args.scale)))
    write_png(args.out, width, height, rows)
    print(f"{args.out}: {width}x{height}, {len(points)} points, heights {low:.1f} to {high:.1f}")


if __name__ == "__main__":
    main()
