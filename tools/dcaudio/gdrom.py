#!/usr/bin/env python3
"""Lists and extracts files from a GD-ROM image in .gdi form (the ISO 9660 file system
in the high-density area, which starts at LBA 45000).

  gdrom.py ls disc.gdi
  gdrom.py x disc.gdi DEST [NAME_FRAGMENT...]

A .chd converts to .gdi with `chdman extractcd -i disc.chd -o disc.gdi`.
"""
import os, struct, sys

def load_gdi(path):
    base = os.path.dirname(path)
    lines = open(path).read().split("\n")
    tracks = []
    for ln in lines[1:]:
        p = ln.split()
        if len(p) < 6:
            continue
        num, lba, ttype, ssize = int(p[0]), int(p[1]), int(p[2]), int(p[3])
        name = " ".join(p[4:-1]).strip('"')
        tracks.append((lba, ttype, ssize, os.path.join(base, name)))
    return tracks

class Disc:
    def __init__(self, gdi):
        self.tracks = [t for t in load_gdi(gdi) if t[1] == 4]  # data tracks
        self.fh = {}
    def sector(self, lba):
        best = None
        for t in self.tracks:
            if t[0] <= lba:
                if best is None or t[0] > best[0]:
                    best = t
        start, _, ssize, path = best
        f = self.fh.get(path) or self.fh.setdefault(path, open(path, "rb"))
        f.seek((lba - start) * ssize + (16 if ssize == 2352 else 0))
        return f.read(2048)
    def read(self, lba, size):
        out = bytearray()
        while len(out) < size:
            out += self.sector(lba)
            lba += 1
        return bytes(out[:size])

def walk(d, lba, size, prefix, out):
    data = d.read(lba, size)
    o = 0
    while o < len(data):
        ln = data[o]
        if ln == 0:
            o = (o // 2048 + 1) * 2048
            continue
        rec = data[o:o + ln]
        elba = struct.unpack("<I", rec[2:6])[0]
        esize = struct.unpack("<I", rec[10:14])[0]
        flags = rec[25]
        nl = rec[32]
        name = rec[33:33 + nl]
        o += ln
        if name in (b"\x00", b"\x01"):
            continue
        name = name.decode("ascii", "replace").split(";")[0]
        path = prefix + "/" + name
        if flags & 2:
            walk(d, elba, esize, path, out)
        else:
            out.append((path, elba, esize))

def listing(gdi):
    d = Disc(gdi)
    # PVD sits 16 sectors into the first high-density data track
    hd = min(t[0] for t in d.tracks if t[0] >= 45000)
    pvd = d.sector(hd + 16)
    assert pvd[1:6] == b"CD001", pvd[:8]
    root = pvd[156:156 + 34]
    rlba = struct.unpack("<I", root[2:6])[0]
    rsize = struct.unpack("<I", root[10:14])[0]
    out = []
    walk(d, rlba, rsize, "", out)
    return d, out

if __name__ == "__main__":
    cmd, gdi = sys.argv[1], sys.argv[2]
    d, files = listing(gdi)
    if cmd == "ls":
        for p, lba, size in files:
            print(f"{size:>11} {lba:>7} {p}")
    elif cmd == "x":
        dest = sys.argv[3]
        pats = [s.lower() for s in sys.argv[4:]]
        for p, lba, size in files:
            if pats and not any(s in p.lower() for s in pats):
                continue
            tgt = os.path.join(dest, p.lstrip("/"))
            os.makedirs(os.path.dirname(tgt), exist_ok=True)
            with open(tgt, "wb") as f:
                f.write(d.read(lba, size))
            print("extracted", p, size)
