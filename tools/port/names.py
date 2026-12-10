#!/usr/bin/env python3
"""The names of the game's functions (decision 0022) and globals (decision 0035).

The decomp calls every function by its retail address (`fn_800E88FC`). The port gives a
function a real name once somebody has worked out what it does. `config/names.json` is
the one table: retail address -> name. The marker above each definition keeps the
address (`/* --- 0x800E88FC: what it does --- */`), so a function is still found by the
address the decomp, the lessons and Dolphin know it by.

    python3 tools/port/names.py find fn_800E88FC      (or 0x800E88FC, or a name)
    python3 tools/port/names.py apply                 rename every table entry in the tree
    python3 tools/port/names.py check                 the table and the tree agree

To name functions: add their rows to config/names.json, run `apply`, build, and prove
the commit with samecode.py (which reads the table and compares under address names, so
a rename compares as the same code). `apply` rewrites the `fn_<address>` token wherever
code or configuration uses it: every source under src/, and the layout checks' allowlists and
curated layouts under config/. It refuses a name that is already an identifier anywhere in the tree, in
aurora's headers or in the C library, because the game's functions share one namespace
with all of them. Documents under docs/ keep the address names they were written with;
`find` translates.

Globals work the same way (decision 0035). The table's `data` section maps a retail
data address to a name, a one-line `what` and the `evidence` for it; `apply` rewrites
the `lbl_<address>` token as it does `fn_<address>`, and `find lbl_80347450` (or the
name) translates. It refuses a label that src/musyx (which keeps the decomp's names) or a
generated source uses, since those would go on saying lbl_<address> for the same object.

The tools that key on a retail symbol read the table too: linkgen.py (the table that
turns a guest function address into a host function, and the retail data it defines),
prototypes.py, samecode.py, and for data datalayout.py, layoutcheck.py, aligncheck.py,
unify.py and decomp.py. They work in address names inside and read sources and the
curated configs through `label` and `to_addresses`; what they print goes back through
`to_names`.
"""

from __future__ import annotations

import argparse
import bisect
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "config/names.json"
SOURCE_ROOTS = (ROOT / "src/game", ROOT / "src/engine")
SOURCE_SUFFIXES = {".c", ".h", ".cpp", ".hpp", ".cc", ".inc", ".m", ".mm"}
# Curated configuration that names the port's functions: the layout checks' allowlists
# and the curated layouts. The rest is generated and keyed by address (modules.json,
# retail_data.json), is the table itself, or cites the decomp and the SDK by the
# decomp's names (module_ranges.json, platform_symbols.json, bridge.json).
CONFIG_APPLY = {"layout_checks.json", "data_layouts.json"}
GENERATED = {ROOT / "src/sdk/bridge_generated.c"}
MARKER_RE = re.compile(r"^/\* --- 0x([0-9A-F]{8})\b", re.MULTILINE)
# Not a file of the decomp (`src/matching/fn_800E88FC.c`), which keeps its name.
TOKEN_RE = re.compile(r"\bfn_([0-9A-F]{8})\b(?!\.[ch]\b)")
# A label is never a file name, and `.c` after one is a field (`lbl_80311970.c`).
LABEL_RE = re.compile(r"\blbl_([0-9A-F]{8})\b")
# Sources that keep the decomp's data names: MusyX (left in its own shape, 0022) and
# what a generator writes (a rename there would be undone by the next run).
KEEP_LABELS = (ROOT / "src/musyx",)
GENERATED_RE = re.compile(r"\A(?:.*\n){0,4}.*\b[Gg]enerated (?:by|from)\b")
DATA_FIELDS = ("name", "what", "evidence")
IDENTIFIER_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
NAME_RE = re.compile(r"[a-z][a-z0-9]*(?:_[a-z0-9]+)+")
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if
inline int long register restrict return short signed sizeof static struct switch typedef union unsigned
void volatile while main""".split())


def load(path: Path = TABLE) -> dict[str, str]:
    """{address as eight upper-case hex digits: name} of the functions."""
    if not path.exists():
        return {}
    return dict(json.loads(path.read_text(encoding="utf-8")).get("names", {}))


def load_data(path: Path = TABLE) -> dict[str, dict]:
    """{address: {"name", "what", "evidence"}} of the globals."""
    if not path.exists():
        return {}
    return dict(json.loads(path.read_text(encoding="utf-8")).get("data", {}))


def by_name(path: Path = TABLE) -> dict[str, str]:
    """{name: `fn_<address>`}, for tools that read the decomp's symbols."""
    return {name: f"fn_{address}" for address, name in load(path).items()}


