#!/usr/bin/env python3
"""Builds a GameCube memory card image, as Dolphin keeps one (MemoryCardA.USA.raw), from
.gci files: a test input for --import-card (docs/saves.md, "Bringing saves from Dolphin").

    tools/saves/card_image.py <out.raw> <file.gci>... [--rename N]

A 59-block card (4 Mbit): the header block, two copies of the directory and two of the
block allocation table, each with the checksums aurora (lib/card) and Dolphin check, then
each file's blocks in order. Each .gci is its 0x40-byte directory entry and the file's
blocks; the entry's first block (+0x36) and block count (+0x38) are rewritten. A card
holds one file of each name, so give files that share a name (two SA_LEGENDS.000) new
ones first: `--rename N` renames the next .gci to SA_LEGENDS.NNN inside its entry.
Reads nothing from the disc; the saves come from the user's card.
"""

import argparse
import struct

BLOCK = 0x2000
SIZE_MBIT = 4  # 59 usable blocks
FIRST_DATA_BLOCK = 5


def checksum(data):
    """The card's pair of 16-bit sums: of each big-endian halfword, and of its inverse."""
    total = inverse = 0
    for k in range(0, len(data), 2):
        word = struct.unpack_from(">H", data, k)[0]
        total = (total + word) & 0xFFFF
        inverse = (inverse + (word ^ 0xFFFF)) & 0xFFFF
    return (0 if total == 0xFFFF else total), (0 if inverse == 0xFFFF else inverse)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("out")
    parser.add_argument("files", nargs="+", help=".gci files, each optionally after --rename N")
    args, rest = parser.parse_known_args()
    items, rename = [], None
    for token in args.files + rest:
        if token == "--rename":
            rename = "pending"
        elif rename == "pending":
            rename = int(token)
        else:
            items.append((token, rename))
            rename = None

    blocks = SIZE_MBIT * 0x10
    card = bytearray(b"\xff" * (blocks * BLOCK))
    header = bytearray(BLOCK)
    struct.pack_into(">HH", header, 0x22, SIZE_MBIT, 0)  # size in Mbit, encoding
    struct.pack_into(">HH", header, 0x1FC, *checksum(header[:0x1FC]))
    directory = bytearray(b"\xff" * BLOCK)
    table = bytearray(BLOCK)
    block = FIRST_DATA_BLOCK
    for index, (path, number) in enumerate(items):
        gci = open(path, "rb").read()
        count = (len(gci) - 0x40) // BLOCK
        if block + count > blocks:
            raise SystemExit(f"{path}: the card is full")
        entry = bytearray(gci[:0x40])
        if number is not None:
            name = b"SA_LEGENDS.%03d" % number
            entry[0x08:0x28] = name + b"\0" * (0x20 - len(name))
        struct.pack_into(">HH", entry, 0x36, block, count)
        directory[index * 0x40:(index + 1) * 0x40] = entry
        for k in range(count):
            following = 0xFFFF if k == count - 1 else block + k + 1
            struct.pack_into(">H", table, 0x0A + (block + k - FIRST_DATA_BLOCK) * 2, following)
            card[(block + k) * BLOCK:(block + k + 1) * BLOCK] = gci[0x40 + k * BLOCK:0x40 + (k + 1) * BLOCK]
        block += count
    struct.pack_into(">H", directory, 0x1FFA, 0)  # update counter
    struct.pack_into(">HH", directory, 0x1FFC, *checksum(directory[:0x1FFC]))
    struct.pack_into(">HHH", table, 0x04, 0, blocks - block, block - 1)  # counter, free, last
    struct.pack_into(">HH", table, 0x00, *checksum(table[0x04:]))
    card[0:BLOCK] = header
    card[BLOCK:2 * BLOCK] = card[2 * BLOCK:3 * BLOCK] = directory
    card[3 * BLOCK:4 * BLOCK] = card[4 * BLOCK:5 * BLOCK] = table
    with open(args.out, "wb") as out:
        out.write(card)
    print(f"{args.out}: {len(items)} files, {blocks - block} blocks free")


if __name__ == "__main__":
    main()
