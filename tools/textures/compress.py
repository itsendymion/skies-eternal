#!/usr/bin/env python3
"""Make a GPU-compressed copy of a PNG texture pack (docs/texture-packs.md, "Compressed packs").

A pack painted at 4x is about 10 GB of PNG. This writes the same pack as DDS files of
ASTC blocks, which the GPU samples as they are: no PNG decode when a texture first shows,
a quarter of the memory of RGBA, and every level of the mip chain built here, offline, so
a big painting drawn small doesn't shimmer. The PNG pack stays the source; the compressed
pack is a second folder that --textures loads like any other.

  build    <png pack> -o <out dir> [--format astc4x4|astc8x8] [--quality medium] [--jobs N]
      Write <out dir>/<same subfolder>/<same stem>.dds for every PNG. A PNG already
      converted with the same settings, whose size and modification time are what they
      were then, is skipped, so a rerun after the pack changes (or from a copy of it that
      kept the times) only redoes what changed. A PNG whose size isn't a
      whole number of blocks is copied as it is. Other files (manifest.json) are copied.
      Writes <out dir>/compressed.json: settings, counts, sizes in and out.
  compare  <png pack> <dds pack> [--sample N] [--crops <dir>]
      Decode a sample of the DDS files back and measure them against their PNGs (PSNR of
      colour and alpha, worst block), and optionally write side-by-side crops.
  info     <file.dds>
      Print a DDS file's format, size and mip levels.

Formats (aurora reads both from DDS; the GPU needs the TextureCompressionASTC feature,
which Apple silicon Macs and Android's Adreno and Mali GPUs have, and most Windows and
Linux desktop GPUs do not):

  astc4x4  8 bits per texel (16 bytes per 4x4 block). Close to the PNG; the default.
  astc8x8  2 bits per texel. A quarter of astc4x4's size, visibly softer. A texture whose
           size isn't a multiple of 8 falls back to astc4x4.
  auto     astc8x8 for each texture that comes back from it within --min-psnr of the PNG
           (flat colour, soft gradients), astc4x4 for the rest.

Needs `pip install astc-encoder-py pillow numpy`. Everything this reads or writes is the
user's own pack and stays on the user's machine; no texture goes in git.
"""

import argparse
import json
import os
import random
import shutil
import struct
import sys
import time
from concurrent.futures import ProcessPoolExecutor, as_completed

# --- DDS ------------------------------------------------------------------------------

DDS_MAGIC = b"DDS "
DDSD_CAPS = 0x1
DDSD_HEIGHT = 0x2
DDSD_WIDTH = 0x4
DDSD_PIXELFORMAT = 0x1000
DDSD_MIPMAPCOUNT = 0x20000
DDSD_LINEARSIZE = 0x80000
DDPF_FOURCC = 0x4
DDSCAPS_COMPLEX = 0x8
DDSCAPS_TEXTURE = 0x1000
DDSCAPS_MIPMAP = 0x400000
DX10_FOURCC = b"DX10"
D3D10_RESOURCE_DIMENSION_TEXTURE2D = 3

# DXGI codes aurora's DDS reader maps (aurora lib/gfx/dds_io.cpp, resolve_dx10_format).
# ASTC has no official DXGI code; these are the ones aurora (and several tools) use, and
# test_compress.py checks them against aurora's source.
FORMATS = {
    "astc4x4": {"dxgi": 134, "block": (4, 4), "bytes": 16},
    "astc8x8": {"dxgi": 162, "block": (8, 8), "bytes": 16},
}
DXGI_NAMES = {134: "astc4x4", 162: "astc8x8", 98: "bc7", 71: "bc1", 77: "bc3", 28: "rgba8"}


def level_sizes(width, height, mips):
    """The (width, height) of each mip level, halving down to 1."""
    out = []
    for level in range(mips):
        out.append((max(width >> level, 1), max(height >> level, 1)))
    return out


