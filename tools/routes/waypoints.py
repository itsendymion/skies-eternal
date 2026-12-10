#!/usr/bin/env python3
"""Turn a played session into an --autopilot script (docs/autopilot.md).

Reads a --trace-pos file (and optionally the session's --record-pad file) and writes
a `goto` at each corner and every --spacing units along the path the player walked between two frames.
With --pad, each button press in the range becomes a `goto` to where the player stood
when it was pressed, a `face` to the way they faced, and a `press` of the same
buttons, so doors, chests and dialogue are taken at the same places. Where the player
stood still (a door, a load, a cutscene) it waits as long as the session did.

    tools/routes/waypoints.py pos.txt --from 9224 --to 10060 --pad pad.txt > walk.ap
"""

from __future__ import annotations

import argparse
import bisect
import math
import sys
from pathlib import Path

BUTTONS = [  # PAD bits, as autopilot.c names them
    (0x0100, "A"), (0x0200, "B"), (0x0400, "X"), (0x0800, "Y"), (0x0010, "Z"), (0x0040, "L"),
    (0x0020, "R"), (0x1000, "START"), (0x0008, "UP"), (0x0004, "DOWN"), (0x0001, "LEFT"),
    (0x0002, "RIGHT"),
]


STILL_FRAMES = 30  # frames without a position change that count as standing still
STOP_RADIUS = 2.0  # how close to come to where the player stopped, and where they pressed


def read_positions(path: Path) -> list[tuple[int, float, float]]:
    rows = []
    for line in path.read_text().splitlines():
        fields = line.split()
        if len(fields) == 5:  # rows where only the heading changed don't count as moving
            row = (int(fields[0]), float(fields[1]), float(fields[3]))
            if not rows or abs(row[1] - rows[-1][1]) + abs(row[2] - rows[-1][2]) > 0.05:
                rows.append(row)
    return rows


def read_headings(path: Path) -> list[tuple[int, int]]:
    return [(int(fields[0]), int(fields[4])) for fields in map(str.split, path.read_text().splitlines())
            if len(fields) == 5]


def read_pad(path: Path) -> list[tuple[int, int, int, int]]:
    """Each change: frame, buttons, stick x, stick y."""
    return [(int(f[0]), int(f[1], 16), int(f[2]), int(f[3])) for f in map(str.split, path.read_text().splitlines())
            if len(f) == 10]


def read_stick_frames(path: Path) -> list[tuple[int, bool]]:
    """Frames where the main stick changes, and whether it is pushed from then on."""
    changes = []
    for fields in map(str.split, path.read_text().splitlines()):
        if len(fields) == 10:
            changes.append((int(fields[0]), fields[2] != "0" or fields[3] != "0"))
    return changes


def read_presses(path: Path, first: int, last: int) -> list[tuple[int, str]]:
    """Frames where a button goes down, with the buttons newly pressed."""
    presses, held = [], 0
    for line in path.read_text().splitlines():
        fields = line.split()
        if len(fields) != 10:
            continue
        frame, buttons = int(fields[0]), int(fields[1], 16)
        down = buttons & ~held
        held = buttons
        names = [name for bit, name in BUTTONS if down & bit]
        if names and first <= frame <= last:
            presses.append((frame, "+".join(names)))
    return presses


