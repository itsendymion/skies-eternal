#!/usr/bin/env python3
"""Build a texture pack (docs/texture-packs.md) from images keyed by model file and texture.

The port's --textures loads Dolphin-named replacements, tex1_{w}x{h}_{hash}[_{tlut}]_{fmt}.png,
where hash is XXH64 (seed 0) over the base level of the texture's GX data as the game binds it.
Every model file (.mld) ends in a texture archive of GVR images whose payload is that GX data
(src/formats/texture_data.c), so the names can be worked out from the files alone, without
running the game.

  index  <extracted disc dir> -o index.json [--cache <dir>] [--skip <subfolder>]
      List every texture in every .mld under the folder: file, texture name, size, GX format
      and the name the port looks up.
  build  --index index.json --source <folder> -o <pack dir>
      Copy replacement images into a pack under their lookup names. Images are found under
      <folder> as described in docs/texture-packs.md ("Building a pack").
  check  --index index.json --dumps <dir>/texture_dumps
      Compare the index with a --dump-textures run: how many dumped names it predicts.

Everything this reads or writes comes from the user's disc and stays on the user's machine.
"""

import argparse
import json
import os
import re
import shutil
import struct
import sys

# --- XXH64, as aurora (and Dolphin) name textures with it ------------------------------

_P1 = 11400714785074694791
_P2 = 14029467366897019727
_P3 = 1609587929392839161
_P4 = 9650029242287828579
_P5 = 2870177450012600261
_M = (1 << 64) - 1


def _rotl(x, r):
    return ((x << r) | (x >> (64 - r))) & _M


def _round(acc, lane):
    acc = (acc + lane * _P2) & _M
    return (_rotl(acc, 31) * _P1) & _M


def _merge(acc, val):
    acc ^= _round(0, val)
    return (acc * _P1 + _P4) & _M


def xxh64(data, seed=0):
    n = len(data)
    i = 0
    if n >= 32:
        v1 = (seed + _P1 + _P2) & _M
        v2 = (seed + _P2) & _M
        v3 = seed
        v4 = (seed - _P1) & _M
        limit = n - 32
        while i <= limit:
            a, b, c, d = struct.unpack_from("<4Q", data, i)
            v1, v2, v3, v4 = _round(v1, a), _round(v2, b), _round(v3, c), _round(v4, d)
            i += 32
        h = (_rotl(v1, 1) + _rotl(v2, 7) + _rotl(v3, 12) + _rotl(v4, 18)) & _M
        h = _merge(_merge(_merge(_merge(h, v1), v2), v3), v4)
    else:
        h = (seed + _P5) & _M
    h = (h + n) & _M
    while i + 8 <= n:
        (k,) = struct.unpack_from("<Q", data, i)
        h ^= _round(0, k)
        h = (_rotl(h, 27) * _P1 + _P4) & _M
        i += 8
    if i + 4 <= n:
        (k,) = struct.unpack_from("<I", data, i)
        h ^= (k * _P1) & _M
        h = (_rotl(h, 23) * _P2 + _P3) & _M
        i += 4
    while i < n:
        h ^= (data[i] * _P5) & _M
        h = (_rotl(h, 11) * _P1) & _M
        i += 1
    h ^= h >> 33
    h = (h * _P2) & _M
    h ^= h >> 29
    h = (h * _P3) & _M
    h ^= h >> 32
    return h


# --- GX texture sizes (GXGetTexBufferSize, base level) ----------------------------------

# format: (block width, block height, bytes per block)
_BLOCKS = {
    0x0: (8, 8, 32),   # I4
    0x1: (8, 4, 32),   # I8
    0x2: (8, 4, 32),   # IA4
    0x3: (4, 4, 32),   # IA8
    0x4: (4, 4, 32),   # RGB565
    0x5: (4, 4, 32),   # RGB5A3
    0x6: (4, 4, 64),   # RGBA8
    0x8: (8, 8, 32),   # CI4
    0x9: (8, 4, 32),   # CI8
    0xA: (4, 4, 32),   # CI14X2
    0xE: (8, 8, 32),   # CMPR
}
_PALETTED = {0x8, 0x9, 0xA}


