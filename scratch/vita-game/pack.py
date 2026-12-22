#!/usr/bin/env python3
"""Packs the parts of the disc image that a session reads, for the slow way to the Vita.

  pack.py LOG [LOG...]     LOG: the blocks a run in the emulator read (env VITA_DISC_LOG=FILE)
  pack.py whole            every block, to build/vita-game/disc-whole.pack

Writes build/vita-game/disc.pack (never in git), which platform/nod.c reads in place of the image.
A file that was read in part is packed whole when it isn't large, and a large one (music, voices)
with the megabyte after each part, so that a run whose timing differs finds what it reads.
"""
import ctypes
import pathlib
import struct
import sys

BUILD = pathlib.Path(__file__).resolve().parents[2] / "build/vita-game"
BLOCK = 0x10000
lz4 = ctypes.CDLL("/opt/homebrew/lib/liblz4.dylib")

iso = open(BUILD / "disc.iso", "rb")
length = (BUILD / "disc.iso").stat().st_size
whole = sys.argv[1:] == ["whole"]
read = set(range(-(-length // BLOCK))) if whole else {int(line) for log in sys.argv[1:] for line in open(log)}
iso.seek(0x424)
start, size = struct.unpack(">II", iso.read(8))
iso.seek(start)
fst = iso.read(size)
blocks = set(read) | set(range(16)) | set(range(start // BLOCK, (start + size) // BLOCK + 1))
for i in range(1, struct.unpack_from(">I", fst, 8)[0]):
    kind, at, n = struct.unpack_from(">III", fst, 12 * i)
    if kind >> 24 or n == 0:
        continue
    own = range(at // BLOCK, (at + n - 1) // BLOCK + 1)
    inner = read & set(own)
    if inner and n <= 8 << 20:
        blocks |= set(own)
    elif inner:
        blocks |= {b + k for b in inner for k in range(17) if b + k in own}
count = -(-length // BLOCK)
table, out, room = [], [], ctypes.create_string_buffer(BLOCK * 2)
at = 20 + 4 * (count + 1)
for b in range(count):
    table.append(at)
    if b in blocks:
        iso.seek(b * BLOCK)
        data = iso.read(BLOCK).ljust(BLOCK, b"\0")
        n = lz4.LZ4_compress_HC(data, room, BLOCK, len(room), 12)
        packed = room.raw[:n] if 0 < n < BLOCK else data
        out.append(packed)
        at += len(packed)
table.append(at)
with open(BUILD / ("disc-whole.pack" if whole else "disc.pack"), "wb") as f:
    f.write(b"SKYPACK1" + struct.pack("<QI", length, count) + struct.pack(f"<{count + 1}I", *table))
    f.writelines(out)
print(f"{len(read)} blocks read, {len(blocks)} packed ({len(blocks) * BLOCK / 1e6:.0f} MB) into {at / 1e6:.1f} MB")