def data_by_name(path: Path = TABLE) -> dict[str, str]:
    """{name: `lbl_<address>`}."""
    return {entry["name"]: f"lbl_{address}" for address, entry in load_data(path).items()}


_TABLES: dict[str, dict[str, str]] | None = None


def _tables() -> dict[str, dict[str, str]]:
    global _TABLES
    if _TABLES is None:
        functions, data = by_name(), data_by_name()
        _TABLES = {"labels": data, "back": {**functions, **data},
                   "names": {retail: name for name, retail in {**functions, **data}.items()}}
    return _TABLES


def label(identifier: str) -> str:
    """A global's address name (`lbl_<address>`) for its table name; anything else as it is."""
    return _tables()["labels"].get(identifier, identifier)


_NAME_PATTERN = re.compile(r"(?<![\w.])[a-z][a-z0-9_]*(?![\w$])")
_ADDRESS_PATTERN = re.compile(r"\b(?:fn|lbl)_[0-9A-F]{8}\b")


def to_addresses(text: str) -> str:
    """`text` with every table name replaced by its `fn_<address>` or `lbl_<address>`."""
    back = _tables()["back"]
    if not back:
        return text
    return _NAME_PATTERN.sub(lambda match: back.get(match.group(0), match.group(0)), text)


def to_names(text: str) -> str:
    """`text` with every `fn_<address>` and `lbl_<address>` the table names replaced by its name."""
    forward = _tables()["names"]
    if not forward:
        return text
    return _ADDRESS_PATTERN.sub(lambda match: forward.get(match.group(0), match.group(0)), text)


def data_pattern() -> str:
    """A regular expression for a data symbol in a source: `lbl_<address>` or a global's name."""
    named = sorted(_tables()["labels"], key=len, reverse=True)
    return "(?:" + "|".join([r"lbl_[0-9A-F]{8}"] + [re.escape(name) for name in named]) + ")"


def render(names: dict[str, str], data: dict[str, dict]) -> str:
    table = {
        "_comment": "Retail address -> the port's name for the function there (decision 0022), and in `data` for "
                    "the global there, with what it is and the evidence (decision 0035). Edit, then run "
                    "tools/port/names.py apply. A function or global without a row is still fn_<address> or "
                    "lbl_<address>.",
        "names": dict(sorted(names.items())),
        "data": {address: {field: data[address].get(field, "") for field in DATA_FIELDS}
                 for address in sorted(data)},
    }
    return json.dumps(table, indent=1) + "\n"


def save(names: dict[str, str], data: dict[str, dict]) -> None:
    TABLE.write_text(render(names, data), encoding="utf-8")


def tree_files() -> list[Path]:
    files = []
    for path in sorted((ROOT / "src").rglob("*")):
        if path.is_file() and path.suffix in SOURCE_SUFFIXES and path not in GENERATED:
            files.append(path)
    for path in sorted((ROOT / "config").glob("*.json")):
        if path.name in CONFIG_APPLY:
            files.append(path)
    return files


def markers() -> dict[str, Path]:
    """{address: the source that defines it}."""
    found: dict[str, Path] = {}
    for root in SOURCE_ROOTS:
        for path in sorted(root.rglob("*.c")):
            for address in MARKER_RE.findall(path.read_text(encoding="utf-8", errors="replace")):
                found[address] = path
    return found