def full_mip_count(width, height):
    count = 1
    while width > 1 or height > 1:
        width = max(width >> 1, 1)
        height = max(height >> 1, 1)
        count += 1
    return count


def block_bytes(fmt, width, height):
    bw, bh = FORMATS[fmt]["block"]
    return -(-width // bw) * -(-height // bh) * FORMATS[fmt]["bytes"]


def dds_header(fmt, width, height, mips):
    """A DDS header with a DX10 extension for a 2D texture of `mips` levels."""
    flags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_LINEARSIZE
    caps = DDSCAPS_TEXTURE
    if mips > 1:
        flags |= DDSD_MIPMAPCOUNT
        caps |= DDSCAPS_COMPLEX | DDSCAPS_MIPMAP
    pixel_format = struct.pack("<II4s5I", 32, DDPF_FOURCC, DX10_FOURCC, 0, 0, 0, 0, 0)
    header = struct.pack("<7I", 124, flags, height, width, block_bytes(fmt, width, height), 0, mips)
    header += b"\0" * 44 + pixel_format + struct.pack("<5I", caps, 0, 0, 0, 0)
    assert len(header) == 124
    dx10 = struct.pack("<5I", FORMATS[fmt]["dxgi"], D3D10_RESOURCE_DIMENSION_TEXTURE2D, 0, 1, 0)
    return DDS_MAGIC + header + dx10


def read_dds(data):
    """(format name, width, height, mips, payload offset) of a DDS made by this tool or a
    DX10 DDS like it. Raises ValueError for anything else."""
    if len(data) < 148 or data[:4] != DDS_MAGIC:
        raise ValueError("not a DDS file")
    size, _flags, height, width, _linear, _depth, mips = struct.unpack_from("<7I", data, 4)
    if size != 124:
        raise ValueError("bad DDS header size")
    _pf_size, pf_flags, fourcc = struct.unpack_from("<II4s", data, 76)
    if not pf_flags & DDPF_FOURCC or fourcc != DX10_FOURCC:
        raise ValueError("not a DX10 DDS")
    dxgi, dimension, _misc, array_size, _misc2 = struct.unpack_from("<5I", data, 128)
    if dimension != D3D10_RESOURCE_DIMENSION_TEXTURE2D or array_size != 1:
        raise ValueError("not a single 2D texture")
    return DXGI_NAMES.get(dxgi, f"dxgi{dxgi}"), width, height, max(mips, 1), 148


# --- Mip levels -------------------------------------------------------------------------


def next_level(rgba):
    """The next mip level of an RGBA uint8 array: each texel the 2x2 average of the level
    above (an odd edge repeats its last texel). Colour is averaged by alpha where any of the
    four is visible, so transparent texels don't darken an edge, and plainly where none is,
    so a cut-out's hidden colour survives for bilinear filtering at the edge."""
    import numpy as np

    h, w = rgba.shape[:2]
    nh, nw = max(h >> 1, 1), max(w >> 1, 1)
    ys = np.minimum(np.arange(nh * 2), h - 1).reshape(nh, 2)
    xs = np.minimum(np.arange(nw * 2), w - 1).reshape(nw, 2)
    quad = rgba[ys[:, :, None, None], xs[None, None, :, :]].astype(np.float32)
    quad = quad.reshape(nh, 2, nw, 2, 4).transpose(0, 2, 1, 3, 4).reshape(nh, nw, 4, 4)
    alpha = quad[..., 3]
    alpha_sum = alpha.sum(axis=2)
    weighted = (quad[..., :3] * alpha[..., None]).sum(axis=2) / np.maximum(alpha_sum, 1e-6)[..., None]
    plain = quad[..., :3].mean(axis=2)
    colour = np.where((alpha_sum > 0)[..., None], weighted, plain)
    out = np.empty((nh, nw, 4), np.uint8)
    out[..., :3] = np.clip(np.rint(colour), 0, 255)
    out[..., 3] = np.clip(np.rint(alpha.mean(axis=2)), 0, 255)
    return out


def mip_chain(rgba, mips):
    levels = [rgba]
    for _ in range(1, mips):
        levels.append(next_level(levels[-1]))
    return levels


# --- Encoding ---------------------------------------------------------------------------

QUALITY = {"fast": 10, "medium": 60, "thorough": 98}
AUTO_MIN_PSNR = 40.0
_contexts = {}


def _astc_context(fmt, quality):
    import astc_encoder as astc

    key = (fmt, quality)
    if key not in _contexts:
        bw, bh = FORMATS[fmt]["block"]
        config = astc.ASTCConfig(astc.ASTCProfile.LDR, bw, bh, 1, QUALITY[quality])
        _contexts[key] = astc.ASTCContext(config)
    return _contexts[key]


def encode_level(fmt, quality, rgba):
    import astc_encoder as astc

    h, w = rgba.shape[:2]
    image = astc.ASTCImage(astc.ASTCType.U8, w, h, 1, rgba.tobytes())
    data = _astc_context(fmt, quality).compress(image, astc.ASTCSwizzle.from_str("RGBA"))
    if len(data) != block_bytes(fmt, w, h):
        raise RuntimeError(f"encoder returned {len(data)} bytes for a {w}x{h} level")
    return data


def decode_level(fmt, data, width, height):
    import astc_encoder as astc
    import numpy as np

    image = astc.ASTCImage(astc.ASTCType.U8, width, height, 1)
    _astc_context(fmt, "medium").decompress(data, image, astc.ASTCSwizzle.from_str("RGBA"))
    return np.frombuffer(image.data, np.uint8).reshape(height, width, 4)


def load_rgba(path):
    import numpy as np
    from PIL import Image

    with Image.open(path) as image:
        return np.asarray(image.convert("RGBA"))


def pick_format(fmt, width, height):
    """The format a texture of this size is written in, or None when no block size fits
    (WebGPU wants the top level a whole number of blocks)."""
    for candidate in (fmt, "astc4x4"):
        bw, bh = FORMATS[candidate]["block"]
        if width % bw == 0 and height % bh == 0:
            return candidate
    return None


def top_level_psnr(fmt, quality, rgba):
    """PSNR of colour and of alpha after a round trip through `fmt`, the lower of the two."""
    h, w = rgba.shape[:2]
    decoded = decode_level(fmt, encode_level(fmt, quality, rgba), w, h)
    return min(psnr(rgba[..., :3], decoded[..., :3]), psnr(rgba[..., 3], decoded[..., 3]))


def convert_one(src, dst, fmt, quality, mips_wanted, min_psnr=AUTO_MIN_PSNR):
    """Convert one PNG. Returns a result dict for compressed.json."""
    started = time.perf_counter()
    rgba = load_rgba(src)
    h, w = rgba.shape[:2]
    measured = None
    if fmt == "auto":
        # astc8x8 where it stays close to the painting (flat colour, soft gradients),
        # astc4x4 where 8x8 blocks would smear detail.
        chosen = pick_format("astc8x8", w, h)
        if chosen == "astc8x8":
            measured = round(top_level_psnr("astc8x8", quality, rgba), 2)
            if measured < min_psnr:
                chosen = "astc4x4"
    else:
        chosen = pick_format(fmt, w, h)
    if chosen is None:
        shutil.copy2(src, os.path.splitext(dst)[0] + ".png")
        return {"kind": "copied", "reason": f"{w}x{h} is not a multiple of 4", "bytes": os.path.getsize(src)}
    mips = full_mip_count(w, h) if mips_wanted else 1
    payload = b"".join(encode_level(chosen, quality, level) for level in mip_chain(rgba, mips))
    tmp = dst + ".tmp"
    with open(tmp, "wb") as out:
        out.write(dds_header(chosen, w, h, mips))
        out.write(payload)
    os.replace(tmp, dst)
    stat = os.stat(src)
    os.utime(dst, (stat.st_atime, stat.st_mtime))
    result = {
        "kind": "converted",
        "format": chosen,
        "mips": mips,
        "bytes": os.path.getsize(dst),
        "seconds": round(time.perf_counter() - started, 3),
    }
    if measured is not None:
        result["astc8x8_psnr"] = measured
    return result


def _convert_job(args):
    src, dst, fmt, quality, mips, min_psnr = args
    try:
        return src, convert_one(src, dst, fmt, quality, mips, min_psnr)
    except Exception as error:  # reported, and the PNG is not lost
        return src, {"kind": "failed", "reason": str(error)}


def is_sidecar(stem):
    """{stem}_mipN: a hand-made mip level; this tool builds its own."""
    head, sep, tail = stem.rpartition("_mip")
    return bool(sep) and tail.isdigit()


def build(args):
    src_root = os.path.abspath(args.pack)
    out_root = os.path.abspath(args.out)
    if os.path.commonpath([src_root, out_root]) == src_root:
        sys.exit("the output folder must not be the pack or inside it")
    os.makedirs(out_root, exist_ok=True)
    settings = {"format": args.format, "quality": args.quality, "mips": not args.no_mips}
    if args.format == "auto":
        settings["min_psnr"] = args.min_psnr
    state_path = os.path.join(out_root, "compressed.json")
    previous = {}
    if os.path.exists(state_path):
        with open(state_path) as f:
            old = json.load(f)
        if old.get("settings") == settings:
            previous = old.get("files", {})

    single = _single_level(args.single_level)
    jobs, results, copied_other = [], {}, 0
    bytes_in = 0
    for dirpath, dirnames, filenames in os.walk(src_root):
        dirnames.sort()
        rel_dir = os.path.relpath(dirpath, src_root)
        for name in sorted(filenames):
            src = os.path.join(dirpath, name)
            rel = os.path.normpath(os.path.join(rel_dir, name))
            stem, ext = os.path.splitext(name)
            dst_dir = os.path.join(out_root, rel_dir)
            ext = ext.lower()
            if ext == ".png":
                if is_sidecar(stem):
                    continue
                bytes_in += os.path.getsize(src)
                dst = os.path.join(dst_dir, stem + ".dds")
                old = previous.get(rel)
                mips = not args.no_mips and name not in single
                if (old and old.get("kind") in ("converted", "copied") and os.path.exists(
                        dst if old["kind"] == "converted" else os.path.join(dst_dir, name))
                        and os.path.getmtime(src) == old.get("source_mtime")
                        and os.path.getsize(src) == old.get("source_bytes")
                        # and its mip levels as wanted (a texture moved onto or off --single-level)
                        and (old["kind"] == "copied" or (old.get("mips", 1) > 1) == mips)):
                    results[rel] = old
                    continue
                os.makedirs(dst_dir, exist_ok=True)
                jobs.append((src, dst, args.format, args.quality, mips, args.min_psnr))
            elif ext in (".dds", ".json") and name != "compressed.json":
                os.makedirs(dst_dir, exist_ok=True)
                shutil.copy2(src, os.path.join(dst_dir, name))
                copied_other += 1
    if args.limit:
        random.Random(1).shuffle(jobs)
        jobs = jobs[: args.limit]
        bytes_in = sum(os.path.getsize(job[0]) for job in jobs) + sum(
            r.get("source_bytes", 0) for r in results.values())

    total = len(jobs)
    print(f"{total} to convert, {len(results)} already done, {copied_other} other files copied", flush=True)
    started = time.perf_counter()
    done = 0
    with ProcessPoolExecutor(max_workers=args.jobs) as pool:
        futures = [pool.submit(_convert_job, job) for job in jobs]
        for future in as_completed(futures):
            src, result = future.result()
            result["source_mtime"] = os.path.getmtime(src)
            result["source_bytes"] = os.path.getsize(src)
            results[os.path.relpath(src, src_root)] = result
            done += 1
            if done % 200 == 0 or done == total:
                rate = done / max(time.perf_counter() - started, 1e-6)
                eta = (total - done) / max(rate, 1e-6)
                print(f"{done}/{total} ({rate:.1f}/s, about {eta / 60:.0f} min left)", flush=True)
            if done % 1000 == 0:
                _write_state(state_path, settings, results, bytes_in)
    summary = _write_state(state_path, settings, results, bytes_in)
    print(json.dumps(summary, indent=1))
    failed = [k for k, v in results.items() if v["kind"] == "failed"]
    return 1 if failed else 0


def _single_level(path):
    """The texture names --single-level lists: one a line (# comments), or the files of a
    manifest.json that text_redraw.py pack wrote."""
    if not path:
        return set()
    with open(path) as f:
        text = f.read()
    if path.endswith(".json"):
        return {os.path.basename(e["path"]) for e in json.loads(text)["files"]}
    return {line.split("#")[0].strip() for line in text.splitlines()} - {""}


def _write_state(path, settings, results, bytes_in):
    kinds = {}
    for result in results.values():
        kinds[result["kind"]] = kinds.get(result["kind"], 0) + 1
    by_format = {}
    for result in results.values():
        if result["kind"] == "converted":
            by_format[result["format"]] = by_format.get(result["format"], 0) + 1
    summary = {
        "counts": kinds,
        "formats": by_format,
        "png_bytes": bytes_in,
        "out_bytes": sum(r.get("bytes", 0) for r in results.values()),
    }
    tmp = path + ".tmp"
    with open(tmp, "w") as f:
        json.dump({"settings": settings, "summary": summary, "files": results}, f, indent=0, sort_keys=True)
    os.replace(tmp, path)
    return summary


# --- Comparing --------------------------------------------------------------------------


def psnr(a, b):
    import numpy as np

    mse = float(np.mean((a.astype(np.float64) - b.astype(np.float64)) ** 2))
    return 99.0 if mse == 0 else 10 * np.log10(255.0 ** 2 / mse)


def decode_dds(path):
    """The top level of a DDS this tool wrote, as RGBA."""
    with open(path, "rb") as f:
        data = f.read()
    fmt, w, h, _mips, offset = read_dds(data)
    if fmt not in FORMATS:
        raise ValueError(f"{fmt} can't be decoded here")
    return decode_level(fmt, data[offset: offset + block_bytes(fmt, w, h)], w, h)


def compare(args):
    import numpy as np

    pairs = []
    for dirpath, _dirnames, filenames in os.walk(args.dds_pack):
        for name in filenames:
            if name.endswith(".dds"):
                rel = os.path.relpath(os.path.join(dirpath, name), args.dds_pack)
                png = os.path.join(args.png_pack, os.path.splitext(rel)[0] + ".png")
                if os.path.exists(png):
                    pairs.append((png, os.path.join(dirpath, name)))
    pairs.sort()
    random.Random(args.seed).shuffle(pairs)
    pairs = pairs[: args.sample]
    rows = []
    for png, dds in pairs:
        original = load_rgba(png)
        decoded = decode_dds(dds)
        colour = psnr(original[..., :3], decoded[..., :3])
        alpha = psnr(original[..., 3], decoded[..., 3])
        # The worst 8x8 patch, where artefacts would show first.
        h, w = original.shape[:2]
        diff = np.abs(original[..., :3].astype(np.int16) - decoded[..., :3]).mean(axis=2)
        ph, pw = max(h // 8, 1), max(w // 8, 1)
        patches = diff[: ph * 8, : pw * 8].reshape(ph, 8, pw, 8).mean(axis=(1, 3)) if h >= 8 and w >= 8 else diff
        rows.append({
            "png": os.path.relpath(png, args.png_pack), "size": f"{w}x{h}",
            "png_bytes": os.path.getsize(png), "dds_bytes": os.path.getsize(dds),
            "psnr_rgb": round(colour, 2), "psnr_alpha": round(alpha, 2),
            "worst_patch_mean_error": round(float(patches.max()), 2),
        })
        if args.crops:
            _write_crop(args.crops, png, original, decoded, patches)
    rgb = sorted(r["psnr_rgb"] for r in rows)
    report = {
        "sample": len(rows),
        "psnr_rgb_median": rgb[len(rgb) // 2] if rgb else None,
        "psnr_rgb_worst": rgb[0] if rgb else None,
        "png_bytes": sum(r["png_bytes"] for r in rows),
        "dds_bytes": sum(r["dds_bytes"] for r in rows),
        "rows": sorted(rows, key=lambda r: r["psnr_rgb"]),
    }
    text = json.dumps(report, indent=1)
    if args.output:
        with open(args.output, "w") as f:
            f.write(text)
    print(json.dumps({k: v for k, v in report.items() if k != "rows"}, indent=1))
    return 0


def _write_crop(folder, png, original, decoded, patches):
    """PNG | compressed, 256x256 around the worst patch, each shown at 2x."""
    import numpy as np
    from PIL import Image

    os.makedirs(folder, exist_ok=True)
    h, w = original.shape[:2]
    py, px = np.unravel_index(int(np.argmax(patches)), patches.shape)
    size = min(128, h, w)
    y0 = int(min(max(py * 8 + 4 - size // 2, 0), h - size))
    x0 = int(min(max(px * 8 + 4 - size // 2, 0), w - size))
    tiles = []
    for image in (original, decoded):
        tile = Image.fromarray(np.ascontiguousarray(image[y0:y0 + size, x0:x0 + size]), "RGBA")
        backdrop = Image.new("RGBA", tile.size, (128, 128, 128, 255))
        tiles.append(Image.alpha_composite(backdrop, tile).convert("RGB").resize(
            (size * 2, size * 2), Image.NEAREST))
    sheet = Image.new("RGB", (size * 4 + 8, size * 2), (255, 255, 255))
    sheet.paste(tiles[0], (0, 0))
    sheet.paste(tiles[1], (size * 2 + 8, 0))
    sheet.save(os.path.join(folder, os.path.basename(png)))


def info(args):
    with open(args.file, "rb") as f:
        data = f.read()
    fmt, w, h, mips, offset = read_dds(data)
    print(f"{args.file}: {fmt} {w}x{h}, {mips} mip levels, {len(data) - offset} bytes of blocks")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    b = sub.add_parser("build", help="convert a PNG pack")
    b.add_argument("pack")
    b.add_argument("-o", "--out", required=True)
    b.add_argument("--format", choices=sorted(FORMATS) + ["auto"], default="astc4x4")
    b.add_argument("--min-psnr", type=float, default=AUTO_MIN_PSNR,
                   help="auto: the PSNR (dB) astc8x8 must reach to be used for a texture")
    b.add_argument("--quality", choices=sorted(QUALITY), default="medium")
    b.add_argument("--no-mips", action="store_true", help="write the top level only")
    b.add_argument("--single-level", metavar="LIST",
                   help="write these textures' top level only: a file of names, one a line, or a "
                        "manifest.json from text_redraw.py pack (lettering drawn about 1:1 in 2D)")
    b.add_argument("--jobs", type=int, default=os.cpu_count())
    b.add_argument("--limit", type=int, default=0, help="convert only this many (a random sample), for trials")
    c = sub.add_parser("compare", help="measure a compressed pack against its PNGs")
    c.add_argument("png_pack")
    c.add_argument("dds_pack")
    c.add_argument("--sample", type=int, default=200)
    c.add_argument("--seed", type=int, default=1)
    c.add_argument("--crops", help="write PNG | compressed crops here")
    c.add_argument("-o", "--output", help="write the full report (JSON) here")
    i = sub.add_parser("info", help="describe a DDS file")
    i.add_argument("file")
    args = parser.parse_args(argv)
    return {"build": build, "compare": compare, "info": info}[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
