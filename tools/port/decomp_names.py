#!/usr/bin/env python3
"""Apply the port's names to a checkout of the decomp (skiesrebuilt-direct).

The port's table (config/names.json, decisions 0022 and 0035) names the game's functions
and globals by retail address. The released decomp carries the same names. This tool
rewrites a decomp checkout in place so that every `fn_<address>` and `lbl_<address>` the
table names is called by its name:

    python3 tools/port/decomp_names.py check DECOMP_DIR     what apply would do; changes nothing
    python3 tools/port/decomp_names.py apply DECOMP_DIR     rename in DECOMP_DIR

Run it on a checkout made for the purpose (a worktree on a release branch), never on the
port's pinned submodule. It is idempotent: a name already applied is left as it is, so
it can be rerun as the table grows.

What it rewrites:
- config/GEAE8P/symbols.txt: the symbol's name (the address stays on the line, so dtk
  splits the same bytes under the new name);
- C sources and headers under src/, include/ and port/: code and comments, never the
  inside of a string or character literal, whose bytes are retail data;
- the per-unit configs config/GEAE8P/*.json: the symbol names in their values;
- the view types a source declares for a function's address (`Fn80011400Object`): named
  for the function instead (`BattleCharacterUnfadeObject`), as viewrename.py names them in
  the port. Types are not symbols, so nothing in the link sees them.

What it leaves:
- file names. A unit keeps its path (src/matching/fn_800E88FC.c), so splits.txt, the
  per-unit overrides keyed by path, the relinker's per-object tables and the canonical
  gate's same-commit documentation check (which keys on new split paths) see the tree
  they always have. A token that is part of a path (after `/`, or before `.c`, `.h`,
  `.o`) is never renamed;
- docs/ and tools/, which cite symbols by address (the port's `names.py find`
  translates);
- a token with more after it (`fn_800E88FC_inline` is another identifier). In code,
  `lbl_80311970.c` is a member of the global and is renamed.

It refuses, and leaves on its address name, a row whose name is already a symbol in
symbols.txt, a keyword, or an identifier anywhere in the decomp's code (outside comments
and strings); it lists them. That keeps the rename reversible, which the port's own tools
rely on (below). The rename changes no byte
the compiler emits for code or data, only symbol names, which is what the decomp's
matching check (relink, `dtk dol diff`, objdiff) proves on a machine with the
compilers and the retail data.

The port's own tools (datalayout, layoutcheck, aligncheck, linkgen, modules, inventory,
tables, names) work in the decomp's address names. Handed a renamed decomp (the public
release's extern/skiesrebuilt-direct), they read it through `addressed(decomp)`: a copy
under build/decomp-addressed with every applied name turned back into its address name
(symbols.txt by the address on each line, the sources and configs by the same token
rules as `apply`), refreshed when the decomp or the table changes. For a decomp that
still has its address names `addressed` returns the checkout itself. View types stay renamed in
that copy: no tool of the port reads the decomp's type names.

    python3 tools/port/decomp_names.py addressed DECOMP_DIR    print the path the tools read
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import names as port_names  # noqa: E402

SOURCE_DIRS = ("src", "include", "port")
SOURCE_SUFFIXES = {".c", ".h", ".inc", ".cpp", ".hpp"}
SYMBOLS = Path("config/GEAE8P/symbols.txt")
CONFIG_GLOB = "config/GEAE8P/*.json"
HEADER_DIRS = ("include", "third_party")
# A symbol token that is not part of a path or a longer identifier. In code a `.c` after
# it is a member (`lbl_80311970.c`), since paths there are string literals; in comments and
# configs it is a file name (`src/matching/fn_800E88FC.c`).
TOKEN_RE = re.compile(r"(?<![\w/$@.])((?:fn|lbl)_[0-9A-F]{8})(?![\w$]|\.[cho]\b)")
CODE_TOKEN_RE = re.compile(r"(?<![\w/$@.])((?:fn|lbl)_[0-9A-F]{8})(?![\w$])")
IDENTIFIER_RE = re.compile(r"[A-Za-z_$][A-Za-z0-9_$]*")
SYMBOL_LINE_RE = re.compile(r"^(\S+)( = )", re.MULTILINE)
MEMBER_RE = re.compile(r"(?:\.|->)\s*$")
KEYWORDS = port_names.KEYWORDS | {"asm", "__asm", "__declspec", "__attribute__", "bool", "true", "false"}


def table() -> dict[str, str]:
    """`fn_<address>` / `lbl_<address>` -> name, for every row of the port's table."""
    rows = {f"fn_{address}": name for address, name in port_names.load().items()}
    rows.update({f"lbl_{address}": entry["name"] for address, entry in port_names.load_data().items()})
    return rows