def library_names() -> set[str]:
    """What the C library and maths library export here (Linux); another host's are
    checked there by `check --reserved`."""
    names: set[str] = set()
    for library in ("libc.so.6", "libm.so.6"):
        for folder in ("/lib/x86_64-linux-gnu", "/usr/lib/x86_64-linux-gnu", "/lib64", "/usr/lib64",
                       "/lib/aarch64-linux-gnu"):
            path = Path(folder) / library
            if path.exists():
                result = subprocess.run(["nm", "-D", "--defined-only", str(path)], capture_output=True, text=True)
                names |= {line.split()[-1].split("@")[0] for line in result.stdout.splitlines() if line.split()}
                break
    return names


def taken_identifiers(skip_names: set[str]) -> dict[str, str]:
    """{identifier: where it is} for everything a new name must not collide with."""
    taken: dict[str, str] = {}
    roots = [ROOT / "src", ROOT / "extern/aurora/include", ROOT / "extern/aurora/lib"]
    for root in roots:
        if not root.exists():
            continue
        for path in root.rglob("*"):
            if not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            for word in set(IDENTIFIER_RE.findall(text)):
                if word not in skip_names:
                    taken.setdefault(word, str(path.relative_to(ROOT)))
    for word in library_names():
        taken.setdefault(word, "the C library")
    for word in KEYWORDS:
        taken.setdefault(word, "a C keyword")
    return taken


def table_problems(names: dict[str, str], defined: dict[str, Path]) -> list[str]:
    problems = []
    seen: dict[str, str] = {}
    for address, name in names.items():
        if not re.fullmatch(r"[0-9A-F]{8}", address):
            problems.append(f"{address}: an address is eight upper-case hex digits")
            continue
        if address not in defined:
            problems.append(f"{address} ({name}): no source under src/game or src/engine marks a function there")
        if not NAME_RE.fullmatch(name) or name.startswith("fn_"):
            problems.append(f"{address}: {name!r} is not lower_snake_case of two or more words")
        if name in seen:
            problems.append(f"{address} and {seen[name]} are both named {name}")
        seen[name] = address
    return problems


def decomp_symbols_txt() -> Path:
    """The submodule decomp's symbols.txt in address names, even when the decomp carries the
    port's names (the public release): decomp_names.addressed."""
    from decomp_names import addressed  # imported here: decomp_names imports this module
    return addressed(ROOT / "extern/skiesrebuilt-direct") / "config/GEAE8P/symbols.txt"


class RetailData:
    """Where the decomp's symbols.txt puts retail data: a label is a data symbol of its
    own, or a piece inside one (lbl_80314E50 in the sound manager's lbl_80314B80)."""

    def __init__(self, symbols_txt: Path | None = None):
        if symbols_txt is None:
            symbols_txt = decomp_symbols_txt()
        self.own: set[str] = set()
        spans = []
        if symbols_txt.exists():
            for line in symbols_txt.read_text(encoding="utf-8").splitlines():
                match = re.match(r"^(\S+) = (\.\w+):0x([0-9A-Fa-f]+);.*?type:(\w+)(?:.*?size:0x([0-9A-Fa-f]+))?",
                                 line)
                if not match or match[4] == "function" or match[2] == ".text":
                    continue
                address = int(match[3], 16)
                if match[1] == f"lbl_{address:08X}":
                    self.own.add(f"{address:08X}")
                if match[5]:
                    spans.append((address, address + int(match[5], 16)))
        spans.sort()
        self.starts = [start for start, _ in spans]
        self.spans = spans

    def known(self, address: str) -> bool:
        if address in self.own:
            return True
        value = int(address, 16)
        index = bisect.bisect_right(self.starts, value) - 1
        return index >= 0 and self.spans[index][0] < value < self.spans[index][1]


