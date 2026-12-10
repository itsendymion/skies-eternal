#!/usr/bin/env python3
"""Compares the GameCube's sound effects and voice clips with the Dreamcast originals.

  sfx_compare.py --disc DISC1.gdi [--disc DISC2.gdi] --gc-sound <extracted GC disc>/sound
                 [--work DIR] [--json OUT.json]

Pairs every instrument sample of every GameCube effect bank (/sound/<name>.info and
.samp, DSP-ADPCM) with the sample it came from in the Dreamcast bank of the same name
(/SOUND/<NAME>.MLT), and every voice or field stream (<name>_L.dsp and _R.dsp) with the
Dreamcast's /SOUND/<NAME>S.P04. It decodes both sides and reports, per family: how
each GameCube sample was made (the same samples at the same rate, resampled, or with no
Dreamcast source at all), the codecs, how far apart the two decodes are (SNR), whether
the GameCube encoder worked from the Dreamcast's decoded ADPCM or from a clean master,
and how much of the Dreamcast's sound sits above 16 kHz, where the GameCube's 32 kHz
mix cuts off. docs/audio.md ("Sound effects") has the formats and the results.

The ADPCM decoders are a small C file built on first use (CC, default cc). Everything
it reads comes from the user's discs: print it, don't commit it.
"""
import argparse
import collections
import ctypes
import hashlib
import json
import os
import re
import struct
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gdrom  # noqa: E402

DECODERS = r"""
#include <stdint.h>
/* AICA 4-bit ADPCM, as Highly Theoretical's yam.c decodes it */
static const int scale[8] = {0xE6, 0xE6, 0xE6, 0xE6, 0x133, 0x199, 0x200, 0x266};
int aica(const uint8_t *d, int bytes, int n, int32_t *out, int32_t *step) {
    int q = 0x7F, s = 0, i = 0;
    for (int b = 0; b < bytes && i < n; b++)
        for (int h = 0; h < 2 && i < n; h++) {
            int nib = (d[b] >> (4 * h)) & 0xF, x = q * ((nib & 7) * 2 + 1) / 8;
            if (x > 0x7FFF) x = 0x7FFF;
            s = nib & 8 ? s - x : s + x;
            if (s > 32767) s = 32767;
            if (s < -32768) s = -32768;
            step[i] = q;
            q = (q * scale[nib & 7]) >> 8;
            if (q > 0x6000) q = 0x6000;
            if (q < 0x7F) q = 0x7F;
            out[i++] = s;
        }
    return i;
}
/* GameCube DSP-ADPCM: 8-byte frames of 14 nibbles */
int dsp(const uint8_t *d, int bytes, int n, const int16_t *coef, int32_t *out, int32_t *step) {
    int h1 = 0, h2 = 0, i = 0;
    for (int p = 0; p + 8 <= bytes && i < n; p += 8) {
        int sc = 1 << (d[p] & 0xF), c1 = coef[(d[p] >> 4 & 7) * 2], c2 = coef[(d[p] >> 4 & 7) * 2 + 1];
        for (int k = 0; k < 14 && i < n; k++) {
            int nib = k & 1 ? d[p + 1 + k / 2] & 0xF : d[p + 1 + k / 2] >> 4;
            if (nib >= 8) nib -= 16;
            int s = (((nib * sc) << 11) + 1024 + c1 * h1 + c2 * h2) >> 11;
            if (s > 32767) s = 32767;
            if (s < -32768) s = -32768;
            step[i] = sc;
            out[i++] = s;
            h2 = h1;
            h1 = s;
        }
    }
    return i;
}
"""
LIB = None


def build(work):
    global LIB
    src, lib = os.path.join(work, "sfxdec.c"), os.path.join(work, "sfxdec.so")
    if not os.path.exists(lib):
        with open(src, "w") as f:
            f.write(DECODERS)
        subprocess.run([os.environ.get("CC", "cc"), "-O2", "-shared", "-fPIC", "-o", lib, src], check=True)
    LIB = ctypes.CDLL(lib)


def _ptr(a):
    return a.ctypes.data_as(ctypes.c_void_p)


def aica_adpcm(data, n):
    """(samples, step sizes) of n AICA ADPCM samples, low nibble first."""
    out, step = np.zeros(n, np.int32), np.zeros(n, np.int32)
    k = LIB.aica(data, len(data), n, _ptr(out), _ptr(step))
    return out[:k], step[:k]


def dsp_adpcm(data, n, coefs):
    out, step = np.zeros(n, np.int32), np.zeros(n, np.int32)
    k = LIB.dsp(data, len(data), n, _ptr(np.array(coefs, np.int16)), _ptr(out), _ptr(step))
    return out[:k], step[:k]


# ---- Dreamcast --------------------------------------------------------------

