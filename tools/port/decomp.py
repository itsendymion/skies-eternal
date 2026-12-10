"""Readers for the decomp checkout shared by the port tools (and tools/inventory).

Symbols, splits and units come from the decomp's DTK configuration; the link-order
regions from its tools/scoped_inventory.py, or, where the decomp has no tools (the public
decomp is the source alone, decision 0038), from config/decomp_regions.json, the copy
`decomp.py regions --write` keeps and tools/checks.sh checks. It adds what the build needs
on top (unit regions and the decomp's own per-unit compiler flags).
"""

from __future__ import annotations

import argparse
import ast
import bisect
import json
import re
import sys
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
REGIONS_COPY = REPO_ROOT / "config/decomp_regions.json"

import names  # noqa: E402  (the table of names, decision 0035: a global's name is its lbl_<address>)

GAME_ROLES = {"game", "engine"}

SYMBOL_RE = re.compile(
    r"^(?P<name>\S+) = (?P<section>\.\w+):0x(?P<address>[0-9A-Fa-f]+);"
    r"\s*// type:(?P<type>\w+)(?: size:0x(?P<size>[0-9A-Fa-f]+))?"
)
SPLIT_UNIT_RE = re.compile(r"^(?P<path>\S+\.(?:c|cpp|s)):\s*$")
SPLIT_RANGE_RE = re.compile(
    r"^\s+(?P<section>\.\w+)\s+start:0x(?P<start>[0-9A-Fa-f]+)\s+end:0x(?P<end>[0-9A-Fa-f]+)"
)

@dataclass(frozen=True)
class Region:
    key: str
    role: str
    start: int
    end: int

    def contains(self, address: int) -> bool:
        return self.start <= address < self.end


@dataclass
class Symbol:
    name: str
    section: str
    address: int
    kind: str
    size: int


@dataclass
class Unit:
    path: str  # decomp-relative source path
    ranges: list[tuple[str, int, int]] = field(default_factory=list)
    region: str = "unknown"
    role: str = "unknown"
    compiled: bool = False
    error: str = ""
    defined: set[str] = field(default_factory=set)
    undefined: set[str] = field(default_factory=set)
    warnings: Counter = field(default_factory=Counter)
    text_hazards: Counter = field(default_factory=Counter)

    @property
    def text_start(self) -> int | None:
        starts = [start for section, start, _ in self.ranges if section in (".text", ".init")]
        return min(starts) if starts else None



def load_regions(decomp: Path) -> list[Region]:
    """The decomp's link-order regions: REGIONS in its tools/scoped_inventory.py, read without
    executing it, or the port's copy when the decomp has no tools."""
    source = decomp / "tools/scoped_inventory.py"
    if not source.exists():
        return [Region(r["key"], r["role"], int(r["start"], 16), int(r["end"], 16))
                for r in json.loads(REGIONS_COPY.read_text(encoding="utf-8"))["regions"]]
    tree = ast.parse(source.read_text(encoding="utf-8"))
    for node in tree.body:
        target = node.target if isinstance(node, ast.AnnAssign) else (
            node.targets[0] if isinstance(node, ast.Assign) else None)
        if isinstance(target, ast.Name) and target.id == "REGIONS":
            regions = []
            for call in node.value.elts:
                key, role, start, end = (ast.literal_eval(arg) for arg in call.args[:4])
                regions.append(Region(key, role, start, end))
            return regions
    raise SystemExit("REGIONS not found in tools/scoped_inventory.py")


def load_symbols(decomp: Path) -> dict[str, Symbol]:
    symbols = {}
    for line in (decomp / "config/GEAE8P/symbols.txt").read_text(encoding="utf-8").splitlines():
        match = SYMBOL_RE.match(line)
        if match:
            symbols[match["name"]] = Symbol(
                match["name"], match["section"], int(match["address"], 16),
                match["type"], int(match["size"] or "0", 16))
    return symbols


def load_units(decomp: Path) -> dict[str, Unit]:
    units: dict[str, Unit] = {}
    current: Unit | None = None
    for line in (decomp / "config/GEAE8P/splits.txt").read_text(encoding="utf-8").splitlines():
        if match := SPLIT_UNIT_RE.match(line):
            current = units.setdefault(match["path"], Unit(match["path"]))
        elif current and (match := SPLIT_RANGE_RE.match(line)):
            current.ranges.append((match["section"], int(match["start"], 16), int(match["end"], 16)))
    # Audited non-matching port sources replace their (asm-only) retail units.
    for path in sorted((decomp / "port/nonmatching").glob("fn_*.c")):
        rel = path.relative_to(decomp).as_posix()
        address = int(path.stem[3:], 16)
        units[rel] = Unit(rel, [(".text", address, address + 4)])
    return {path: unit for path, unit in units.items() if (decomp / path).exists()}


def load_curated(path: Path) -> dict[str, dict]:
    if not path.exists():
        return {}
    return {key: value for key, value in json.loads(path.read_text(encoding="utf-8")).items()
            if not key.startswith("_")}


DEFAULT_DECOMP = REPO_ROOT / "extern/skiesrebuilt-direct"

__all__ = [
    "DEFAULT_DECOMP", "GAME_ROLES", "InnerLabels", "REPO_ROOT", "Region", "Symbol", "Unit", "load_cflag_overrides",
    "load_curated", "load_regions", "load_symbols", "load_units", "unit_region",
]