def data_problems(data: dict[str, dict], names: dict[str, str], retail: RetailData) -> list[str]:
    problems = []
    seen = {name: f"function {address}" for address, name in names.items()}
    for address, entry in data.items():
        name = entry.get("name", "")
        if not re.fullmatch(r"[0-9A-F]{8}", address):
            problems.append(f"data {address}: an address is eight upper-case hex digits")
            continue
        if not retail.known(address):
            problems.append(f"data {address} ({name}): symbols.txt has no data there")
        if not NAME_RE.fullmatch(name) or name.startswith(("fn_", "lbl_")):
            problems.append(f"data {address}: {name!r} is not lower_snake_case of two or more words")
        for field in ("what", "evidence"):
            if not str(entry.get(field, "")).strip():
                problems.append(f"data {address} ({name}): no `{field}`; nothing is named on a guess")
        extra = set(entry) - set(DATA_FIELDS)
        if extra:
            problems.append(f"data {address} ({name}): unknown field(s) {', '.join(sorted(extra))}")
        if name in seen:
            problems.append(f"data {address} and {seen[name]} are both named {name}")
        seen[name] = f"data {address}"
    return problems


def kept_labels() -> dict[str, Path]:
    """{address: source} of the labels a source that keeps the decomp's names uses."""
    found: dict[str, Path] = {}
    for path in sorted((ROOT / "src").rglob("*")):
        if not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if path in GENERATED or any(path.is_relative_to(root) for root in KEEP_LABELS) or GENERATED_RE.search(text):
            for address in LABEL_RE.findall(text):
                found.setdefault(address, path)
    return found


def _rename(text: str, pattern: re.Pattern, table: dict[str, str]) -> tuple[str, int]:
    count = 0

    def replace(match):
        nonlocal count
        name = table.get(match.group(1))
        if name is None:
            return match.group(0)
        count += 1
        return name
    return pattern.sub(replace, text), count


def apply() -> int:
    names = load()
    data = load_data()
    defined = markers()
    problems = table_problems(names, defined) + data_problems(data, names, RetailData())
    data_names = {address: entry["name"] for address, entry in data.items()}
    for address, path in sorted(kept_labels().items()):
        if address in data_names:
            problems.append(f"data {address}: {path.relative_to(ROOT)} keeps the decomp's names and uses "
                            f"lbl_{address}; it cannot be named")
    files = tree_files()
    texts = {path: path.read_text(encoding="utf-8", errors="replace") for path in files}
    pending = {address for text in texts.values() for address in TOKEN_RE.findall(text) if address in names}
    pending_data = {address for text in texts.values() for address in LABEL_RE.findall(text)
                    if address in data_names}
    # A name already applied appears in the tree as itself; only names about to be
    # introduced are checked against what is there.
    applied = ({names[address] for address in names if address not in pending}
               | {data_names[address] for address in data_names if address not in pending_data})
    taken = taken_identifiers(applied)
    for address in sorted(pending):
        if names[address] in taken:
            problems.append(f"{address}: {names[address]} is already an identifier ({taken[names[address]]})")
    for address in sorted(pending_data):
        if data_names[address] in taken:
            problems.append(f"data {address}: {data_names[address]} is already an identifier "
                            f"({taken[data_names[address]]})")
    if problems:
        print("\n".join(problems[:60]), file=sys.stderr)
        print(f"names: {len(problems)} problem(s); nothing changed", file=sys.stderr)
        return 1
    changed = renamed = renamed_data = 0
    for path, text in texts.items():
        new, count = _rename(text, TOKEN_RE, names)
        new, count_data = _rename(new, LABEL_RE, data_names)
        if count or count_data:
            path.write_text(new, encoding="utf-8")
            changed += 1
            renamed += count
            renamed_data += count_data
    save(names, data)
    print(f"names: {len(pending)} function(s) ({renamed} uses) and {len(pending_data)} global(s) "
          f"({renamed_data} uses) renamed in {changed} file(s); {len(names)} of {len(defined)} functions "
          f"and {len(data)} globals have a name")
    return 0


def source_identifiers() -> set[str]:
    words: set[str] = set()
    for path in sorted((ROOT / "src").rglob("*")):
        if path.is_file() and path.suffix in SOURCE_SUFFIXES:
            words |= set(IDENTIFIER_RE.findall(path.read_text(encoding="utf-8", errors="replace")))
    return words


