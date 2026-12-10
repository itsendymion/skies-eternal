#!/usr/bin/env python3
"""Merge a run of one-function sources into one consolidated source (decision 0021, step 2).

    python3 tools/port/consolidate.py src/engine/task/task.c 0x80226060 0x8022697C

writes the named source from every `fn_<address>.c` of its folder whose address is in
the range (both ends included), in address order, removes those files and repoints
their links in docs/functions/README.md. Each
function keeps everything its own file had (comments, types, declarations), under a
line that keeps its retail address findable:

    /* --- 0x80226704: create a payload task after its parent --- */

Only what must be shared moves: `#include` lines and the one-line typedefs of the basic
types (s32, u8, f32, ...) go to the top, once. A source built with multiply-add fusing
(`#pragma STDC FP_CONTRACT ON` as its first line, decision 0013) keeps it: the pragma is
switched on before such a function and off after it.

The result is a starting point. Declarations that disagreed between the files now meet
in one and stop the compile; settle them by hand (in a commit of their own when it
changes a call), then prove the merge with tools/port/samecode.py.

If the named source exists, the functions are merged into it in address order.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

from decomp import REPO_ROOT

FN_RE = re.compile(r"fn_([0-9A-F]{8})\.c$")
MARKER_RE = re.compile(r"^/\* --- 0x([0-9A-F]{8})\b.*--- \*/$", re.MULTILINE)
INCLUDE_RE = re.compile(r'^#include\s+["<][^">]+[">]\s*$')
BASIC_TYPEDEF_RE = re.compile(
    r"^typedef\s+(?:(?:signed|unsigned|char|short|int|long|float|double)\s+)+\w+;\s*$")
PRAGMA = "#pragma STDC FP_CONTRACT ON"
OVERRIDE_RE = re.compile(r"Override for src/matching/fn_[0-9A-F]{8}\.c\s+\(([^)]*)\)")
FUNCTION_DOCS = REPO_ROOT / "docs/functions/README.md"


def documented() -> dict[int, str]:
    result = {}
    for line in FUNCTION_DOCS.read_text(encoding="utf-8").splitlines():
        match = re.match(r"\| `fn_([0-9A-F]{8})[^|]*\| [^|]+ \| ([^|]+) \|", line)
        if match:
            result[int(match.group(1), 16)] = match.group(2).strip()
    return result


def split_source(text: str) -> tuple[bool, list[str], list[str], str]:
    """(fused, includes, basic typedefs, the rest) of one function's source."""
    lines = text.splitlines()
    fused = bool(lines) and lines[0].strip().startswith(PRAGMA)
    if fused:
        lines = lines[1:]
    includes, typedefs, rest = [], [], []
    for line in lines:
        if INCLUDE_RE.match(line):
            includes.append(line.strip())
        elif BASIC_TYPEDEF_RE.match(line):
            typedefs.append(" ".join(line.split()))
        else:
            rest.append(line)
    body = re.sub(r"\n{3,}", "\n\n", "\n".join(rest)).strip("\n")
    return fused, includes, typedefs, body


def existing_sections(text: str) -> tuple[str, dict[int, str]]:
    """(the part above the first function, {address: its section}) of a consolidated source."""
    marks = list(MARKER_RE.finditer(text))
    if not marks:
        raise SystemExit("error: the existing source has no `/* --- 0x<address>: ... --- */` lines")
    sections = {}
    for mark, following in zip(marks, marks[1:] + [None]):
        end = following.start() if following else len(text)
        sections[int(mark.group(1), 16)] = text[mark.start():end].strip("\n")
    return text[:marks[0].start()].rstrip("\n"), sections


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("out", type=Path, help="the consolidated source, in its module's folder")
    parser.add_argument("first", help="the first function's address")
    parser.add_argument("last", help="the last function's address")
    args = parser.parse_args()
    out = args.out.resolve()
    low, high = int(args.first, 16), int(args.last, 16)
    sources = {}
    for path in sorted(out.parent.glob("fn_*.c")):
        address = int(FN_RE.search(path.name).group(1), 16)
        if low <= address <= high:
            sources[address] = path
    if not sources:
        raise SystemExit(f"error: no fn_<address>.c in {out.parent} from {low:08X} to {high:08X}")

    notes = documented()
    includes: list[str] = []
    typedefs: list[str] = []
    sections: dict[int, str] = {}
    for address, path in sources.items():
        text = path.read_text(encoding="utf-8")
        fused, its_includes, its_typedefs, body = split_source(text)
        includes += [line for line in its_includes if line not in includes]
        typedefs += [line for line in its_typedefs if line not in typedefs]
        found = OVERRIDE_RE.search(text)
        what = notes.get(address) or (" ".join(found.group(1).replace("\n *", " ").split()) if found else "")
        mark = f"/* --- 0x{address:08X}: {what} --- */" if what else f"/* --- 0x{address:08X} --- */"
        # an ON part-way down a file (`/* skies: on */`) that the file's end closed
        last_on = body.rfind(PRAGMA)
        if last_on >= 0 and "#pragma STDC FP_CONTRACT" not in body[last_on + len(PRAGMA):]:
            body = body.rstrip("\n") + "\n#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */"
        if fused:
            body = (f"{PRAGMA} /* retail built this function's file with -fp_contract on (decision 0013) */\n"
                    f"{body}\n#pragma STDC FP_CONTRACT OFF")
        sections[address] = f"{mark}\n\n{body}"

    if out.exists():
        head, old = existing_sections(out.read_text(encoding="utf-8"))
        overlap = sorted(set(old) & set(sections))
        if overlap:
            raise SystemExit(f"error: {out.name} already has {overlap[0]:08X}")
        missing = [line for line in includes + typedefs if line not in head]
        if missing:
            head += "\n" + "\n".join(missing)
        sections.update(old)
    else:
        head = "\n".join(["/*", f" * {out.stem}: (say what this source is)", " */", ""] + includes
                         + ([""] if includes and typedefs else []) + typedefs)
    text = head + "\n\n" + "\n\n".join(sections[address] for address in sorted(sections)) + "\n"
    out.write_text(text, encoding="utf-8")
    # docs/functions/README.md links a documented function to its source.
    docs = FUNCTION_DOCS.read_text(encoding="utf-8")
    folder = out.parent.relative_to(REPO_ROOT).as_posix()
    for path in sources.values():
        docs = docs.replace(f"{folder}/{path.name}", f"{folder}/{out.name}")
    FUNCTION_DOCS.write_text(docs, encoding="utf-8")
    subprocess.run(["git", "rm", "-q", "--"] + [str(path) for path in sources.values()], cwd=REPO_ROOT, check=True)
    print(f"consolidate: {len(sources)} function(s) into {out.relative_to(REPO_ROOT)} "
          f"({len(sections)} in all); now compile it and run samecode")
    return 0


if __name__ == "__main__":
    sys.exit(main())
