#!/usr/bin/env python3
"""Names and sorts the profile of a run:  profile.py RUN_FOLDER [LINES]"""
import pathlib, subprocess, sys, bisect, os
run = pathlib.Path(sys.argv[1]); many = int(sys.argv[2]) if len(sys.argv) > 2 else 60
nm = subprocess.run([pathlib.Path.home() / "vitasdk/bin/arm-vita-eabi-nm", "-C", run / "game.elf"], capture_output=True, text=True).stdout
symbols = sorted((int(a, 16) & ~1, n) for a, k, n in (l.split(None, 2) for l in nm.splitlines() if len(l.split(None, 2)) == 3) if k in "tTwW" and not n.startswith("$"))
at = [a for a, _ in symbols]
head, *rows = (run / "profile.txt").read_text().splitlines()
samples, frames = int(head.split()[0]), int(head.split()[4])
base = (int(head.split()[6], 16) & ~1) - dict((n, a) for a, n in symbols)["vita_profile_frame"]
named = []
for r in rows:
    f, own, under, *calls = r.split()
    named.append((int(own), int(under), symbols[bisect.bisect_right(at, (int(f, 16) & ~1) - base) - 1][1][:70], int(calls[0]) if calls else 0))
took = [list(map(int, l.split())) for l in (run / "frames.txt").read_text().splitlines()]
print(head.split(" frames")[0], "frames")
print("OWN TIME"); [print(f"{100 * o / samples:5.1f}%  {n}") for o, u, n, c in sorted(named, reverse=True)[:many]]
print("WITH WHAT IT CALLS"); [print(f"{100 * u / samples:5.1f}%  {n}") for o, u, n, c in sorted(named, key=lambda x: -x[1])[:many]]
if any(c for *_, c in named):
    print("CALLS A FRAME"); [print(f"{c / frames:8.1f}  {n}") for o, u, n, c in sorted(named, key=lambda x: -x[3])[:many]]
if len(sys.argv) > 4:
    FROM = int(sys.argv[5]) if len(sys.argv) > 5 else 3700
    """profile.py RUN LINES COUNTS_RUN PLAIN_MS [FROM]: own times in ms with the instrumentation's cost taken out.
    COUNTS_RUN is a run with VITA_COUNTS=1 of the same build and frames, PLAIN_MS the frame time
    of the build without instrumentation; the difference is spread over the calls, half to the
    function called and half to its caller."""
    counts = {}  # by place in the program: each run loads it at another address
    head, *lines = (pathlib.Path(sys.argv[3]) / "profile.txt").read_text().splitlines()
    here = int(head.split()[-2], 16)
    there = int((pathlib.Path(sys.argv[1]) / "profile.txt").read_text().splitlines()[0].split()[-2], 16)
    for r in lines:
        f, own, under, calls, made = r.split()
        counts[int(f, 16) - here] = (int(calls) / frames, int(made) / frames)
    rows_of = {t[0]: t for t in took}
    first, last = max(rows_of) - frames, max(rows_of)
    chosen = [t for t in took if FROM <= t[0] < FROM + frames] or took
    total = sum(t[1] + t[2] for t in chosen) / len(chosen) / 1e3
    each = (total - float(sys.argv[4])) / sum(c + m for c, m in counts.values())
    print(f"CORRECTED OWN TIME ({total:.1f} ms measured, {each * 1e6:.0f} ns taken off at each end of a call)")
    out = []
    for r in rows:
        f, own = r.split()[:2]
        c, m = counts.get(int(f, 16) - there, (0, 0))
        name = symbols[bisect.bisect_right(at, (int(f, 16) & ~1) - base) - 1][1][:70]
        out.append((int(own) / samples * total - each * (c + m), c, name))
    for t, c, n in sorted(out, reverse=True)[:many]:
        print(f"{t:6.2f} ms {c:8.1f} calls  {n}")