def base_level_size(fmt, width, height):
    bw, bh, size = _BLOCKS[fmt]
    return ((width + bw - 1) // bw) * ((height + bh - 1) // bh) * size


def lookup_name(fmt, width, height, digest):
    if fmt in _PALETTED:
        # "$" matches any palette: the archive's palettes are bound separately.
        return f"tex1_{width}x{height}_{digest:016x}_$_{fmt}.png"
    return f"tex1_{width}x{height}_{digest:016x}_{fmt}.png"


# --- AKLZ (as tools/audio/song_maps.py) ----------------------------------------------


def aklz(data):
    """AKLZ: "AKLZ", magic 0x7E3F5164, version, big-endian unpacked size, then LZSS with
    flag bytes read LSB first (1 = literal), 12-bit offsets into a 4 KB window that starts
    zeroed with its write position at 0xFEE, lengths 3..18."""
    if data[:4] != b"AKLZ":
        return data
    size = struct.unpack(">I", data[12:16])[0]
    window = bytearray(4096)
    pos = 0xFEE
    out = bytearray()
    i = 16
    n = len(data)
    while len(out) < size and i < n:
        flags = data[i]
        i += 1
        for bit in range(8):
            if len(out) >= size or i >= n:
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


# --- Model files ------------------------------------------------------------------------


def parse_gvr(image):
    """(global index, format word, width, height, payload offset) of one GVR image."""
    pos = 0
    gindex = None
    while pos + 8 <= len(image):
        tag = image[pos:pos + 4]
        if tag in (b"GCIX", b"GBIX"):
            (length,) = struct.unpack_from("<I", image, pos + 4)
            if length > 0x100:
                return None
            (gindex,) = struct.unpack_from(">I", image, pos + 8)
            pos += 8 + length
            continue
        if tag == b"GVRT":
            word, width, height = struct.unpack_from(">IHH", image, pos + 8)
            return gindex, word, width, height, pos + 0x10
        return None
    return None


def textures_in_mld(data):
    """Yield (name, global index, format, flags, width, height, GX base level bytes)."""
    if len(data) < 0x14:
        return
    (table,) = struct.unpack_from(">I", data, 0x10)
    if table == 0 or table + 4 > len(data):
        return
    (count,) = struct.unpack_from(">I", data, table)
    if count == 0 or count > 4096 or table + 4 + count * 0x2C > len(data):
        return
    entries = []
    for k in range(count):
        off = table + 4 + k * 0x2C
        name = data[off:off + 0x20].split(b"\0", 1)[0].decode("latin-1")
        (size,) = struct.unpack_from(">I", data, off + 0x28)
        entries.append((name, size))
    pos = table + 4 + count * 0x2C
    while pos < len(data) and data[pos] == 0:
        pos += 1
    for name, size in entries:
        image = data[pos:pos + size]
        pos += size
        parsed = parse_gvr(image)
        if parsed is None:
            continue
        gindex, word, width, height, start = parsed
        fmt = word & 0xFF
        flags = (word >> 8) & 0xFF
        if fmt not in _BLOCKS or width == 0 or height == 0:
            continue
        texels = start
        if fmt in _PALETTED and flags & 0x08:
            # An internal palette comes before the texels: 16 or 256 entries of 2 bytes.
            texels += (16 if fmt == 0x8 else 256) * 2
        length = base_level_size(fmt, width, height)
        if texels + length > len(image):
            continue
        yield name, gindex, fmt, flags, width, height, image[texels:texels + length]


def index_file(path):
    with open(path, "rb") as f:
        data = aklz(f.read())
    rows = []
    for name, gindex, fmt, flags, width, height, texels in textures_in_mld(data):
        rows.append({
            "texture": name,
            "global_index": gindex,
            "format": fmt,
            "flags": flags,
            "width": width,
            "height": height,
            "lookup": lookup_name(fmt, width, height, xxh64(texels)),
        })
    return rows


def command_index(args):
    """Index every model file; with --cache, one JSON per file is kept so that an
    interrupted run picks up where it stopped (decompression is the slow part)."""
    rows = []
    skip = {s.strip("/") for s in args.skip}
    for dirpath, dirnames, filenames in os.walk(args.extracted):
        dirnames[:] = sorted(d for d in dirnames
                             if os.path.relpath(os.path.join(dirpath, d), args.extracted) not in skip)
        for filename in sorted(filenames):
            if not filename.lower().endswith(".mld"):
                continue
            path = os.path.join(dirpath, filename)
            rel = os.path.relpath(path, args.extracted).replace(os.sep, "/")
            cached = os.path.join(args.cache, rel + ".json") if args.cache else None
            if cached and os.path.exists(cached):
                with open(cached) as f:
                    found = json.load(f)
            else:
                found = index_file(path)
                if cached:
                    os.makedirs(os.path.dirname(cached), exist_ok=True)
                    with open(cached, "w") as f:
                        json.dump(found, f)
            rows.extend(dict(file=rel, **row) for row in found)
    with open(args.output, "w") as f:
        json.dump(rows, f, indent=1)
    files = len({r["file"] for r in rows})
    print(f"{len(rows)} textures in {files} model files -> {args.output}")


def load_index(path):
    with open(path) as f:
        rows = json.load(f)
    by_key = {}
    for row in rows:
        stem = row["file"].rsplit("/", 1)[-1].rsplit(".", 1)[0].lower()
        by_key.setdefault((row["file"].lower(), row["texture"].lower()), row)
        by_key.setdefault((stem, row["texture"].lower()), row)
    return rows, by_key


_VERSION = re.compile(r"-v(\d+)")


def _batch_records(batch):
    """{candidate image name: model file} from the JSON records at the top of a batch
    folder that pair a "candidate_path" with an "archive_relative_path" (the cast
    batches, whose images are named by character rather than by model file)."""
    records = {}

    def walk(node):
        if isinstance(node, dict):
            image, archive = node.get("candidate_path"), node.get("archive_relative_path")
            if isinstance(image, str) and isinstance(archive, str):
                records.setdefault(os.path.basename(image), archive)
            for value in node.values():
                walk(value)
        elif isinstance(node, list):
            for value in node:
                walk(value)

    for name in sorted(os.listdir(batch)):
        if name.endswith(".json"):
            try:
                with open(os.path.join(batch, name)) as f:
                    walk(json.load(f))
            except (OSError, ValueError):
                pass
    return records


def find_candidates(source):
    """(model file or stem, texture name, image path, from a batch) for each image.

    Two layouts are understood: an image named <stem>__<texture>__<anything>.png with a
    contexts/<stem>__<texture>__*.json beside its folder naming "source_archive", or a
    JSON record at the top of the batch naming its "archive_relative_path" (the layouts
    of the repaint batches), and plain <file stem>/<texture>.png folders.
    """
    found = []
    records = {}
    for dirpath, dirnames, filenames in os.walk(source):
        dirnames.sort()
        for filename in sorted(filenames):
            if not filename.lower().endswith(".png"):
                continue
            path = os.path.join(dirpath, filename)
            parts = filename[:-4].split("__")
            if len(parts) >= 3 and os.path.basename(dirpath) == "candidates":
                archive = parts[0]
                contexts = os.path.join(os.path.dirname(dirpath), "contexts")
                if os.path.isdir(contexts):
                    for ctx in sorted(os.listdir(contexts)):
                        if ctx.startswith(f"{parts[0]}__{parts[1]}__") and ctx.endswith(".json"):
                            try:
                                with open(os.path.join(contexts, ctx)) as f:
                                    archive = json.load(f).get("source_archive") or archive
                            except (OSError, ValueError):
                                pass
                            break
                if archive == parts[0]:
                    batch = os.path.dirname(dirpath)
                    if batch not in records:
                        records[batch] = _batch_records(batch)
                    archive = records[batch].get(filename, archive)
                found.append((archive, parts[1], path, True))
            elif len(parts) == 1 and dirpath != source:
                found.append((os.path.basename(dirpath), parts[0], path, False))
    return found


def _preference(path):
    match = _VERSION.search(os.path.basename(path))
    return (int(match.group(1)) if match else 0, os.path.getmtime(path))


def command_build(args):
    _, by_key = load_index(args.index)
    chosen = {}
    unmatched = []
    for archive, texture, path, batch in find_candidates(args.source):
        key = archive.lower()
        row = by_key.get((key, texture.lower()))
        if row is None:
            stem = key.rsplit("/", 1)[-1].rsplit(".", 1)[0]
            row = by_key.get((stem, texture.lower()))
        if row is None:
            if batch:  # any other PNG under the source may be a preview or a sheet
                unmatched.append({"archive": archive, "texture": texture, "image": path})
            continue
        current = chosen.get(row["lookup"])
        if current is None or _preference(path) > _preference(current[1]):
            chosen[row["lookup"]] = (row, path)
    os.makedirs(args.output, exist_ok=True)
    manifest = []
    for lookup, (row, path) in sorted(chosen.items()):
        folder = os.path.join(args.output, row["file"].rsplit(".", 1)[0])
        os.makedirs(folder, exist_ok=True)
        target = os.path.join(folder, lookup)
        if os.path.exists(target):
            os.remove(target)
        try:
            os.link(path, target)  # a pack of thousands of 4x images: share, don't copy
        except OSError:
            shutil.copy2(path, target)
        manifest.append({"lookup": lookup, "file": row["file"], "texture": row["texture"], "image": path})
    with open(os.path.join(args.output, "manifest.json"), "w") as f:
        json.dump({"textures": manifest, "unmatched": unmatched}, f, indent=1)
    print(f"{len(manifest)} textures -> {args.output}; {len(unmatched)} images matched nothing "
          f"(listed in manifest.json)")


def command_check(args):
    rows, _ = load_index(args.index)
    predicted = {r["lookup"].lower() for r in rows}
    dumped = set()
    for dirpath, _, filenames in os.walk(args.dumps):
        for filename in filenames:
            if filename.startswith("tex1_"):
                dumped.add(filename)

    def key(name):
        # Compare size, texture hash and format; the dump names the real palette hash.
        parts = name.rsplit(".", 1)[0].split("_")
        parts = [p for p in parts if p not in ("m", "arb")]
        return (parts[1], parts[2], parts[-1])

    want = {key(p) for p in predicted}
    hit = sum(1 for d in dumped if key(d.lower()) in want)
    print(f"{hit} of {len(dumped)} dumped textures have a predicted name")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("index")
    p.add_argument("extracted")
    p.add_argument("-o", "--output", default="texture-index.json")
    p.add_argument("--cache", help="folder for per-file results, to resume an interrupted run")
    p.add_argument("--skip", action="append", default=[], help="a subfolder to leave out (repeatable)")
    p.set_defaults(run=command_index)
    p = sub.add_parser("build")
    p.add_argument("--index", required=True)
    p.add_argument("--source", required=True)
    p.add_argument("-o", "--output", required=True)
    p.set_defaults(run=command_build)
    p = sub.add_parser("check")
    p.add_argument("--index", required=True)
    p.add_argument("--dumps", required=True)
    p.set_defaults(run=command_check)
    args = parser.parse_args()
    args.run(args)


if __name__ == "__main__":
    sys.exit(main())
