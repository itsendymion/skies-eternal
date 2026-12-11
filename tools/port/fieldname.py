#!/usr/bin/env python3
"""Rename fields of one struct everywhere the sources use them (decision 0035).

    python3 tools/port/fieldname.py SkiesTask slots_28=slots flags_18=flags ...

A field name like `flags_18` is declared by hundreds of the decomp's per-function views,
so a text search cannot tell one struct's field from another's. This reads every source
under src/ with libclang (the build's own arguments where `--build` compiles it, generic
ones otherwise) and renames a member only where it resolves to a field of STRUCT: member
accesses, `offsetof(STRUCT, field)` and the declaration itself. A use it cannot place
(a member reached in a macro's body) is renamed in the macro's text when the macro's line
names the struct, and listed otherwise.

What it misses (the SkiesTask run, 2026-12-07): a member written inside a macro's
argument (`HOST(((SkiesTask *)x)->slots_28[0])`), a macro body whose line does not name
the struct (`#define PAYLOAD(task) ((T *)(task)->slots_28[0])`), and sources outside the
units-only build (src/features). The compile finds the first two; grep for the rest.

Prove the result with `samecode.py --asm`: a field name is not in the machine code, and a
use left behind does not compile.
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from multiprocessing import Pool
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SUFFIXES = (".c", ".cpp", ".h", ".hpp", ".inc")

_STRUCT = ""
_FIELDS: dict[str, str] = {}


def arguments(build: Path) -> dict[str, list[str]]:
    """{source: arguments} for every .c/.cpp under src/ (generic ones where the build doesn't compile it)."""
    sys.path.insert(0, str(Path(__file__).parent))
    import aligncheck
    found = {}
    commands = build / "compile_commands.json"
    if commands.exists():
        for entry in json.loads(commands.read_text(encoding="utf-8")):
            path = Path(entry["file"]).resolve()
            if path.is_relative_to(ROOT / "src"):
                args = entry.get("arguments") or shlex.split(entry["command"])
                out, skip = [], False
                for arg in args[1:]:
                    if skip:
                        skip = False
                        continue
                    if arg in ("-o", "-c"):
                        skip = arg == "-o"
                        continue
                    if arg != entry["file"]:
                        out.append(arg)
                found[str(path)] = out
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix in (".c", ".cpp") and str(path) not in found and "/vendor/" not in str(path):
            found[str(path)] = aligncheck._generic_arguments(path)
    return found


def _init(struct: str, fields: dict[str, str]) -> None:
    global _STRUCT, _FIELDS
    _STRUCT, _FIELDS = struct, fields


def scan(job: tuple[str, list[str]]) -> tuple[set, set]:
    """({(file, byte offset, field)} to rename, {(file, line, field)} reached through a macro)."""
    import clang.cindex as ci

    path, args = job
    tu = ci.Index.create().parse(path, args=args + ["-w", "-ferror-limit=0"])
    places, macros = set(), set()
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind not in (ci.CursorKind.MEMBER_REF_EXPR, ci.CursorKind.FIELD_DECL, ci.CursorKind.MEMBER_REF):
            continue
        field = cursor if cursor.kind == ci.CursorKind.FIELD_DECL else cursor.referenced
        if field is None or field.kind != ci.CursorKind.FIELD_DECL or field.spelling not in _FIELDS:
            continue
        parent = field.semantic_parent
        while parent is not None and parent.is_anonymous():
            parent = parent.semantic_parent    # a member of an anonymous union is the struct's own
        if parent is None or parent.spelling != _STRUCT:
            continue
        location = cursor.location
        if location.file is None or not Path(location.file.name).resolve().is_relative_to(ROOT / "src"):
            continue
        name = field.spelling
        source = Path(location.file.name).resolve()
        data = source.read_bytes()
        offset = location.offset
        if data[offset:offset + len(name)] == name.encode() and \
                not re.match(rb"\w", data[offset + len(name):offset + len(name) + 1]):
            places.add((str(source), offset, name))
        else:
            macros.add((str(source), location.line, name))
    return places, macros


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("struct")
    parser.add_argument("renames", nargs="+", help="OLD=NEW")
    parser.add_argument("--build", type=Path, default=ROOT / "build/units-only")
    parser.add_argument("-j", "--jobs", type=int, default=None)
    args = parser.parse_args()
    fields = dict(rename.split("=", 1) for rename in args.renames)
    import os
    jobs = sorted(arguments(args.build.resolve()).items())
    places, macros = set(), set()
    with Pool(args.jobs or os.cpu_count() or 4, initializer=_init, initargs=(args.struct, fields)) as pool:
        for found, through in pool.imap_unordered(scan, jobs, chunksize=4):
            places |= found
            macros |= through
    by_file: dict[str, list] = {}
    for path, offset, name in places:
        by_file.setdefault(path, []).append((offset, name))
    # offsetof(STRUCT, field) and a macro's text that names the struct.
    struct = re.escape(args.struct)
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix not in SUFFIXES or not path.is_file():
            continue
        data = path.read_bytes()
        text = data.decode("utf-8", "replace")
        for name in fields:
            for match in re.finditer(r"offsetof\(\s*(?:struct\s+)?%s\s*,\s*(%s)\b" % (struct, re.escape(name)), text):
                by_file.setdefault(str(path), []).append((len(text[:match.start(1)].encode()), name))
            for match in re.finditer(r"^#\s*define\b[^\n]*(?:\\\n[^\n]*)*", text, re.MULTILINE):
                if not re.search(r"\b%s\b" % struct, match.group(0)):
                    continue
                for use in re.finditer(r"(?:->|\.)\s*(%s)\b" % re.escape(name), match.group(0)):
                    by_file.setdefault(str(path), []).append(
                        (len(text[:match.start() + use.start(1)].encode()), name))
    renamed = 0
    for path, edits in sorted(by_file.items()):
        data = Path(path).read_bytes()
        for offset, name in sorted(set(edits), reverse=True):
            if data[offset:offset + len(name)] != name.encode():
                continue
            data = data[:offset] + fields[name].encode() + data[offset + len(name):]
            renamed += 1
        Path(path).write_bytes(data)
    for path, line, name in sorted(macros)[:40]:
        print(f"  reached through a macro: {Path(path).relative_to(ROOT)}:{line}: {name}")
    print(f"fieldname: {renamed} use(s) of {args.struct}'s fields renamed in {len(by_file)} file(s); "
          f"{len(macros)} use(s) reached through a macro (renamed in the macro's text where it names "
          f"{args.struct}; a build shows any left)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