def split_c(text: str) -> list[tuple[str, str]]:
    """`text` as (kind, piece) runs: kind is code, comment or literal."""
    runs: list[tuple[str, str]] = []
    i = start = 0
    n = len(text)

    def flush(kind_end: int, kind: str) -> None:
        nonlocal start
        if kind_end > start:
            runs.append((kind, text[start:kind_end]))
        start = kind_end

    while i < n:
        c = text[i]
        if c == "/" and text.startswith("//", i):
            flush(i, "code")
            j = text.find("\n", i)
            j = n if j < 0 else j
            flush(j, "comment")
            i = j
        elif c == "/" and text.startswith("/*", i):
            flush(i, "code")
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            flush(j, "comment")
            i = j
        elif c in "\"'":
            flush(i, "code")
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            flush(j, "literal")
            i = j
        else:
            i += 1
    flush(n, "code")
    return runs


def code_identifiers(text: str) -> set[str]:
    """The identifiers `text`'s code uses, leaving out member names (after `.` or `->`)."""
    found: set[str] = set()
    for kind, piece in split_c(text):
        if kind != "code":
            continue
        for match in IDENTIFIER_RE.finditer(piece):
            if not MEMBER_RE.search(piece[max(0, match.start() - 4):match.start()]):
                found.add(match.group(0))
    return found


def rename_tokens(text: str, rows: dict[str, str], pattern: re.Pattern = TOKEN_RE) -> tuple[str, int]:
    count = 0

    def replace(match: re.Match) -> str:
        nonlocal count
        name = rows.get(match.group(1))
        if name is None:
            return match.group(0)
        count += 1
        return name
    return pattern.sub(replace, text), count


def rename_c(text: str, rows: dict[str, str]) -> tuple[str, int]:
    out, total = [], 0
    for kind, piece in split_c(text):
        if kind == "literal":
            out.append(piece)
            continue
        piece, count = rename_tokens(piece, rows, CODE_TOKEN_RE if kind == "code" else TOKEN_RE)
        out.append(piece)
        total += count
    return "".join(out), total


VIEW_TYPE_RE = re.compile(r"\}\s*(\w+)\s*;|\b(?:struct|union)\s+(\w+)\s*\{")


def rename_views(text: str) -> tuple[str, int]:
    """Names the view types a source declares for a function's address
    (`Fn80011400Object`) for the function instead, by the port's rule (viewrename.py,
    decision 0035 point 10). A name already an identifier in the source is left."""
    import viewrename
    pieces = split_c(text)
    code = "".join(piece for kind, piece in pieces if kind == "code")
    declared = {a or b for a, b in VIEW_TYPE_RE.findall(code)}
    taken = set(IDENTIFIER_RE.findall(code))
    rows: dict[str, str] = {}
    for old in sorted(declared):
        new = viewrename.new_name(old)
        if new and new not in taken and new not in rows.values():
            rows[old] = new
    if not rows:
        return text, 0
    pattern = re.compile(r"(?<![\w$])(" + "|".join(map(re.escape, sorted(rows, key=len, reverse=True))) + r")(?![\w$])")
    count = 0

    def replace(match: re.Match) -> str:
        nonlocal count
        count += 1
        return rows[match.group(1)]
    out = [piece if kind == "literal" else pattern.sub(replace, piece) for kind, piece in pieces]
    return "".join(out), len(rows)