def unit_region(unit: Unit, regions: list[Region]) -> Region | None:
    """The link-order region of a unit's first text address (or first address of any section)."""
    start = unit.text_start
    if start is None and unit.ranges:
        start = min(begin for _, begin, _ in unit.ranges)
    if start is None:
        return None
    return next((region for region in regions if region.contains(start)), None)


def load_cflag_overrides(decomp: Path) -> dict[str, dict]:
    """The decomp's per-unit MWCC flags with a host meaning: include paths, defines, char signedness
    and floating-point contraction.

    Returns {path: {"include": [...], "define": [...], "char": "signed"|"unsigned"|None,
    "default_includes": bool, "fp_contract": bool}}.
    """
    path = decomp / "config/GEAE8P/cflag_overrides.json"
    if not path.exists():
        return {}
    result = {}
    for unit, flags in json.loads(path.read_text(encoding="utf-8")).items():
        if isinstance(flags, list):
            sequence, inherit = flags, True
        else:
            sequence = flags.get("before_defaults", []) + flags.get("after_defaults", [])
            inherit = flags.get("inherit_default_include_paths", True)
        includes, defines, char, contract = [], [], None, False
        for flag, value in zip(sequence, sequence[1:] + [""]):
            if flag == "-i":
                includes.append(value)
            elif flag.startswith("-D") and len(flag) > 2:
                defines.append(flag[2:])
            elif flag == "-char":
                char = value
            elif flag == "-fp_contract":
                contract = value == "on"
        if includes or defines or char or contract or not inherit:
            result[unit] = {"include": includes, "define": defines, "char": char, "default_includes": inherit,
                            "fp_contract": contract}
    return result


ZEROED_SECTIONS = (".bss", ".sbss")
INNER_LABEL_RE = re.compile(r"^lbl_([0-9A-F]{8})$")


class InnerLabels:
    """Labels the decomp gives to pieces of a larger zero-initialized retail object.

    A retail translation unit's private .bss is one symbols.txt object (the sound
    manager's state is lbl_80314B80 and its neighbours), but the decomp's files name
    the pieces they use by address (lbl_80314E50, the reverb settings inside it). A
    piece the port has named (config/names.json) is found by its name too.
    """

    def __init__(self, symbols: dict):
        self.symbols = symbols
        self.zeroed = sorted((symbol for symbol in symbols.values()
                              if symbol.kind != "function" and symbol.section in ZEROED_SECTIONS),
                             key=lambda symbol: symbol.address)
        self.zeroed_starts = [symbol.address for symbol in self.zeroed]
        self.starts = sorted(symbol.address for symbol in symbols.values())

    def address(self, name: str) -> int | None:
        match = INNER_LABEL_RE.match(names.label(name))
        return int(match[1], 16) if match else None

    def container(self, name: str):
        """The zero-initialized symbols.txt object `name` lies inside, if it is such a label."""
        address = self.address(name)
        if address is None or names.label(name) in self.symbols:
            return None
        index = bisect.bisect_right(self.zeroed_starts, address) - 1
        if index >= 0:
            symbol = self.zeroed[index]
            if symbol.address < address < symbol.address + symbol.size:
                return symbol
        return None

    def extent(self, name: str, others: set[str]) -> int:
        """Retail bytes from `name` to the next label (symbols.txt or another of `others`)."""
        address = self.address(name)
        container = self.container(name)
        end = container.address + container.size
        index = bisect.bisect_right(self.starts, address)
        if index < len(self.starts):
            end = min(end, self.starts[index])
        for other in others:
            other_address = self.address(other)
            if other_address is not None and address < other_address < end:
                end = other_address
        return end - address


def regions_copy(decomp: Path) -> str:
    regions = [{"key": r.key, "role": r.role, "start": f"0x{r.start:08X}", "end": f"0x{r.end:08X}"}
               for r in load_regions(decomp)]
    about = ("The decomp's link-order regions (REGIONS in its tools/scoped_inventory.py), for a decomp "
             "without its tools. Generated: python3 tools/port/decomp.py regions --write.")
    rows = ",\n".join("    " + json.dumps(r) for r in regions)
    return f'{{\n  "about": {json.dumps(about)},\n  "regions": [\n{rows}\n  ]\n}}\n'


def main() -> int:
    parser = argparse.ArgumentParser(description="Keep config/decomp_regions.json in step with the decomp.")
    parser.add_argument("command", choices=["regions"])
    parser.add_argument("--write", action="store_true", help="rewrite the copy instead of checking it")
    parser.add_argument("--decomp", type=Path, default=REPO_ROOT / "extern/skiesrebuilt-direct")
    args = parser.parse_args()
    if not (args.decomp / "tools/scoped_inventory.py").exists():
        print("decomp regions: the decomp has no tools/scoped_inventory.py; nothing to compare")
        return 0
    text = regions_copy(args.decomp)
    if args.write:
        REGIONS_COPY.write_text(text, encoding="utf-8")
        return 0
    if not REGIONS_COPY.exists() or REGIONS_COPY.read_text(encoding="utf-8") != text:
        print(f"{REGIONS_COPY.relative_to(REPO_ROOT)} is out of date; run `python3 tools/port/decomp.py regions --write`")
        return 1
    print("decomp regions: current")
    return 0


if __name__ == "__main__":
    sys.exit(main())