def mlt_units(b):
    """(tag, bank, file offset, size) of each unit the .MLT file carries."""
    out = []
    for i in range(struct.unpack("<I", b[8:12])[0]):
        u = b[0x20 + i * 0x20:0x40 + i * 0x20]
        bank, _, _, off, size = struct.unpack("<5I", u[4:24])
        if off != 0xFFFFFFFF:
            out.append((u[:4].decode(), bank, off, size))
    return out


def smpb_samples(b):
    """The distinct samples the file's SMPB units point at. A split is 0x30 bytes: the
    AICA's first four channel registers (PCMS and SA, SA low, LSA, LEA), envelope and
    filter registers, the key range at +0x24, then the base note and fine tune (1/128
    semitone): the sample plays at its stored rate on the base note, and middle C (60)
    is 44.1 kHz."""
    out = []
    for tag, bank, off, size in mlt_units(b):
        if tag != "SMPB":
            continue
        u = b[off:off + size]
        ptab, count = struct.unpack("<II", u[0x10:0x18])
        seen = set()
        for p in range(count):
            po = struct.unpack("<I", u[ptab + 4 * p:ptab + 4 * p + 4])[0]
            for layer in range(4 if po else 0):
                lo = struct.unpack("<I", u[po + 4 * layer:po + 4 * layer + 4])[0]
                if lo == 0 or lo >= len(u):
                    continue
                splits, so = struct.unpack("<II", u[lo:lo + 8])
                for s in range(splits):
                    sp = u[so + s * 0x30:so + s * 0x30 + 0x30]
                    r0, sal, lsa, lea = struct.unpack("<4H", sp[:8])
                    sa = (r0 & 0x7F) << 16 | sal
                    if sa in seen:
                        continue
                    seen.add(sa)
                    fine = struct.unpack("b", sp[0x27:0x28])[0]
                    r28 = struct.unpack("<H", sp[0x14:0x16])[0]
                    out.append(dict(unit=bank, data=u, sa=sa, pcms=r0 >> 7 & 3, loop=bool(r0 >> 9 & 1), n=lea,
                                    rate=44100 * 2 ** ((60 - sp[0x26] + fine / 128) / 12),
                                    filtered=not r28 >> 5 & 1 and min(struct.unpack("<5H", sp[0x16:0x20])) < 0x1FF8))
    return out


