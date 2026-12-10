#!/usr/bin/env python3
"""Find retail data declared as an array the x86-64 compiler may assume is 16-byte aligned.

The x86-64 ABI gives a global array of 16 bytes or more an alignment of 16, and clang
trusts that for an `extern` declaration too: it may copy such an array with an aligned
vector move (`movaps`, `vmovaps`). Retail data keeps its retail address (the retail image
lays the DOL's data out at its own offsets, decision 0005), so `extern f32
lbl_80303438[6]` (24 bytes, at an address 8 past a multiple of 16) faulted on the Steam
Deck the first time the field ran an effect (docs/lessons-learned.md, "x86-64 alignment").
arm64 has no aligned move that faults, so the Mac and Android never showed it; Windows
x64 has the same rule.

An array whose first bound is left out (`extern f32 lbl_80303438[];`) has an incomplete
type, which carries no such promise, and indexes the same.

`check` reads every source under src/ with libclang, for x86-64, and fails on each
`extern` declaration of a retail data symbol (config/GEAE8P/symbols.txt, or a label
named by its address, or by its name in config/names.json) whose address is not a multiple of 16 and whose declared type is an array of 16 bytes or more. `fix`
rewrites those declarations to leave the first bound out (or lists the ones it can't,
such as an array typedef), unless the source takes the label's sizeof.

    python3 tools/port/aligncheck.py check [--build build/units-only]
    python3 tools/port/aligncheck.py fix   [--build build/units-only]
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from multiprocessing import Pool
from pathlib import Path

import names

ROOT = Path(__file__).resolve().parents[2]
TARGET = "--target=x86_64-linux-gnu"
SYMBOL_RE = re.compile(r"^(\S+) = (\.\w+):0x([0-9A-Fa-f]+);.*type:object")

_MISALIGNED: dict[str, int] = {}


def data_symbols(symbols: Path) -> dict[str, int]:
    """Every data symbol's retail address."""
    out = {}
    for line in symbols.read_text(encoding="utf-8").splitlines():
        match = SYMBOL_RE.match(line)
        if match:
            out[match.group(1)] = int(match.group(3), 16)
    return out


LABEL_RE = re.compile(r"lbl_(8[0-9A-Fa-f]{7})")


def address_of(name: str) -> int | None:
    """A data symbol's retail address: from symbols.txt, or from a label's own name (a
    label inside another symbol, such as lbl_803033F8 in lbl_803033B0, has no line)."""
    if name in _MISALIGNED:
        return _MISALIGNED[name]
    match = LABEL_RE.fullmatch(name)
    return int(match.group(1), 16) if match else None


def _arguments(entry: dict) -> list[str]:
    args = entry.get("arguments") or shlex.split(entry["command"])
    out, skip = [], False
    for arg in args[1:]:
        if skip:
            skip = False
            continue
        if arg in ("-o", "-c"):
            skip = arg == "-o"
            continue
        if arg == entry["file"] or arg.startswith("-W") or arg.startswith("--target") or arg.startswith("-march"):
            continue
        out.append(arg)
    return out


def _generic_arguments(path: Path) -> list[str]:
    """Arguments for a source the units-only build doesn't compile (the port's own code,
    which needs aurora): its includes, without the headers it can't find."""
    includes = ["src", "src/host", "src/game/include", "src/sdk", "src/features", "src/formats", "src/devtools",
                "extern/aurora/include", "extern/lua"]
    args = [f"-I{ROOT / i}" for i in includes]
    if path.suffix in (".cpp", ".hpp"):
        return ["-x", "c++", "-std=c++20"] + args
    return ["-x", "c", "-std=gnu11"] + args


def _init(misaligned: dict[str, int]) -> None:
    global _MISALIGNED
    _MISALIGNED = misaligned


def scan(job: tuple[str, list[str]]) -> list[dict]:
    """The hazardous extern declarations in one source and the headers it includes."""
    import clang.cindex as ci

    path, args = job
    index = ci.Index.create()
    tu = index.parse(path, args=args + [TARGET, "-w", "-ferror-limit=0"])
    hits = []

    def visit(cursor) -> None:
        for child in cursor.get_children():
            location = child.location
            if location.file is None:
                continue
            name = str(location.file.name)
            if not name.startswith(str(ROOT / "src")):
                continue
            if child.kind == ci.CursorKind.VAR_DECL:
                address = address_of(names.label(child.spelling))
                if (address is not None and address % 16 and child.storage_class == ci.StorageClass.EXTERN
                        and not child.is_definition()):
                    t = child.type.get_canonical()
                    if t.kind == ci.TypeKind.CONSTANTARRAY and t.get_size() >= 16:
                        hits.append({"file": str(Path(name).relative_to(ROOT)), "line": location.line,
                                     "column": location.column, "name": child.spelling,
                                     "address": address, "size": t.get_size(),
                                     "type": child.type.spelling})
            visit(child)

    visit(tu.cursor)
    return hits