def sources(root: Path) -> list[Path]:
    return sorted(path for directory in SOURCE_DIRS if (root / directory).is_dir()
                  for path in (root / directory).rglob("*")
                  if path.is_file() and path.suffix in SOURCE_SUFFIXES)


def plan(root: Path) -> tuple[dict[str, str], list[str], dict[str, str]]:
    """(rows to apply, refused rows, every symbol name in symbols.txt -> its line)."""
    rows = table()
    symbols_text = (root / SYMBOLS).read_text()
    symbol_names = {match.group(1) for match in SYMBOL_LINE_RE.finditer(symbols_text)}
    # Rows whose address symbol is still in the decomp; the rest are applied already or
    # name an address the decomp calls something else.
    pending = {old: new for old, new in rows.items() if old in symbol_names}
    # What a name must not already be: a symbol, a keyword, or an identifier anywhere in
    # the decomp's code (sources, headers and the SDK's headers; members after `.` or `->`
    # aside, though a member's declaration counts). Refusing every such name keeps the
    # rename reversible: after it, each code use of a table name is a renamed symbol,
    # which is what `addressed` relies on.
    taken: dict[str, str] = {}
    for path in sources(root) + sorted(p for d in HEADER_DIRS if (root / d).is_dir()
                                       for p in (root / d).rglob("*.h")):
        for word in code_identifiers(path.read_text(encoding="utf-8", errors="replace")):
            taken.setdefault(word, str(path.relative_to(root)))
    for name in symbol_names:
        taken.setdefault(name, str(SYMBOLS))
    for word in KEYWORDS:
        taken.setdefault(word, "a keyword")
    refused, apply_rows, seen = [], {}, {}
    for old, new in sorted(pending.items()):
        if new in taken:
            refused.append(f"{old}: {new} is already an identifier ({taken[new]})")
        elif new in seen:
            refused.append(f"{old}: {new} is also the name for {seen[new]}")
        else:
            apply_rows[old] = new
            seen[new] = old
    return apply_rows, refused, pending


def run(root: Path, write: bool) -> int:
    if not (root / SYMBOLS).is_file():
        print(f"decomp_names: {root} has no {SYMBOLS}; is it a decomp checkout?", file=sys.stderr)
        return 2
    rows, refused, pending = plan(root)
    files = [root / SYMBOLS] + sources(root) + sorted(root.glob(CONFIG_GLOB))
    changed = uses = views = 0
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        if path.suffix in SOURCE_SUFFIXES:
            new, count = rename_c(text, rows)
            new, renamed = rename_views(new)
            views += renamed
            count += renamed
        else:
            new, count = rename_tokens(text, rows)
        if path.suffix == ".json" and count:
            json.loads(new)
        if count:
            changed += 1
            uses += count
            if write:
                path.write_text(new, encoding="utf-8")
    for line in refused:
        print(f"refused {line}", file=sys.stderr)
    functions = sum(1 for old in rows if old.startswith("fn_"))
    verb = "renamed" if write else "would rename"
    print(f"decomp_names: {verb} {functions} function(s) and {len(rows) - functions} global(s) "
          f"({uses} uses in {changed} file(s)) and {views} view type(s); "
          f"{len(refused)} of {len(pending)} pending row(s) refused")
    return 0


NAME_TOKEN_RE = re.compile(r"(?<![\w/$@.])([A-Za-z_][A-Za-z0-9_]*)(?![\w$]|\.[cho]\b)")
CODE_NAME_TOKEN_RE = re.compile(r"(?<![\w/$@.])([A-Za-z_][A-Za-z0-9_]*)(?![\w$])")
ADDRESS_LINE_RE = re.compile(r"^(\S+) = \.\w+:0x([0-9A-Fa-f]{8});", re.MULTILINE)
REPO_ROOT = Path(__file__).resolve().parents[2]
ADDRESSED = REPO_ROOT / "build" / "decomp-addressed"
REWRITTEN_DIRS = set(SOURCE_DIRS) | {"config"}


