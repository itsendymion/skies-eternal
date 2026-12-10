#!/usr/bin/env python3
"""Compare the port's audio (--dump-audio) with Dolphin's (Main.DSP.DumpAudio).

    tools/audio/compare.py PORT.wav DOLPHIN.wav [--start S] [--length L] [--window W]

Finds the offset that best aligns the two (cross-correlating their loudness
envelopes, then the samples), then reports over each window: the loudness of each
(RMS, dBFS) and their difference, the peak, the correlation of the aligned samples,
and the level per octave band. --start and --length select the port's span (seconds).
Dolphin's file says 32028 Hz, the console's AI rate, and the port's 32000 Hz, the
rate its 5 ms AI clock plays at; both hold the same sequence of samples, 160 per
sound frame, so they are compared sample for sample (timings below are in the
port's seconds).

Both files come from the user's disc: keep them out of git.
"""

from __future__ import annotations

import argparse
import sys
import wave

import numpy as np


def load(path: str) -> tuple[np.ndarray, int]:
    with wave.open(path) as w:
        rate = w.getframerate()
        data = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").reshape(-1, 2).astype(np.float64)
    return data, rate


def envelope(data: np.ndarray, rate: int, hop: float = 0.01) -> np.ndarray:
    step = int(rate * hop)
    mono = data.mean(axis=1)
    n = len(mono) // step
    return np.sqrt((mono[: n * step].reshape(n, step) ** 2).mean(axis=1))


def db(value: float) -> float:
    return 20 * np.log10(max(value, 1e-9) / 32768)


def bands(segment: np.ndarray, rate: int) -> list[float]:
    spectrum = np.abs(np.fft.rfft(segment.mean(axis=1) * np.hanning(len(segment)))) ** 2
    freqs = np.fft.rfftfreq(len(segment), 1 / rate)
    edges = [31, 62, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]
    return [10 * np.log10(spectrum[(freqs >= lo) & (freqs < hi)].sum() + 1e-9) for lo, hi in zip(edges, edges[1:])]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("port")
    parser.add_argument("dolphin")
    parser.add_argument("--start", type=float, default=0.0)
    parser.add_argument("--length", type=float)
    parser.add_argument("--window", type=float, default=10.0)
    parser.add_argument("--search", type=float, default=60.0, help="largest offset to try, seconds")
    args = parser.parse_args()

    port, rate = load(args.port)
    dolphin, dolphin_rate = load(args.dolphin)
    begin = int(args.start * rate)
    end = len(port) if args.length is None else min(len(port), begin + int(args.length * rate))
    port = port[begin:end]

    # Coarse: envelopes at 100 Hz.
    a = envelope(port, rate)
    b = envelope(dolphin, rate)
    a0 = a - a.mean()
    best, best_score = 0, -np.inf
    search = int(args.search * 100)
    base = int(args.start * 100)
    for lag in range(-min(search, base), search + 1):
        start = base + lag
        if start < 0 or start + len(a) > len(b):
            continue
        seg = b[start : start + len(a)]
        score = float(np.dot(a0, seg - seg.mean()) / (np.linalg.norm(a0) * np.linalg.norm(seg - seg.mean()) + 1e-9))
        if score > best_score:
            best, best_score = start, score
    offset = best * rate // 100
    # Fine: samples, within +-20 ms, on the loudest second.
    probe = int(np.argmax(envelope(port, rate, 1.0))) * rate
    probe = min(probe, len(port) - rate)
    x = port[probe : probe + rate, 0]
    fine, fine_score = 0, -np.inf
    for lag in range(-640, 641):
        s = offset + probe + lag
        if s < 0 or s + rate > len(dolphin):
            continue
        y = dolphin[s : s + rate, 0]
        score = float(np.dot(x, y) / (np.linalg.norm(x) * np.linalg.norm(y) + 1e-9))
        if score > fine_score:
            fine, fine_score = lag, score
    offset += fine
    print(f"port {args.port}: {len(port) / rate:.1f} s from {args.start:.1f} s")
    print(f"aligned with Dolphin at {(offset) / rate:.3f} s (envelope correlation {best_score:.3f}, "
          f"sample correlation {fine_score:.3f} at the loudest second)")
    print("window   port dB  Dolphin dB  diff  port peak  Dolphin peak  correlation")
    window = int(args.window * rate)
    for w in range(0, len(port) - window + 1, window):
        p = port[w : w + window]
        if offset + w + window > len(dolphin):
            break
        d = dolphin[offset + w : offset + w + window]
        rp, rd = np.sqrt((p**2).mean()), np.sqrt((d**2).mean())
        corr = float(np.sum(p * d) / (np.linalg.norm(p) * np.linalg.norm(d) + 1e-9))
        print(f"{args.start + w / rate:6.1f}  {db(rp):7.1f}  {db(rd):9.1f}  {db(rp) - db(rd):+5.2f}  "
              f"{np.abs(p).max():9.0f}  {np.abs(d).max():12.0f}  {corr:11.3f}")
    n = min(len(port), len(dolphin) - offset)
    bp, bd = bands(port[:n], rate), bands(dolphin[offset : offset + n], rate)
    print("octave band (Hz)  " + "  ".join(f"{lo:>6}" for lo in [31, 62, 125, 250, 500, 1000, 2000, 4000, 8000]))
    print("port - Dolphin dB " + "  ".join(f"{x - y:+6.1f}" for x, y in zip(bp, bd)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
