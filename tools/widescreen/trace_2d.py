#!/usr/bin/env python3
"""Summarise --trace-2d files (docs/widescreen.md).

    tools/widescreen/trace_2d.py build/trace2d/*/trace.tsv

Lists every texture with a quad drawn across the full width (a background or fill a
wide screen must widen or replace) and the texture region it shows, then counts the
rest by the side of the screen they sit on.
The output names disc textures, so it stays under build/ and out of git.
"""
import argparse
import collections


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("traces", nargs="+")
    args = parser.parse_args()
    full = {}
    sides = collections.defaultdict(collections.Counter)
    odd = collections.Counter()
    for path in args.traces:
        for line in open(path):
            if line.startswith("#"):
                continue
            frame, x0, y0, x1, y1, _, _, tex, size, _, scissor, viewport = line.rstrip("\n").split("\t")[:12]
            uv = line.rstrip("\n").split("\t")[12] if line.count("\t") >= 12 else "-"
            frame = int(frame)
            x0, y0, x1, y1 = map(float, (x0, y0, x1, y1))
            key = (tex, size)
            if scissor != "-":
                odd["scissor " + scissor] += 1
            if viewport != "-":
                odd["viewport " + viewport] += 1
            if x1 - x0 >= 600 and x0 <= 8 and x1 >= 632:
                entry = full.setdefault(key, {"frames": [], "rects": collections.Counter()})
                entry["frames"].append(frame)
                entry["rects"][f"{x0:.0f},{y0:.0f}-{x1:.0f},{y1:.0f} (texels {uv})"] += 1
            elif x1 < -8 or x0 > 648:
                sides[key]["off screen"] += 1
            elif x1 <= 320:
                sides[key]["left half"] += 1
            elif x0 >= 320:
                sides[key]["right half"] += 1
            else:
                sides[key]["across the centre"] += 1
    print("Full width (texture, size/format, first-last frame, commonest rectangles):")
    for (tex, size), entry in sorted(full.items(), key=lambda kv: min(kv[1]["frames"])):
        rects = ", ".join(f"{r} x{n}" for r, n in entry["rects"].most_common(2))
        print(f"  {tex}  {size}  {min(entry['frames'])}-{max(entry['frames'])}  {rects}")
    totals = collections.Counter()
    for key, counts in sides.items():
        if key not in full:
            totals[counts.most_common(1)[0][0]] += 1
    print("Other textures by where most of their draws sit:", dict(totals))
    print("Scissor or viewport changes:", dict(odd) if odd else "none")


if __name__ == "__main__":
    main()
