#!/usr/bin/env python3
"""The game's font, FontData.US, as texture-pack images (docs/texture-packs.md, "The font").

Each glyph is its own 24x24 I4 texture (0x120 bytes, or run-length coded), which
text_draw_queued_character copies into a ring slot and binds as it draws the character. So
every glyph has one pack name, worked out here from the file without running the game:
XXH64 of its 0x120 bytes, as pack.py names any texture. Table 0 holds the ASCII codes
0x20-0x7F two to a texture (text_find_glyph takes glyph (code - 0x20) / 2;
text_place_character_quad draws the left 12x24 half for an even code, the right half for
an odd one, and moves the pen 12), table 1 the double-byte codes, one 24x24 glyph each.

  index  FontData.US -o font.json [--dumps <dir>]
      Every glyph: table, index, the characters it draws (table 0), run-length flag and
      pack name; with --dumps, how many of the 24x24 I4 names a --dump-textures run holds
      it predicts.
  sheet  FontData.US -o sheet.png [--table N] [--zoom Z]
      The glyphs of a table, numbered, white on grey.
  strip  FontData.US --chars TEXT -o strip.png [--glyphs T:I,...]
      The table-0 textures that draw TEXT's characters (each with its pair partner), and
      any table-1 glyphs listed, side by side at 1x as one RGBA image, for text_redraw.py
      to redraw like any texture; strip.json beside it maps each 24-texel slot back to its
      pack name and lists its 12x24 cells (table 0) or 24x24 cell (table 1).
  split  strip-4x.png --map strip.json -o <dir>
      Cut a redrawn strip back into one image per texture under its pack name, with the
      colour set to the coverage as the I4 texture expands (I in R, G, B and A).
  codes  --disc <extracted dir> -o codes.json
      The double-byte codes the game's English text uses, and the table-1 glyph each draws:
      every file that can hold text (the field scripts, main.dol and the rest, AKLZ
      unpacked) is cut into strings, a string with English in it (at least three ASCII
      letters, no fewer than its double-byte codes) is read as the text decoder reads it
      (lead bytes 0x81-0x98), and each code goes through text_find_glyph's range and
      special tables, read from main.dol. --glyphs of `strip` takes the result's list.

Everything this reads or writes comes from the user's disc and stays on the user's machine.
"""

import argparse
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pack  # noqa: E402

BITMAP = 0x120  # 24x24 I4
SIZE = 24
CELL = 12  # a table-0 character's half of its texture


def expand(data, offset):
    """text_expand_glyph: (value, count) byte pairs up to 0x120 bytes."""
    out = bytearray()
    while len(out) < BITMAP:
        value, count = data[offset], data[offset + 1]
        out += bytes([value]) * count
        offset += 2
    return bytes(out[:BITMAP])


def glyphs(data):
    """Every glyph of the file: (table, index, run-length flag, its 0x120 bytes)."""
    if data[:4] != b"AFNT":
        raise ValueError("not FontData.US: no AFNT magic")
    tables, count = struct.unpack_from(">II", data, 8)
    for t in range(count):
        offset, n = struct.unpack_from(">II", data, tables + 8 * t)
        for i in range(n):
            flag, _, bitmap = struct.unpack_from(">HHI", data, offset + 8 * i)
            yield t, i, flag != 0, expand(data, bitmap) if flag else bytes(data[bitmap:bitmap + BITMAP])