def simplify(points: list[tuple[int, float, float]], tolerance: float) -> list[tuple[int, float, float]]:
    """RDP line simplification: the fewest points whose segments stay within tolerance
    of the walked path, so a waypoint sits at each corner the player turned."""
    if len(points) < 3:
        return points
    (_, ax, az), (_, bx, bz) = points[0], points[-1]
    length = math.hypot(bx - ax, bz - az)
    worst, worst_index = -1.0, 0
    for index, (_, x, z) in enumerate(points[1:-1], 1):
        if length < 1e-6:
            distance = math.hypot(x - ax, z - az)
        else:
            distance = abs((bx - ax) * (az - z) - (ax - x) * (bz - az)) / length
        if distance > worst:
            worst, worst_index = distance, index
    if worst <= tolerance:
        return [points[0], points[-1]]
    return simplify(points[: worst_index + 1], tolerance)[:-1] + simplify(points[worst_index:], tolerance)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("positions", type=Path, help="a --trace-pos file")
    parser.add_argument("--from", dest="first", type=int, required=True, help="frame the autopilot takes over")
    parser.add_argument("--to", dest="last", type=int, required=True, help="last frame to follow")
    parser.add_argument("--pad", type=Path, help="the session's --record-pad file, for its button presses")
    parser.add_argument("--spacing", type=float, default=40.0, help="units between waypoints")
    parser.add_argument("--radius", type=float, default=6.0, help="how close counts as reached")
    parser.add_argument("--tolerance", type=float, default=3.0,
                        help="how far the waypoints' straight lines may stray from the walked path")
    args = parser.parse_args()

    rows = [row for row in read_positions(args.positions) if args.first <= row[0] <= args.last]
    if args.pad:
        # Movement with the stick at rest is the game's (a door's walk-in, a cutscene):
        # leave it out, so the autopilot waits it out rather than walking it.
        sticks = read_stick_frames(args.pad)
        stick_frames = [frame for frame, _ in sticks]

        def pushed(frame: int) -> bool:
            # the player keeps sliding for a few frames after the stick is let go
            index = bisect.bisect_right(stick_frames, frame - 4) - 1
            return any(sticks[i][1] for i in range(max(index, 0), bisect.bisect_right(stick_frames, frame)))

        rows = [row for row in rows if pushed(row[0])]
    if not rows:
        sys.exit("no positions in that frame range")
    # Split the path where the player stood still (a door, a load, a cutscene), keep
    # each moving stretch's corners, and space the waypoints along its straight runs.
    stretches, stretch = [], [rows[0]]
    for row in rows[1:]:
        if row[0] - stretch[-1][0] > STILL_FRAMES:
            stretches.append(stretch)
            stretch = []
        stretch.append(row)
    stretches.append(stretch)
    headings = read_headings(args.positions)
    heading_frames = [row[0] for row in headings]
    changes = read_pad(args.pad) if args.pad else []
    change_frames = [change[0] for change in changes]
    presses = read_presses(args.pad, args.first, args.last) if args.pad else []

    def pad_at(frame: int) -> tuple[int, int, int]:
        index = bisect.bisect_right(change_frames, frame) - 1
        return changes[index][1:] if index >= 0 else (0, 0, 0)

    def stretch_lines(stretch, first_stretch):
        corners = simplify(stretch, args.tolerance)
        points = [corners[0]]
        for a, b in zip(corners, corners[1:]):
            length = math.hypot(b[1] - a[1], b[2] - a[2])
            pieces = max(1, math.ceil(length / args.spacing))
            for k in range(1, pieces):  # frames interpolated, for ordering only
                t = k / pieces
                points.append((round(a[0] + t * (b[0] - a[0])), a[1] + t * (b[1] - a[1]), a[2] + t * (b[2] - a[2])))
            points.append(b)
        events = []
        for frame, x, z in points[1:] if first_stretch else points:
            # Where a stretch ends the game took over (a ladder, a door, a talk), often
            # because the player walked onto a trigger: go all the way there.
            radius = STOP_RADIUS if (frame, x, z) == points[-1] else args.radius
            events.append((frame, 0, f"goto {x:.1f} {z:.1f} {radius:g}   # frame {frame}"))
        frames = [row[0] for row in stretch]
        for frame, buttons in presses:
            if stretch[0][0] <= frame <= stretch[-1][0]:
                _, x, z = stretch[max(0, bisect.bisect_right(frames, frame) - 1)]
                heading = headings[max(0, bisect.bisect_right(heading_frames, frame) - 1)][1]
                walking = pad_at(frame)[1:] != (0, 0)
                events.append((frame, 1, f"goto {x:.1f} {z:.1f} {STOP_RADIUS:g}   # press at frame {frame}"))
                if not walking:
                    events.append((frame, 2, f"face {heading}"))
                # a walking press faces the way its goto arrives, and goes at once
                events.append((frame, 3, f"press {buttons}" + (" walk" if walking else "")))
        events.sort()
        return [line for _, _, line in events]

    def still_lines(start: int, stop: int):
        """The session's own input from start to stop, as holds; without --pad, a wait."""
        if not args.pad:
            return [f"wait {stop - start}"] if stop > start else []
        lines, frame = [], start
        while frame < stop:
            index = bisect.bisect_right(change_frames, frame)
            until = min(stop, change_frames[index]) if index < len(changes) else stop
            buttons, x, y = pad_at(frame)
            names = "+".join(name for bit, name in BUTTONS if buttons & bit) or "-"
            lines.append(f"hold {names} {x} {y} {until - frame}   # frame {frame}")
            frame = until
        return lines

    print(f"at {args.first}")
    for index, stretch in enumerate(stretches):
        if index > 0:
            # The player stood still here (a door, a ladder, a talk, a cutscene): play
            # the session's own input until they walked again.
            for line in still_lines(stretches[index - 1][-1][0], stretch[0][0]):
                print(line)
        for line in stretch_lines(stretch, index == 0):
            print(line)
    for line in still_lines(stretches[-1][-1][0], args.last):
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