def applied_names(root: Path) -> dict[str, str]:
    """name -> `fn_<address>` / `lbl_<address>` for every table row applied in `root`."""
    functions = port_names.load()
    data = {address: entry["name"] for address, entry in port_names.load_data().items()}
    applied: dict[str, str] = {}
    for match in ADDRESS_LINE_RE.finditer((root / SYMBOLS).read_text(encoding="utf-8")):
        name, address = match.group(1), match.group(2).upper()
        if functions.get(address) == name:
            applied[name] = f"fn_{address}"
        elif data.get(address) == name:
            applied[name] = f"lbl_{address}"
    return applied


def _restore(text: str, back: dict[str, str], pattern: re.Pattern = NAME_TOKEN_RE) -> str:
    return pattern.sub(lambda match: back.get(match.group(1), match.group(0)), text)


def restore_c(text: str, back: dict[str, str]) -> str:
    return "".join(piece if kind == "literal"
                   else _restore(piece, back, CODE_NAME_TOKEN_RE if kind == "code" else NAME_TOKEN_RE)
                   for kind, piece in split_c(text))


def addressed(decomp: Path, cache: Path = ADDRESSED) -> Path:
    """`decomp`, or for a renamed decomp an address-named copy of it, for the port's tools."""
    decomp = decomp.resolve()
    if not (decomp / SYMBOLS).is_file():
        return decomp
    back = applied_names(decomp)
    if not back:
        return decomp
    import hashlib
    import os
    import shutil
    import tempfile
    stamp = hashlib.sha256()
    for part in (str(decomp).encode(), Path(__file__).read_bytes(), port_names.TABLE.read_bytes()):
        stamp.update(part)
    for path in sorted(p for d in REWRITTEN_DIRS if (decomp / d).is_dir() for p in (decomp / d).rglob("*")):
        if path.is_file():
            info = path.stat()
            stamp.update(f"{path.relative_to(decomp)}:{info.st_size}:{info.st_mtime_ns}".encode())
    stamp = stamp.hexdigest()
    target = cache / stamp[:16]
    if (target / SYMBOLS).is_file():
        return target
    cache.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="tmp-", dir=cache))
    for entry in decomp.iterdir():
        if entry.name not in REWRITTEN_DIRS:
            os.symlink(entry, work / entry.name)
            continue
        for path in entry.rglob("*"):
            out = work / path.relative_to(decomp)
            if path.is_dir():
                out.mkdir(parents=True, exist_ok=True)
                continue
            out.parent.mkdir(parents=True, exist_ok=True)
            if path.suffix in SOURCE_SUFFIXES:
                out.write_text(restore_c(path.read_text(encoding="utf-8", errors="surrogateescape"), back),
                               encoding="utf-8", errors="surrogateescape")
            elif path == decomp / SYMBOLS:
                out.write_text(ADDRESS_LINE_RE.sub(
                    lambda m: back.get(m.group(1), m.group(1)) + m.group(0)[len(m.group(1)):],
                    path.read_text(encoding="utf-8")), encoding="utf-8")
            elif path.parent == decomp / "config/GEAE8P" and path.suffix == ".json":
                out.write_text(_restore(path.read_text(encoding="utf-8"), back), encoding="utf-8")
            else:
                shutil.copy2(path, out)
    try:
        os.replace(work, target)
    except OSError:
        shutil.rmtree(work, ignore_errors=True)  # another process made it first
    for old in cache.iterdir():
        if old != target and not old.name.startswith("tmp-"):
            shutil.rmtree(old, ignore_errors=True)
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("command", choices=("check", "apply", "addressed"))
    parser.add_argument("decomp", type=Path, help="the decomp checkout")
    args = parser.parse_args()
    if args.command == "addressed":
        print(addressed(args.decomp))
        return 0
    return run(args.decomp.resolve(), write=args.command == "apply")


if __name__ == "__main__":
    sys.exit(main())