def dc_decode(d):
    if "pcm" not in d:
        u, sa, n = d["data"], d["sa"], d["n"]
        if d["pcms"] == 2:
            d["pcm"], d["step"] = aica_adpcm(u[sa:sa + n // 2 + 1], n)
        elif d["pcms"] == 1:
            d["pcm"], d["step"] = np.frombuffer(u[sa:sa + n], "i1").astype(np.int32) * 256, None
        else:
            d["pcm"], d["step"] = np.frombuffer(u[sa:sa + 2 * n], "<i2").astype(np.int32), None
    return d["pcm"]


def p04(path, block=0x2000):
    """A .P04 stream: AICA ADPCM at 22,050 Hz, left and right in alternate 8 KB blocks."""
    b = open(path, "rb").read()
    blocks = len(b) // block
    sides = [b"".join(b[i * block:(i + 1) * block] for i in range(c, blocks, 2)) for c in (0, 1)]
    return [aica_adpcm(s, len(s) * 2) for s in sides]


# ---- GameCube ---------------------------------------------------------------

def sdir(info):
    """The sample directory of a .info file (its header's third word, in words):
    0x20-byte entries ending at 0xFFFF, each naming its DSP-ADPCM coefficients."""
    base = struct.unpack(">H", info[4:6])[0] * 4
    out, o = [], base
    while info[o:o + 2] != b"\xff\xff" and o + 0x20 <= len(info):
        sid, _, off, _, _, _, rate, ns, ls, ll, ap = struct.unpack(">HHIIBBHIIII", info[o:o + 0x20])
        out.append(dict(id=sid, off=off, rate=rate, fmt=ns >> 24, n=ns & 0xFFFFFF, loop=ll > 0,
                        coefs=struct.unpack(">16h", info[base + ap + 8:base + ap + 40])))
        o += 0x20
    return out


def gc_decode(samp, g):
    return dsp_adpcm(samp[g["off"]:g["off"] + g["n"] // 14 * 8 + 16], g["n"], g["coefs"])


def dsp_file(path):
    b = open(path, "rb").read()
    n, _, rate, loop = struct.unpack(">IIIH", b[:14])
    pcm, step = dsp_adpcm(b[0x60:], n, struct.unpack(">16h", b[0x1C:0x3C]))
    return pcm, step, rate


# ---- comparing --------------------------------------------------------------

def corr(x, y):
    m = min(len(x), len(y))
    if m < 16 or x[:m].std() == 0 or y[:m].std() == 0:
        return 0.0
    return float(np.corrcoef(x[:m], y[:m])[0, 1])


def snr(ref, x):
    m = min(len(ref), len(x))
    e = (x[:m] - ref[:m]).astype(float)
    return 10 * np.log10((ref[:m].astype(float) ** 2).sum() / max((e ** 2).sum(), 1))


def resample(y, n):
    spec = np.fft.rfft(y.astype(float))
    out = np.zeros(n // 2 + 1, complex)
    k = min(len(out), len(spec))
    out[:k] = spec[:k]
    return np.fft.irfft(out, n) * n / len(y)


def family(name):
    return re.sub(r"\d+", "N", name.lower())


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--disc", action="append", required=True, help="a disc's .gdi (repeat for disc 2)")
    ap.add_argument("--gc-sound", required=True, help="the GameCube disc's extracted /sound folder")
    ap.add_argument("--work", default=os.path.expanduser("~/projects/skies-dreamcast/compare/sfx"))
    ap.add_argument("--json", help="also write every pair to this file")
    args = ap.parse_args()
    files = os.path.join(args.work, "files")
    os.makedirs(files, exist_ok=True)
    build(args.work)
    for gdi in args.disc:  # every bank and stream; disc 2 fills in what disc 1 lacks
        d, listing = gdrom.listing(gdi)
        for path, lba, size in listing:
            name = os.path.basename(path)
            if (path.startswith("/SOUND/") or path == "/ARESNEW.MLT") and name.endswith((".MLT", ".P04")) \
                    and not os.path.exists(os.path.join(files, name)):
                with open(os.path.join(files, name), "wb") as f:
                    f.write(d.read(lba, size))
    gc = args.gc_sound

    dc = {}
    for name in sorted(os.listdir(files)):
        if name.endswith(".MLT"):
            dc[name[:-4].lower()] = smpb_samples(open(os.path.join(files, name), "rb").read())
    by_len = collections.defaultdict(list)
    for bank, samples in dc.items():
        for d in samples:
            d["bank"] = bank
            by_len[d["n"]].append(d)

    rows, seen, noise = [], {}, []
    banks = sorted(f[:-5] for f in os.listdir(gc) if f.endswith(".info") and not re.match(r"m0\d{3}$", f[:-5]))
    for bank in banks:
        samp = open(os.path.join(gc, bank + ".samp"), "rb").read()
        for g in sdir(open(os.path.join(gc, bank + ".info"), "rb").read()):
            r = dict(bank=bank, id=g["id"], rate=g["rate"], n=g["n"])
            if g["n"] < 64:
                r["origin"] = "placeholder"
                rows.append(r)
                continue
            key = hashlib.md5(samp[g["off"]:g["off"] + g["n"] // 14 * 8]).hexdigest()
            if key in seen:  # the same sample in another bank: count it, measure it once
                rows.append(dict(seen[key], bank=bank, id=g["id"], copy=True))
                continue
            x, xstep = gc_decode(samp, g)
            # the bank of the same name first, then every Dreamcast bank
            cands = [d for d in dc.get(bank, []) if abs(d["n"] - g["n"]) <= 1] or \
                [d for n in (g["n"] - 1, g["n"], g["n"] + 1) for d in by_len.get(n, [])]
            best = max(cands, key=lambda d: corr(x, dc_decode(d)), default=None)
            if best is not None and corr(x, dc_decode(best)) > 0.9:
                y = dc_decode(best)
                r.update(origin="same", dc_bank=best["bank"], codec=("pcm16", "pcm8", "adpcm")[best["pcms"]],
                         snr=round(snr(y, x), 1), filtered=best["filtered"])
                if best["step"] is not None:  # each codec's quantisation noise, from its own step sizes
                    m = min(len(x), len(y))
                    noise.append((((x[:m] - y[:m]).astype(float) ** 2).mean(),
                                  (xstep[:m].astype(float) ** 2 / 12).mean(),
                                  ((best["step"][:m] / 4).astype(float) ** 2 / 12).mean()))
            else:
                hit = None
                for d in (d for s in dc.values() for d in s):
                    if d["n"] >= 64 and abs(d["rate"] - g["rate"]) > 2 and abs(d["n"] * g["rate"] / d["rate"] - g["n"]) <= 3 \
                            and corr(x, resample(dc_decode(d), g["n"])) > 0.9:
                        hit = d
                        break
                if hit:
                    r.update(origin="resampled", dc_bank=hit["bank"], dc_rate=round(hit["rate"]))
                else:
                    r.update(origin="gamecube only", seconds=round(g["n"] / g["rate"], 2))
            seen[key] = {k: v for k, v in r.items() if k not in ("bank", "id")}
            rows.append(r)

    print("GameCube effect samples:", len(rows), "in", len(banks), "banks")
    fam = collections.defaultdict(collections.Counter)
    for r in rows:
        fam[family(r["bank"])][r["origin"]] += 1
    for f, c in sorted(fam.items()):
        print("  %-8s %s" % (f, dict(c)))
    uniq = [r for r in rows if not r.get("copy")]
    same = [r for r in uniq if r["origin"] == "same"]
    print("distinct samples:", len(uniq), " from the Dreamcast unchanged:", len(same),
          " resampled:", sum(r["origin"] == "resampled" for r in uniq),
          " no Dreamcast source:", sum(r["origin"] == "gamecube only" for r in uniq),
          "(%.0f s)" % sum(r.get("seconds", 0) for r in uniq))
    for codec in ("adpcm", "pcm16", "pcm8"):
        s = [r["snr"] for r in same if r["codec"] == codec]
        if s:
            print("  Dreamcast %-5s %4d samples, GameCube vs Dreamcast SNR dB (p10/50/90): %s"
                  % (codec, len(s), np.percentile(s, [10, 50, 90]).round(1)))
    rs = collections.Counter("%d -> %d" % (r["dc_rate"], r["rate"]) for r in uniq if r["origin"] == "resampled")
    print("  resampled:", dict(rs.most_common(6)))
    print("  Dreamcast samples whose first split closes the voice filter:", sum(d["filtered"] for s in dc.values() for d in s),
          "of", sum(len(s) for s in dc.values()))
    if noise:
        a = np.array(noise)
        print("  measured |GC-DC|^2 over predicted GC noise: %.2f; over GC+DC noise: %.2f; DC noise / GC noise: %.2f"
              % tuple(np.median(v) for v in (a[:, 0] / a[:, 1], a[:, 0] / (a[:, 1] + a[:, 2]), a[:, 2] / a[:, 1])))

    hf = []
    for s in dc.values():
        for d in s:
            if d["rate"] > 32000 and d["n"] >= 1024:
                y = dc_decode(d).astype(float)
                if y.std() > 1:
                    p = np.abs(np.fft.rfft(y * np.hanning(len(y)))) ** 2
                    f = np.fft.rfftfreq(len(y), 1 / d["rate"])
                    hf.append(10 * np.log10(p[f >= 16000].sum() / p.sum() + 1e-12))
    if hf:
        hf = np.array(hf)
        print("Dreamcast bank samples played above 32 kHz: %d; energy above 16 kHz median %.1f dB, %.0f%% above -20 dB"
              % (len(hf), np.median(hf), 100 * (hf > -20).mean()))

    streams = []
    lnames = {f[:-6].lower(): f for f in os.listdir(gc) if f.lower().endswith("_l.dsp")}
    for name in sorted(os.listdir(files)):
        if not name.endswith("S.P04") or name.startswith("M0"):
            continue
        stem = name[:-5].lower()
        if stem not in lnames:
            streams.append(dict(name=stem, origin="dreamcast only"))
            continue
        x, xstep, rate = dsp_file(os.path.join(gc, lnames[stem]))
        (y, ystep), _ = p04(os.path.join(files, name))
        m = min(len(x), len(y)) - 64
        lag = max(range(64), key=lambda s: float(np.dot(x[:m].astype(float), y[s:s + m].astype(float))))
        y, ystep = y[lag:], ystep[lag:]
        m = min(len(x), len(y))
        r = dict(name=stem, rate=rate, corr=round(corr(x, y), 4), snr=round(snr(y, x), 1),
                 trimmed=round((len(y) - len(x)) / 22050, 2))
        if r["corr"] > 0.98:
            r["noise"] = [float(((x[:m] - y[:m]).astype(float) ** 2).mean()), float((xstep[:m].astype(float) ** 2 / 12).mean()),
                          float(((ystep[:m] / 4).astype(float) ** 2 / 12).mean())]
        streams.append(r)
    ok = [r for r in streams if r.get("noise")]
    print("streams:", len(streams), " matching:", len(ok), " rates:", dict(collections.Counter(r["rate"] for r in ok)),
          " different content:", [r["name"] for r in streams if r.get("corr", 1) <= 0.98])
    if ok:
        a = np.array([r["noise"] for r in ok])
        print("  SNR dB (p10/50/90): %s; measured over GC+DC noise: %.2f; DC noise / GC noise: %.2f"
              % (np.percentile([r["snr"] for r in ok], [10, 50, 90]).round(1),
                 np.median(a[:, 0] / (a[:, 1] + a[:, 2])), np.median(a[:, 2] / a[:, 1])))
    gc_only = sorted(n for n in lnames if not os.path.exists(os.path.join(files, n.upper() + "S.P04"))
                     and not os.path.exists(os.path.join(files, n.upper() + "S.P16")))
    print("  GameCube-only streams:", len(gc_only), gc_only[:4], "...")
    if args.json:
        with open(args.json, "w") as f:
            json.dump(dict(samples=rows, streams=streams), f)


if __name__ == "__main__":
    main()
