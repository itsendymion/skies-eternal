#!/usr/bin/env python3
"""Plan a walk across ground a played session already covered (docs/autopilot.md).

Builds a graph from one or more --trace-pos files: every point a player walked, merged
where two pass within --merge units of each other at about the same height, joined to
the next point of the same walk. Then it finds the shortest walk from --start (or the
node nearest it) to the node nearest --goal and prints it as autopilot gotos, simplified
to the path's corners. A walk the sessions never took (between two scenes, through a
door they used the other way) is outside the graph; the plan then says how far its ends
are from the graph.

    tools/routes/navgraph.py pos3.txt pos5.txt --start 425 -110 --goal 299 95 > walk.ap
"""

from __future__ import annotations

import argparse
import heapq
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from waypoints import simplify  # noqa: E402


def read(path: Path) -> list[list[tuple[float, float, float]]]:
    """The walks in a trace: runs of positions without a jump (a scene change)."""
    walks, walk, last = [], [], None
    for line in path.read_text().splitlines():
        fields = line.split()
        if len(fields) != 5:
            continue
        point = (float(fields[1]), float(fields[2]), float(fields[3]))
        if point == (0.0, 0.0, 0.0):
            continue
        if last is not None and math.dist(point, last) > 30:
            if len(walk) > 1:
                walks.append(walk)
            walk = []
        walk.append(point)
        last = point
    if len(walk) > 1:
        walks.append(walk)
    return walks


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("traces", nargs="+", type=Path, help="--trace-pos files")
    parser.add_argument("--start", nargs=2, type=float, required=True, metavar=("X", "Z"))
    parser.add_argument("--goal", nargs=2, type=float, required=True, metavar=("X", "Z"))
    parser.add_argument("--start-y", type=float, help="the start's height, to pick a node on the same level")
    parser.add_argument("--goal-y", type=float, help="the goal's height")
    parser.add_argument("--merge", type=float, default=6.0, help="units within which two walks join")
    parser.add_argument("--radius", type=float, default=6.0, help="the gotos' radius")
    args = parser.parse_args()

    nodes: list[tuple[float, float, float]] = []
    edges: dict[int, set[int]] = {}
    grid: dict[tuple[int, int], list[int]] = {}

    def node_for(point):
        cell = (int(point[0] // args.merge), int(point[2] // args.merge))
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for index in grid.get((cell[0] + dx, cell[1] + dz), []):
                    other = nodes[index]
                    if math.hypot(other[0] - point[0], other[2] - point[2]) <= args.merge and abs(other[1] - point[1]) < 8:
                        return index
        nodes.append(point)
        grid.setdefault(cell, []).append(len(nodes) - 1)
        edges[len(nodes) - 1] = set()
        return len(nodes) - 1

    for trace in args.traces:
        for walk in read(trace):
            previous = None
            for point in walk:
                index = node_for(point)
                if previous is not None and previous != index:
                    edges[previous].add(index)
                    edges[index].add(previous)
                previous = index

    def nearest(x, z, y):
        # a level apart (64 units on Pirate Isle) counts as far as a long walk
        return min(range(len(nodes)), key=lambda i: math.hypot(nodes[i][0] - x, nodes[i][2] - z)
                   + (0 if y is None else 3 * abs(nodes[i][1] - y)))

    start, goal = nearest(*args.start, args.start_y), nearest(*args.goal, args.goal_y)
    distances = {start: 0.0}
    came: dict[int, int] = {}
    queue = [(0.0, start)]
    while queue:
        cost, index = heapq.heappop(queue)
        if index == goal:
            break
        if cost > distances.get(index, math.inf):
            continue
        for other in edges[index]:
            step = math.dist(nodes[index], nodes[other])
            if cost + step < distances.get(other, math.inf):
                distances[other] = cost + step
                came[other] = index
                heapq.heappush(queue, (cost + step, other))
    if goal not in distances:
        sys.exit(f"no walk in the traces joins the start's nearest point {nodes[start]} to the goal's {nodes[goal]}")
    path = [goal]
    while path[-1] != start:
        path.append(came[path[-1]])
    path.reverse()
    points = [(i, nodes[n][0], nodes[n][2]) for i, n in enumerate(path)]
    print(f"# {len(nodes)} points from {len(args.traces)} traces; walk of {distances[goal]:.0f} units")
    print(f"# start {math.hypot(nodes[start][0] - args.start[0], nodes[start][2] - args.start[1]):.0f} units from the graph,"
          f" goal {math.hypot(nodes[goal][0] - args.goal[0], nodes[goal][2] - args.goal[1]):.0f}")
    for _, x, z in simplify(points, 2.0)[1:]:
        print(f"goto {x:.1f} {z:.1f} {args.radius:g}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