def decode_i4(texels):
    """24x24 I4 (8x8 tiles, high nibble first) as rows of 0..255."""
    img = [[0] * SIZE for _ in range(SIZE)]
    k = 0
    for ty in range(SIZE // 8):
        for tx in range(SIZE // 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    b = texels[k]
                    k += 1
                    img[ty * 8 + y][tx * 8 + x] = (b >> 4) * 17
                    img[ty * 8 + y][tx * 8 + x + 1] = (b & 15) * 17
    return img


def _read(path):
    with open(path, "rb") as f:
        return f.read()


def name_of(texels):
    return pack.lookup_name(0, SIZE, SIZE, pack.xxh64(texels))


def chars_of(table, index):
    if table != 0:
        return None
    return "".join(chr(0x20 + 2 * index + k) for k in range(2))


RANGES = 0x802F6758  # lbl_802F6758: 4 x {u16 low, high, table, base}
SPECIALS = 0x802F6778  # lbl_802F6778: 15 x {u16 code, index}, table 1
WORD = re.compile(rb"[a-z]*[aeiou][a-z]*[a-z]{2}|[a-z]{2}[aeiou]")
ESCAPE = re.compile(rb"\\\\[a-z]")
NO_TEXT = (".mld", ".mlk", ".dsp", ".samp", ".gvr", ".tpl", ".img", ".US")


def dol_read(dol, address, size):
    offsets, addresses, sizes = (struct.unpack_from(">18I", dol, k) for k in (0, 0x48, 0x90))
    for offset, start, length in zip(offsets, addresses, sizes):
        if start <= address and address + size <= start + length:
            return dol[offset + address - start:offset + address - start + size]
    raise ValueError(f"0x{address:08X} is in no section of main.dol")


def glyph_lookup(dol):
    """text_find_glyph for a double-byte code: (table, index), or None."""
    ranges = [struct.unpack_from(">4H", dol_read(dol, RANGES, 32), 8 * k) for k in range(4)]
    specials = dict(struct.unpack_from(">2H", dol_read(dol, SPECIALS, 60), 4 * k) for k in range(15))

    def find(code):
        for low, high, table, base in ranges:
            if low <= code <= high:
                return table, base + code - low
        return (1, specials[code]) if code in specials else None
    return find


def text_codes(data):
    """The double-byte codes in the English text of `data`: runs of text bytes (printable
    ASCII, 0x7F, newline, and Shift-JIS pairs as the decoder reads them), at least 12 bytes
    long, mostly lower-case English (lower-case letters at least 40% of the ASCII and six
    or more, a lower-case word with a vowel, two spaces or more; a space inside a field
    script's message is 0x7F), with at least four ASCII bytes to every pair; or a field
    script message however short (it has a \\h( speaker or ends in \\e or \\c) with three
    ASCII bytes to every pair and three lower-case letters besides its escapes (the scripts
    keep the developers' Japanese test messages too)."""
    k, n = 0, len(data)
    while k < n:
        start, codes, ascii_count = k, [], 0
        while k < n:
            b = data[k]
            if 0x20 <= b <= 0x7F or b == 0x0A:
                ascii_count += 1
                k += 1
            elif 0x81 <= b <= 0x98 and k + 1 < n and 0x40 <= data[k + 1] <= 0xFC and data[k + 1] != 0x7F:
                codes.append(b << 8 | data[k + 1])
                k += 2
            else:
                break
        run = data[start:k]
        k = max(k, start + 1)
        lower = sum(0x61 <= b <= 0x7A for b in ESCAPE.sub(b"", run))
        message = (codes and lower >= 3 and ascii_count >= 3 * len(codes)
                   and (b"\\h(" in run or run.endswith((b"\\e", b"\\c"))))
        if message or (codes and len(run) >= 12 and ascii_count >= 4 * len(codes) and lower >= 6
                and lower >= 0.4 * ascii_count and run.count(b" ") + run.count(b"\x7f") >= 2
                and WORD.search(run)):
            yield run, codes


def _scan(path):
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripting"))
    import fieldscript
    data = fieldscript.aklz(_read(path))
    return path, list(text_codes(data))


def command_codes(args):
    import collections
    from concurrent.futures import ProcessPoolExecutor
    dol = None
    paths, seen = [], set()
    for root, dirs, files in os.walk(args.disc):
        dirs.sort()
        for f in sorted(files):
            if f.endswith(NO_TEXT):
                continue
            p = os.path.join(root, f)
            key = (f, os.path.getsize(p))  # the disc holds some folders twice
            if key in seen:
                continue
            seen.add(key)
            paths.append(p)
            if f == "main.dol":
                dol = _read(p)
    if dol is None:
        raise SystemExit("no main.dol under --disc")
    find = glyph_lookup(dol)
    data = _read(args.font) if args.font else None
    table = {(t, i): texels for t, i, _, texels in glyphs(data)} if data else {}
    uses = collections.defaultdict(lambda: {"count": 0, "files": set(), "example": None})
    with ProcessPoolExecutor() as ex:
        for path, found in ex.map(_scan, paths, chunksize=8):
            for string, codes in found:
                for code in codes:
                    u = uses[code]
                    u["count"] += 1
                    u["files"].add(os.path.relpath(path, args.disc))
                    if u["example"] is None:
                        u["example"] = string.decode("shift_jis", "replace")[:80]
    out = []
    for code in sorted(uses):
        u = uses[code]
        glyph = find(code)
        entry = {"code": f"0x{code:04X}", "char": bytes([code >> 8, code & 255]).decode("shift_jis", "replace"),
                 "glyph": list(glyph) if glyph else None, "count": u["count"], "files": len(u["files"]),
                 "example": u["example"]}
        if glyph and glyph in table:
            entry["name"] = name_of(table[glyph])
            entry["blank"] = not any(table[glyph])
        out.append(entry)
    drawn = sorted({tuple(e["glyph"]) for e in out if e["glyph"] and not e.get("blank")})
    with open(args.output, "w") as f:
        json.dump({"codes": out, "glyphs": [f"{t}:{i}" for t, i in drawn]}, f, indent=1, ensure_ascii=False)
    print(f"{len(paths)} files, {len(out)} double-byte codes in English text, {len(drawn)} glyphs with ink"
          + ("" if data else " (pass --font to tell blank glyphs apart)"))


def command_index(args):
    data = _read(args.font)
    entries = []
    for t, i, flag, texels in glyphs(data):
        entries.append({"table": t, "index": i, "chars": chars_of(t, i), "rle": flag, "name": name_of(texels),
                        "blank": not any(texels)})
    names = {e["name"] for e in entries}
    per_table = {}
    for e in entries:
        s = per_table.setdefault(e["table"], {"glyphs": 0, "names": set(), "blank": 0})
        s["glyphs"] += 1
        s["names"].add(e["name"])
        s["blank"] += e["blank"]
    for t, s in sorted(per_table.items()):
        print(f"table {t}: {s['glyphs']} glyphs, {len(s['names'])} distinct textures, {s['blank']} blank")
    print(f"{len(names)} pack names in all")
    if args.dumps:
        dumped = {os.path.splitext(f)[0] + ".png" for f in os.listdir(args.dumps)
                  if f.startswith("tex1_24x24_") and f.endswith(("_0.png", "_0.dds"))}
        print(f"dumps: {len(dumped)} 24x24 I4 textures, {len(dumped & names)} of them glyphs of the font")
    with open(args.output, "w") as f:
        json.dump({"glyphs": entries}, f, indent=1)


def _image(rows_list, gap=0, grey=0):
    """The glyphs side by side: as the I4 texture expands (I in R, G, B and A), or
    white on `grey`."""
    from PIL import Image
    w = len(rows_list) * (SIZE + gap)
    img = Image.new("RGBA", (w, SIZE), (grey, grey, grey, 255 if grey else 0))
    for n, rows in enumerate(rows_list):
        for y in range(SIZE):
            for x in range(SIZE):
                v = rows[y][x]
                img.putpixel((n * (SIZE + gap) + x, y), (max(v, grey),) * 3 + (255,) if grey else (v, v, v, v))
    return img


def command_sheet(args):
    from PIL import Image, ImageDraw
    data = _read(args.font)
    rows = [(i, decode_i4(texels)) for t, i, _, texels in glyphs(data) if t == args.table]
    cols, z = 32, args.zoom
    cw, ch = (SIZE + 2) * z, (SIZE + 2) * z + 12
    sheet = Image.new("RGB", (cols * cw, (len(rows) + cols - 1) // cols * ch), (40, 40, 40))
    draw = ImageDraw.Draw(sheet)
    for n, (i, img) in enumerate(rows):
        tile = _image([img], grey=1).convert("RGB").resize((SIZE * z, SIZE * z), Image.NEAREST)
        x, y = n % cols * cw, n // cols * ch
        sheet.paste(tile, (x, y + 12))
        draw.text((x, y), str(i), fill=(200, 200, 200))
    sheet.save(args.output)


def command_strip(args):
    data = _read(args.font)
    table = {(t, i): texels for t, i, _, texels in glyphs(data)}
    picks = []
    for ch in args.chars:
        code = ord(ch)
        if not 0x20 < code < 0x80:
            continue  # the space is never drawn (text_draw_queued_record moves the pen)
        key = (0, (code - 0x20) // 2)
        if key not in picks:
            picks.append(key)
    for item in (args.glyphs or "").split(","):
        if item:
            t, i = map(int, item.split(":"))
            if (t, i) not in picks:
                picks.append((t, i))
    picks.sort()
    slots, rows_list = [], []
    for n, (t, i) in enumerate(picks):
        texels = table[(t, i)]
        rows_list.append(decode_i4(texels))
        x = n * SIZE
        cells = [[x, 0, x + CELL, SIZE], [x + CELL, 0, x + SIZE, SIZE]] if t == 0 else [[x, 0, x + SIZE, SIZE]]
        slots.append({"table": t, "index": i, "chars": chars_of(t, i), "name": name_of(texels), "x": x, "cells": cells})
    _image(rows_list).save(args.output)
    text = "".join(s["chars"] if s["chars"] else "?" for s in slots)
    with open(os.path.splitext(args.output)[0] + ".json", "w") as f:
        json.dump({"strip": os.path.basename(args.output), "text": text, "slots": slots}, f, indent=1)
    print(f"{len(slots)} textures, {SIZE * len(slots)}x{SIZE}: {text}")


def command_split(args):
    import numpy as np
    from PIL import Image
    with open(args.map) as f:
        spec = json.load(f)
    img = np.asarray(Image.open(args.strip).convert("RGBA"))
    s = img.shape[0] // SIZE
    os.makedirs(args.output, exist_ok=True)
    for slot in spec["slots"]:
        x = slot["x"] * s
        cover = img[:, x:x + SIZE * s, 3]
        out = np.dstack([cover, cover, cover, cover])
        Image.fromarray(out, "RGBA").save(os.path.join(args.output, slot["name"]))
    print(f"{len(spec['slots'])} textures at {SIZE * s}x{SIZE * s} in {args.output}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("index")
    p.add_argument("font")
    p.add_argument("-o", "--output", required=True)
    p.add_argument("--dumps", help="a --dump-textures folder (texture_dumps) to check the names against")
    p = sub.add_parser("sheet")
    p.add_argument("font")
    p.add_argument("-o", "--output", required=True)
    p.add_argument("--table", type=int, default=0)
    p.add_argument("--zoom", type=int, default=2)
    p = sub.add_parser("strip")
    p.add_argument("font")
    p.add_argument("--chars", default="")
    p.add_argument("--glyphs", help="table-1 (or any) glyphs as TABLE:INDEX,...")
    p.add_argument("-o", "--output", required=True)
    p = sub.add_parser("split")
    p.add_argument("strip")
    p.add_argument("--map", required=True)
    p.add_argument("-o", "--output", required=True)
    p = sub.add_parser("codes")
    p.add_argument("--disc", required=True, help="the extracted disc (holds sys/main.dol and files/)")
    p.add_argument("--font", help="FontData.US, to name each glyph and leave out the blank ones")
    p.add_argument("-o", "--output", required=True)
    args = ap.parse_args(argv)
    return {"codes": command_codes, "index": command_index, "sheet": command_sheet, "strip": command_strip, "split": command_split}[args.command](args) or 0


if __name__ == "__main__":
    sys.exit(main())