def check(reserved: Path | None) -> int:
    names = load()
    data = load_data()
    defined = markers()
    problems = table_problems(names, defined) + data_problems(data, names, RetailData())
    if TABLE.exists() and TABLE.read_text(encoding="utf-8") != render(names, data):
        problems.append("config/names.json is not in the order and form `apply` writes")
    data_names = {address: entry["name"] for address, entry in data.items()}
    for address, path in sorted(kept_labels().items()):
        if address in data_names:
            problems.append(f"data {address}: {path.relative_to(ROOT)} keeps the decomp's names and uses "
                            f"lbl_{address}; it cannot be named")
    for path in tree_files():
        text = path.read_text(encoding="utf-8", errors="replace")
        left = sorted({f"fn_{address} ({names[address]})" for address in TOKEN_RE.findall(text)
                       if address in names}
                      | {f"lbl_{address} ({data_names[address]})" for address in LABEL_RE.findall(text)
                         if address in data_names})
        if left:
            problems.append(f"{path.relative_to(ROOT)}: still says {left[0]}"
                            + (f" and {len(left) - 1} more" if len(left) > 1 else "") + "; run names.py apply")
    for address, name in names.items():
        source = defined.get(address)
        if source is not None and not re.search(r"\b" + re.escape(name) + r"\s*\(",
                                                source.read_text(encoding="utf-8", errors="replace")):
            problems.append(f"{address}: {source.relative_to(ROOT)} does not define {name}")
    if data:
        used = source_identifiers()
        for address, name in sorted(data_names.items()):
            if name not in used and f"lbl_{address}" not in used:
                problems.append(f"data {address}: no source under src/ uses {name}")
    if reserved is not None:
        words = set(reserved.read_text(encoding="utf-8", errors="replace").split())
        words |= {word[1:] for word in words if word.startswith("_")}
        for address, name in list(names.items()) + list(data_names.items()):
            if name in words:
                problems.append(f"{address}: {name} is a symbol in {reserved}")
    if problems:
        print("\n".join(problems[:60]), file=sys.stderr)
        print(f"names: {len(problems)} problem(s)", file=sys.stderr)
        return 1
    print(f"names: up to date; {len(names)} of {len(defined)} functions and {len(data)} globals have a name")
    return 0


def find(what: str) -> int:
    names = load()
    data = load_data()
    defined = markers()
    key = what.upper()
    if key.startswith("LBL_"):
        kinds, key = ("data",), key[4:]
    elif key.startswith("FN_"):
        kinds, key = ("function",), key[3:]
    else:
        kinds, key = ("function", "data"), key.removeprefix("0X")
    if not re.fullmatch(r"[0-9A-F]{8}", key):
        key = next((a for a, name in names.items() if name == what), None)
        kinds = ("function",)
        if key is None:
            key = next((a for a, entry in data.items() if entry["name"] == what), None)
            kinds = ("data",)
        if key is None:
            print(f"names: nothing is called {what}", file=sys.stderr)
            return 1
    found = False
    if "function" in kinds and (key in names or key in defined or kinds == ("function",)):
        source = defined.get(key)
        line = 0
        if source is not None:
            for line, text in enumerate(source.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                if text.startswith(f"/* --- 0x{key}"):
                    break
        where = f"{source.relative_to(ROOT)}:{line}" if source is not None else "not in src/game or src/engine"
        print(f"0x{key}  {names.get(key, 'fn_' + key)}  {where}")
        found = True
    if "data" in kinds and (key in data or not found):
        entry = data.get(key)
        if entry is None:
            print(f"0x{key}  lbl_{key}  (no name yet)")
        else:
            print(f"0x{key}  {entry['name']}  {entry['what']}\n            evidence: {entry['evidence']}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("apply")
    checker = sub.add_parser("check")
    checker.add_argument("--reserved", type=Path,
                         help="a file of symbol names (nm output of the host's libraries) no name may take")
    finder = sub.add_parser("find")
    finder.add_argument("what", help="fn_<address>, lbl_<address>, 0x<address> or a name")
    args = parser.parse_args()
    if args.command == "apply":
        return apply()
    if args.command == "check":
        return check(args.reserved)
    return find(args.what)


if __name__ == "__main__":
    sys.exit(main())
