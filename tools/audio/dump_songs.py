#!/usr/bin/env python3
"""Dump every GameCube song through the port's sound test (docs/audio.md).

    tools/audio/dump_songs.py --disc <image> [--out DIR] [--seconds 120] [--only m0231,m02]

For each MusyX song bank on the disc (/sound/mXXXX.info with its .samp; the m5...
sound-effect banks are left out unless --include-sfx) and each stream (/sound/mNN_L.dsp
and _R.dsp), runs the port under tools/run/run.py with

    --fast --sound-test NAME[:VARIANT] --dump-audio OUT/NAME[_vK].wav --dump-seconds S

which loads and plays the song through the game's own sound manager from the title
screen and records the mixed output. A battle bank (m04xx) holds its segments as
variants: they are dumped from 0 up until the port reports one that does not start
(exit status 2), at most 16 (the sound test's 0..15; m0462 has 15). Under --fast the runs take a few seconds each; run.py caps
how many run at once.

The song list comes from the disc's file table, read with the decomp's dtk
(`dtk vfs ls <image>:/files/sound`); pass --dtk if it is not at the default path, or
--only to name songs yourself. Everything this writes comes from the user's disc:
the default output folder is outside this repository, and nothing here may be
committed.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
DEFAULT_OUT = Path.home() / "projects/skies-dreamcast/compare/gc"
DEFAULT_DTK = Path.home() / "projects/skiesrebuilt-direct/build/tools/dtk"
BATTLE_VARIANTS = 16


def disc_songs(dtk: Path, disc: Path, include_sfx: bool) -> list[str]:
    listing = subprocess.run([str(dtk), "vfs", "ls", f"{disc}:/files/sound"], capture_output=True, text=True,
                             check=True).stdout
    names = set(re.findall(r"\b(m\d+)\.info\b", listing, re.IGNORECASE))
    streams = set(re.findall(r"\b(m\d\d)_l\.dsp\b", listing, re.IGNORECASE))
    banks = sorted(n.lower() for n in names if include_sfx or not n.lower().startswith("m5"))
    return sorted(s.lower() for s in streams) + banks


def dump(args, name: str, variant: int | None) -> int:
    test = name if variant is None else f"{name}:{variant}"
    stem = name if variant is None else f"{name}_v{variant}"
    out = args.out / f"{stem}.wav"
    log = args.out / "logs" / f"{stem}.log"
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", args.build, "--name", f"dump-{stem}",
               "--timeout", "900", "--log", str(log), "--", "--disc", str(args.disc), "--fast",
               "--sound-test", test, "--dump-audio", str(out), "--dump-seconds", str(args.seconds)]
    if args.font:
        command += ["--font", str(args.font)]
    result = subprocess.run(command, capture_output=True, text=True)
    status = "ok" if result.returncode == 0 and out.exists() else f"exit {result.returncode}"
    print(f"{stem}: {status}", flush=True)
    return result.returncode


def dump_song(args, name: str) -> None:
    if not name.startswith("m04") or len(name) == 3:
        dump(args, name, None)
        return
    for variant in range(BATTLE_VARIANTS):
        if dump(args, name, variant) != 0:
            (args.out / f"{name}_v{variant}.wav").unlink(missing_ok=True)
            break


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--disc", type=Path, required=True)
    parser.add_argument("--font", type=Path, default=REPO / "font_western.bin")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--seconds", type=float, default=120)
    parser.add_argument("--build", default="macos-release")
    parser.add_argument("--dtk", type=Path, default=DEFAULT_DTK)
    parser.add_argument("--only", help="comma-separated song names instead of the disc's list")
    parser.add_argument("--include-sfx", action="store_true", help="also the m5... sound-effect banks")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()

    songs = args.only.split(",") if args.only else disc_songs(args.dtk, args.disc, args.include_sfx)
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "logs").mkdir(exist_ok=True)
    print(f"{len(songs)} songs to {args.out}", flush=True)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(lambda name: dump_song(args, name), songs))
    return 0


if __name__ == "__main__":
    sys.exit(main())
