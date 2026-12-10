# phases.py PORTLOG DOLPHINLOG [SLOT=4]: each enemy command of one battle slot, with that enemy's HP
# (as % of its starting HP) when the command was chosen, in both games; then the move set per HP band.
import re, sys, collections
slot = int(sys.argv[3]) if len(sys.argv) > 3 else 4
rec = 0x80309174 + slot * 0x20
hpw = f"{0x80309DE4 + slot * 4:08X}"
name = lambda k, m: f"move {m:#x}" if k == 12 else {3: "attack", 4: "guard", 0: "focus", 1: f"magic {m}"}.get(k, f"kind {k}")
def parse(path, port):
    k = kf = None; hp = None; hp0 = None; out = []
    for l in open(path, errors="replace"):
        if port:
            m = re.search(r"frame (\d+): watch 32-bit 0x([0-9A-F]{8})( \(pointer\))? = 0x([0-9A-Fa-f]+)", l)
            if not m: continue
            f, addr, ptr, v = int(m[1]), m[2], m[3], int(m[4], 16)
            if ptr:
                if addr == hpw: hp = v; hp0 = hp0 or v
                continue
            word = v
            second = v.to_bytes(4, 'little')
            mv = int.from_bytes(second[2:4], 'little')
        else:
            m = re.match(r"frame (\d+): (\[?[0-9A-Fa-f]{8}\]?(?:\+[0-9A-Fa-f]+)?) ([0-9a-f]{8})", l)
            if not m: continue
            f, addr, v = int(m[1]), m[2].upper(), int(m[3], 16)
            if addr.startswith('['):
                if addr == f"[{hpw}]+14": hp = v; hp0 = hp0 or v
                continue
            mv = v & 0xFFFF
        a = int(addr, 16)
        if a == rec: k, kf = v, f
        elif a == rec + 4 and k not in (None, 0, 0xFFFFFFFF) and kf == f:
            out.append((f, name(k, mv), hp, hp0))
    return out
P, D = parse(sys.argv[1], True), parse(sys.argv[2], False)
pct = lambda h, h0: f"{100*h/h0:5.1f}%" if h is not None and h0 else "   ?  "
for i in range(max(len(P), len(D))):
    p = f"{P[i][0]:>6} {pct(P[i][2],P[i][3])} {P[i][1]:<12}" if i < len(P) else " " * 26
    d = f"{D[i][0]:>6} {pct(D[i][2],D[i][3])} {D[i][1]}" if i < len(D) else ""
    print(f"{i+1:>3}  port {p} dolphin {d}")
def bands(X):
    b = collections.defaultdict(collections.Counter)
    for f, n, h, h0 in X:
        band = "?" if h is None or not h0 else f"{min(9, int(10*h/h0))*10}-{min(9, int(10*h/h0))*10+10}%"
        b[band][n] += 1
    return b
BP, BD = bands(P), bands(D)
for band in sorted(set(BP) | set(BD), reverse=True):
    print(f"{band:>8}  port {dict(BP.get(band, {}))}  dolphin {dict(BD.get(band, {}))}")
