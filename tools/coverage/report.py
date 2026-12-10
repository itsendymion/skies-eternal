#!/usr/bin/env python3
"""Which game functions ran, where and how often: the function index (docs/coverage.md).

Reads the --trace-coverage files of a function trace build (-DSKIES_FUNCTION_TRACE=ON):
files, or directories holding them, such as a replay suite record
(build/regress/<label>, whose sessions each keep a coverage.txt). Each file is a
session, named after its directory when the file is coverage.txt and after the file
otherwise. Every function the game's sources define is the universe (the same scan
tools/coverage/wrap.py uses), so a function no session reached is listed too.

    tools/coverage/report.py build/regress/<label>
        The share of game functions each session and all of them reached, by module.
    ... --index build/coverage/index.tsv --unreached build/coverage/unreached.tsv
        One row per function and session that reached it (calls, first and last frame,
        callers), and the functions none reached.
    ... --show NAME[,NAME...]
        Where each named function ran (a name, fn_8001A2B4 or 0x8001A2B4): the session
        and frame to replay it from with --trace-fn.

The files come from runs of the user's disc, so the results stay under build/; never
commit them.
"""

from __future__ import annotations

import argparse
import collections
import json
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import wrap  # noqa: E402


# Sources under src/game that hold the port's own code, not retail functions: no replay of
# the retail game reaches them, so the share leaves them out.
PORT_ONLY = {
    "src/game/battle/battle_access.c",  # the live-battles prototype's interface (--live-battles)
}


@dataclass
class Row:
    function: str
    address: int
    source: str
    calls: int
    first: int
    last: int
    callers: str


def game_functions() -> dict[tuple[str, str], int]:
    """Every function the game's sources define: (name, source) -> retail address or 0.
    A static function's name can recur in another source, so the source is in the key."""
    found = {}
    names = wrap.retail_names()
    for path in sorted((ROOT / "src").glob("*/**/*.c")):
        relative = path.relative_to(ROOT).as_posix()
        if not relative.startswith(("src/game/", "src/engine/", "src/musyx/")) or "/vendor/" in relative:
            continue
        text = path.read_text(encoding="latin-1")
        if relative in PORT_ONLY:
            continue
        functions = wrap.scan(text)
        wrap.assign_addresses(text, functions, names)
        for function in functions:
            if not function.skip:
                found[(function.name, relative)] = function.address
    return found


def modules_by_address() -> dict[int, str]:
    files = json.loads((ROOT / "config/modules.json").read_text())["files"]
    return {int(name[3:11], 16): entry["module"] for entry in files for name in entry["functions"]
            if name.startswith("fn_")}


def module_of(address: int, source: str, modules: dict[int, str]) -> str:
    if address in modules:
        return modules[address]
    parts = source.split("/")  # src/game/battle/x.c -> game/battle
    return "/".join(parts[1:3]) if len(parts) > 3 else parts[1]


def read(path: Path) -> list[Row]:
    rows = []
    lines = path.read_text().splitlines()
    if not lines or not lines[0].startswith("# skies function trace"):
        sys.exit(f"report.py: {path} is not a function trace build's coverage file (docs/coverage.md)")
    for line in lines:
        if line.startswith("#") or not line.strip():
            continue
        function, address, source, calls, first, last, callers = (line.split("\t") + [""])[:7]
        rows.append(Row(function, int(address, 16), source, int(calls), int(first), int(last), callers))
    return rows


def sessions(paths: list[Path]) -> dict[str, list[Row]]:
    found = {}
    for path in paths:
        files = sorted(path.glob("*/coverage.txt")) + sorted(path.glob("coverage.txt")) if path.is_dir() else [path]
        if path.is_dir() and not files:
            sys.exit(f"report.py: no coverage.txt under {path}")
        for file in files:
            name = file.parent.name if file.name == "coverage.txt" else file.stem
            found[name] = read(file)
    return found


def lookup(query: str, universe: dict[tuple[str, str], int]) -> list[tuple[str, str]]:
    """A name, fn_XXXXXXXX or 0xXXXXXXXX: the functions it names, as (name, source)."""
    address = 0
    if query.lower().startswith(("fn_", "0x")) and len(query) == 11:
        try:
            address = int(query[3:], 16) if query.lower().startswith("fn_") else int(query[2:], 16)
        except ValueError:
            address = 0
    return [key for key, where in universe.items() if key[0] == query or (address and where == address)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("paths", nargs="+", type=Path, help="coverage files, or directories of sessions")
    parser.add_argument("--index", type=Path, help="write one row per function and session that reached it")
    parser.add_argument("--unreached", type=Path, help="write the game functions no session reached")
    parser.add_argument("--show", help="comma-separated functions: where each ran")
    args = parser.parse_args()

    runs = sessions(args.paths)
    universe = game_functions()
    modules = modules_by_address()

    reached: dict[tuple[str, str], list[tuple[str, Row]]] = collections.defaultdict(list)
    for session, rows in runs.items():
        for row in rows:
            reached[(row.function, row.source)].append((session, row))

    if args.show:
        for query in args.show.split(","):
            keys = lookup(query.strip(), universe)
            if not keys:
                print(f"{query}: not a function the game's sources define")
            for key in keys:
                address = universe[key]
                label = f"{key[0]} (0x{address:08X}, {key[1]})" if address else f"{key[0]} ({key[1]})"
                if key not in reached:
                    print(f"{label}: no session reached it")
                    continue
                print(f"{label}:")
                for session, row in sorted(reached[key], key=lambda item: item[1].first):
                    print(f"  {session}: {row.calls} calls, frames {row.first}-{row.last}, from {row.callers}")
        return 0

    table = collections.Counter()
    for key, address in universe.items():
        module = module_of(address, key[1], modules)
        table[(module, "all")] += 1
        if key in reached:
            table[(module, "ran")] += 1
    total = len(universe)
    done = sum(1 for key in universe if key in reached)
    print(f"game functions reached: {done} of {total} ({100.0 * done / max(total, 1):.1f}%)")
    for session, rows in sorted(runs.items()):
        count = sum(1 for row in rows if (row.function, row.source) in universe)
        print(f"  {session}: {count}")
    print(f"{'module':22} {'ran':>6} {'of':>6}")
    for module in sorted({key[0] for key in table}):
        print(f"{module:22} {table[(module, 'ran')]:6} {table[(module, 'all')]:6}")

    if args.index:
        args.index.parent.mkdir(parents=True, exist_ok=True)
        with args.index.open("w") as out:
            out.write("function\taddress\tmodule\tsource\tsession\tcalls\tfirst_frame\tlast_frame\tcallers\n")
            for key in sorted(reached):
                name, source = key
                address = universe.get(key, reached[key][0][1].address)
                for session, row in sorted(reached[key], key=lambda item: item[1].first):
                    out.write(f"{name}\t0x{address:08X}\t{module_of(address, source, modules)}\t{source}\t{session}\t"
                              f"{row.calls}\t{row.first}\t{row.last}\t{row.callers}\n")
    if args.unreached:
        args.unreached.parent.mkdir(parents=True, exist_ok=True)
        with args.unreached.open("w") as out:
            out.write("module\tfunction\taddress\tsource\n")
            rows = [(module_of(a, s, modules), n, a, s) for (n, s), a in universe.items() if (n, s) not in reached]
            for module, name, address, source in sorted(rows):
                out.write(f"{module}\t{name}\t0x{address:08X}\t{source}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