def jobs(build: Path) -> list[tuple[str, list[str]]]:
    """Every source under src/: the units-only build's with their own arguments, the rest
    (the port's code that needs aurora) with generic ones."""
    out = {}
    commands = build / "compile_commands.json"
    if commands.exists():
        for entry in json.loads(commands.read_text(encoding="utf-8")):
            path = Path(entry["file"]).resolve()
            if str(path).startswith(str(ROOT / "src")):
                out[str(path)] = _arguments(entry)
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix in (".c", ".cpp") and str(path) not in out and "/vendor/" not in str(path):
            out[str(path)] = _generic_arguments(path)
    return sorted(out.items())


def find(build: Path, symbols: Path, workers: int) -> list[dict]:
    misaligned = data_symbols(symbols)
    with Pool(workers, initializer=_init, initargs=(misaligned,)) as pool:
        results = pool.map(scan, jobs(build), chunksize=8)
    unique = {}
    for hits in results:
        for hit in hits:
            unique[(hit["file"], hit["line"], hit["column"])] = hit
    return [unique[key] for key in sorted(unique)]


def rewrite(hits: list[dict]) -> tuple[int, list[dict]]:
    """Leaves the first bound out of each declaration; returns (rewritten, left alone)."""
    by_file: dict[str, list[dict]] = {}
    for hit in hits:
        by_file.setdefault(hit["file"], []).append(hit)
    done, left = 0, []
    for file, file_hits in sorted(by_file.items()):
        path = ROOT / file
        lines = path.read_text(encoding="utf-8").split("\n")
        text = "\n".join(lines)
        for hit in file_hits:
            if re.search(r"sizeof\s*\(?\s*" + re.escape(hit["name"]) + r"\b(?!\s*\[)", text):
                left.append(dict(hit, why="the source takes its sizeof"))
                continue
            line = lines[hit["line"] - 1]
            start = hit["column"] - 1
            if line[start:start + len(hit["name"])] != hit["name"]:
                left.append(dict(hit, why="declared through a macro"))
                continue
            rest = line[start + len(hit["name"]):]
            match = re.match(r"(\s*)\[\s*[^\]\s][^\]]*\]", rest)
            if match is None:
                left.append(dict(hit, why="no bound to leave out (an array typedef?)"))
                continue
            end = start + len(hit["name"]) + match.end()
            lines[hit["line"] - 1] = line[:start + len(hit["name"])] + match.group(1) + "[]" + line[end:]
            done += 1
        path.write_text("\n".join(lines), encoding="utf-8")
    return done, left


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["check", "fix"])
    parser.add_argument("--build", type=Path, default=ROOT / "build" / "units-only")
    parser.add_argument("--symbols", type=Path, default=None)
    parser.add_argument("-j", "--jobs", type=int, default=None)
    args = parser.parse_args()
    import os
    hits = find(args.build, args.symbols or names.decomp_symbols_txt(), args.jobs or os.cpu_count() or 4)
    if args.command == "fix":
        done, left = rewrite(hits)
        print(f"aligncheck: left the first bound out of {done} declarations")
        for hit in left:
            print(f"  {hit['file']}:{hit['line']}: {hit['name']} ({hit['type']}, {hit['size']} bytes at "
                  f"0x{hit['address']:08X}): {hit['why']}; fix by hand")
        return 1 if left else 0
    for hit in hits:
        print(f"{hit['file']}:{hit['line']}: extern {hit['name']} is {hit['type']} ({hit['size']} bytes) at "
              f"0x{hit['address']:08X}, {hit['address'] % 16} past a multiple of 16: x86-64 may copy it with an "
              f"aligned move; leave its first bound out ({hit['name']}[])")
    if hits:
        print(f"aligncheck: {len(hits)} declarations (python3 tools/port/aligncheck.py fix)")
        return 1
    print("aligncheck: no extern retail array an x86-64 compiler may take as 16-byte aligned")
    return 0


if __name__ == "__main__":
    sys.exit(main())
