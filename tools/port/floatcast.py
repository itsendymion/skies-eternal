#!/usr/bin/env python3
"""Find float-to-unsigned conversions, which x86-64 and the Gekko disagree on.

CodeWarrior converts a float to a 32-bit unsigned integer by calling
__cvt_fp2unsigned, which gives 0 for a negative value. C leaves that conversion
undefined, and the hosts differ: arm64 happens to give 0 as retail does, while x86-64
converts through a 64-bit signed integer and keeps its low half, so -1.0 becomes
0xFFFFFFFF. The Mac and Android then play as the console and the Steam Deck does not
(docs/lessons-learned.md, "x86-64 converts out-of-range floats differently").

`check` compiles every game source of a configured build (src/game, src/engine,
src/musyx) to IR and fails on each conversion of a float or double to an unsigned
32- or 64-bit integer, outside the functions allowed in config/float_casts.json. Fix
one by converting through ppc_fp2unsigned (src/game/include/float_convert.h), or allow
its function with a note saying why the value is never negative.

Narrower unsigned types are not checked: both hosts convert those through a 32-bit
signed integer, as retail's fctiwz does. Out-of-range signed conversions (x86-64 gives
0x80000000 at both ends where the Gekko and arm64 saturate) depend on the values, so no
static check can find them; a build with -DSKIES_SANITIZE=float-cast-overflow reports
the ones a run reaches, and ppc_fctiwz converts as retail.

    python3 tools/port/floatcast.py check [--build build/units-only]
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from samecode import IR_FLAGS, game_commands  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
CONFIG = ROOT / "config" / "float_casts.json"
SCOPE = ("src/game/", "src/engine/", "src/musyx/")
DEFINE_RE = re.compile(r"^define [^@\n]*@([\w.$]+)\(")
CAST_RE = re.compile(r"= fptoui (?:float|double) [^,\n]+ to (i32|i64)\b")


def conversions(ir: str) -> list[tuple[str, str]]:
    """(function, destination type) for each float-to-unsigned conversion in the module."""
    found = []
    function = "?"
    for line in ir.splitlines():
        match = DEFINE_RE.match(line)
        if match:
            function = match.group(1)
            continue
        match = CAST_RE.search(line)
        if match:
            found.append((function, match.group(1)))
    return found


def _compile(job: tuple[str, list[str]]):
    source, command = job
    result = subprocess.run(command + IR_FLAGS + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, [], result.stderr[-2000:]
    return source, conversions(result.stdout), ""


def relative(source: str) -> str:
    try:
        return str(Path(source).resolve().relative_to(ROOT))
    except ValueError:
        return source


def check(build: Path, jobs: int) -> int:
    allowed = json.loads(CONFIG.read_text(encoding="utf-8"))["allowed"]
    jobs_list = [job for job in game_commands(build) if relative(job[0]).startswith(SCOPE)]
    failed, hits, used = [], [], set()
    with Pool(jobs) as pool:
        for source, found, error in pool.imap_unordered(_compile, jobs_list, chunksize=8):
            if error:
                failed.append((source, error))
                continue
            for function, width in found:
                if function in allowed:
                    used.add(function)
                    continue
                hits.append(f"{relative(source)}: {function} converts a float to an unsigned {width}")
    for source, error in failed[:10]:
        print(f"error: {source} did not compile:\n{error}", file=sys.stderr)
    for line in sorted(set(hits)):
        print(line)
    stale = sorted(set(allowed) - used)
    for function in stale:
        print(f"config/float_casts.json: {function} is allowed but converts no float to an unsigned integer")
    print(f"floatcast: {len(set(hits))} float-to-unsigned conversion(s) outside the allowed functions")
    if hits:
        print("Convert through ppc_fp2unsigned (src/game/include/float_convert.h), or allow the function "
              "in config/float_casts.json with a note saying why the value is never negative.")
    return 1 if failed or hits or stale else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("check")
    run.add_argument("--build", type=Path, default=ROOT / "build" / "units-only")
    run.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    return check(args.build, args.jobs)


if __name__ == "__main__":
    sys.exit(main())
