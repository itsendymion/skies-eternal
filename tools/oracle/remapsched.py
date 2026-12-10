# remapsched.py PORTLOG DOLLOG CHEAT OUT [SHIFT=7] [START=2600]: rewrite a frame-ranged HP schedule for Dolphin, so each
# step changes between the same two enemy decisions as in the port. Dolphin reaches each decision later
# (its turns run longer), so a step at port frame B is moved to the same fraction of the way between
# Dolphin's decisions k and k+1 as B lies between the port's (decisions of slot 4, matched rounds);
# past the last matched decision, Dolphin's lag is extrapolated from the last matched pair. Steps before
# port frame START (the battle's start) are left alone. PORTLOG and DOLLOG are a port run and a Dolphin
# replay of it (oracle.py replay) with the same cheat; see docs/game/soltis-and-the-end.md.
import os, re, sys
plog, dlog, cheat, out = sys.argv[1:5]
shift = int(sys.argv[5]) if len(sys.argv) > 5 else 7
start = int(sys.argv[6]) if len(sys.argv) > 6 else 2600
sys.argv = ["phases", plog, dlog, "4"]
src = open(os.path.join(os.path.dirname(__file__), "phases.py")).read().split("P, D = parse")[0]
ns = {}; exec(src, ns)
P, D = ns["parse"](plog, True), ns["parse"](dlog, False)
pairs = []
for p, d in zip(P, D):
    if p[1] != d[1]: break
    pairs.append((p[0], d[0] - shift))
ports = [p[0] for p in P]
def remap(b):
    for (p0, d0), (p1, d1) in zip(pairs, pairs[1:]):
        if p0 <= b < p1:
            return round(d0 + (b - p0) * (d1 - d0) / (p1 - p0))
    if b < pairs[0][0]: return b
    # past the matched rounds: the last pair's lag, grown at the matched rounds' mean rate
    (pa, da), (pz, dz) = pairs[0], pairs[-1]
    rate = (dz - da) / (pz - pa)
    return round(dz + (b - pz) * rate)
lines = []
for l in open(cheat):
    m = re.match(r"(\d+)-(\d+)( .*)", l)
    if m and int(m[1]) >= start:
        a, z = remap(int(m[1])), remap(int(m[2]) + 1) - 1
        l = f"{a}-{z}{m[3]}\n"
    m = re.match(r"(\d+)\+( .*)", l)
    if m and int(m[1]) > start:
        l = f"{remap(int(m[1]))}+{m[2]}\n"
    lines.append(l)
open(out, "w").writelines(["# Dolphin's copy: the schedule's steps moved onto Dolphin's decision times (remapsched.py)\n"] + lines)
print(f"{len(pairs)} matched decisions; lag {pairs[-1][1]-pairs[-1][0]} at port {pairs[-1][0]}")
