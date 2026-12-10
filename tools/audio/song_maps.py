#!/usr/bin/env python3
"""List which field scripts name each song bank (docs/audio.md).

    tools/audio/song_maps.py --field <extracted disc>/field [--json]

The field scripts (/field/meNNNx.sct) are AKLZ-compressed. Unpacked, they name the
songs they start as plain strings ("M0231"), mixed with 5-digit message ids
("M04000"). This unpacks every script and prints each 4-digit song name with the maps
(meNNN) whose scripts name it. Map numbers are not place names: no table that turns
them into names ("Nasrad") has turned up.

Everything this reads comes from the user's disc; print it, don't commit it.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import struct
import sys
from pathlib import Path

SONG = re.compile(rb"(?<![0-9A-Za-z])[Mm]0[0-9]{3}(?![0-9])")


def aklz(data: bytes) -> bytes:
    """AKLZ: "AKLZ", magic 0x7E3F5164, version, big-endian unpacked size, then LZSS
    with flag bytes read LSB first (1 = literal), 12-bit offsets into a 4 KB window
    that starts zeroed with its write position at 0xFEE, lengths 3..18."""
    if data[:4] != b"AKLZ":
        return data
    size = struct.unpack(">I", data[12:16])[0]
    window = bytearray(4096)
    pos = 0xFEE
    out = bytearray()
    i = 16
    while len(out) < size and i < len(data):
        flags = data[i]
        i += 1
        for bit in range(8):
            if len(out) >= size or i >= len(data):
                break
            if flags >> bit & 1:
                byte = data[i]
                i += 1
                out.append(byte)
                window[pos] = byte
                pos = (pos + 1) & 0xFFF
            else:
                low, high = data[i], data[i + 1]
                i += 2
                offset = low | (high & 0xF0) << 4
                for k in range((high & 0xF) + 3):
                    byte = window[(offset + k) & 0xFFF]
                    out.append(byte)
                    window[pos] = byte
                    pos = (pos + 1) & 0xFFF
    return bytes(out)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--field", type=Path, required=True, help="the disc's extracted /field folder")
    parser.add_argument("--json", action="store_true", help="print {song: [maps]} as JSON")
    args = parser.parse_args()

    maps = collections.defaultdict(set)
    scripts = sorted(args.field.glob("*.sct")) + sorted(args.field.glob("*.SCT"))
    if not scripts:
        print(f"no .sct files in {args.field}", file=sys.stderr)
        return 1
    for path in scripts:
        text = aklz(path.read_bytes())
        for match in SONG.findall(text):
            maps[match.decode().upper()].add(path.stem.lower()[:5])

    songs = {song: sorted(maps[song]) for song in sorted(maps)}
    if args.json:
        print(json.dumps(songs, indent=1))
    else:
        for song, names in songs.items():
            print(f"{song}: {' '.join(names)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
