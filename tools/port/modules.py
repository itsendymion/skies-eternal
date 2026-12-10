#!/usr/bin/env python3
"""Generate or check config/modules.json: the module and original source file of every game function.

Decision 0021 restructures the one-function decomp units into modules. This tool
proposes where each function goes, from evidence that needs no disc:

- **Link order.** The retail image keeps the original link order, so each of the
  game's own source files is one contiguous run of addresses, and each subsystem a
  contiguous run of files.
- **Shared constants.** The compiler pooled a source file's float and double constants
  in .sdata2, once per file. Two functions naming the same constant label were in the
  same file, and so was everything between them. These are the `constants` files below:
  runs that must be one file. A function that names no shared constant is a file of its
  own until other evidence joins it to a neighbour (`single`).
- **Curated ranges.** config/module_ranges.json assigns address ranges to modules, each
  with the evidence it rests on. A range boundary that falls inside a constants file is
  an error: the file cannot belong to two modules.

`generate` writes config/modules.json; `check` fails when it is stale. `summary` prints
the modules with their function and file counts. `evidence` prints each file of an
address range with the areas docs/functions/README.md records for its functions, which
is how a range is curated.

    python3 tools/port/modules.py generate
    python3 tools/port/modules.py evidence 0x80098000 0x80120000
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

from decomp_names import addressed
from decomp import DEFAULT_DECOMP, REPO_ROOT, load_regions

SOURCE_ROOTS = (REPO_ROOT / "src/game", REPO_ROOT / "src/engine", REPO_ROOT / "src/musyx")
RANGES_PATH = REPO_ROOT / "config/module_ranges.json"
MODULES_PATH = REPO_ROOT / "config/modules.json"
FUNCTION_DOCS = REPO_ROOT / "docs/functions/README.md"

FN_RE = re.compile(r"fn_([0-9A-F]{8})\.c$")
LABEL_RE = re.compile(r"\blbl_[0-9A-F]{8}\b")
SYMBOL_RE = re.compile(r"^(\S+) = \.(\w+):0x([0-9A-Fa-f]+);(.*)$")
# A constant shared across more functions than any one source file holds is not a
# file-local pooled constant (the decomp names two such labels).
MAX_FILE_FUNCTIONS = 200


# A consolidated source holds many functions; each starts with this line, which keeps
# its retail address findable once the function has a name: `/* --- 0x80005600: ... --- */`.
MARKER_RE = re.compile(r"^/\* --- 0x([0-9A-F]{8})\b", re.MULTILINE)


def function_sources() -> dict[int, Path]:
    """{address: source} of every game function: a `fn_<address>.c` of its own, or a
    consolidated source that marks where each of its functions starts."""
    result: dict[int, Path] = {}
    for root in SOURCE_ROOTS:
        for path in sorted(root.rglob("*.c")):
            if "vendor" in path.parts:
                continue
            match = FN_RE.search(path.name)
            if match is not None:
                addresses = [int(match.group(1), 16)]
            else:
                addresses = [int(found, 16) for found in MARKER_RE.findall(path.read_text(encoding="utf-8", errors="replace"))]
            for address in addresses:
                if address in result:
                    raise SystemExit(f"error: {address:08X} is in both {result[address].relative_to(REPO_ROOT)} "
                                     f"and {path.relative_to(REPO_ROOT)}")
                result[address] = path
    return result


def built_units(decomp: Path) -> dict[int, dict]:
    """{address: {"unit": decomp source or None, "region": region}} for every game function
    under src/game, src/engine and src/musyx."""
    regions = load_regions(decomp)
    result = {}
    for address in function_sources():
        name = f"fn_{address:08X}.c"
        unit = next((candidate for candidate in (f"src/matching/{name}", f"port/nonmatching/{name}")
                     if (decomp / candidate).exists()), None)
        region = next((region.key for region in regions if region.contains(address)), "unknown")
        result[address] = {"unit": unit, "region": region}
    return result


def pooled_constants(decomp: Path) -> dict[str, int]:
    """{label: address} of the float and double constants in .sdata2."""
    result = {}
    for line in (decomp / "config/GEAE8P/symbols.txt").read_text(encoding="utf-8").splitlines():
        match = SYMBOL_RE.match(line)
        if match and match.group(2) == "sdata2" and re.search(r"data:(float|double)", match.group(4)):
            result[match.group(1)] = int(match.group(3), 16)
    return result


def constant_files(decomp: Path, units: dict[int, dict]) -> list[tuple[int, int]]:
    """Index ranges (first, last) into the address-ordered units: runs bound by shared constants."""
    constants = pooled_constants(decomp)
    order = sorted(units)
    users: dict[str, list[int]] = defaultdict(list)
    for index, address in enumerate(order):
        if units[address]["unit"] is None:  # written for the port; no decomp source
            continue
        text = (decomp / units[address]["unit"]).read_text(encoding="utf-8", errors="replace")
        for label in set(LABEL_RE.findall(text)):
            if label in constants:
                users[label].append(index)
    spans = sorted((min(found), max(found)) for found in users.values()
                   if len(found) > 1 and max(found) - min(found) < MAX_FILE_FUNCTIONS
                   and units[order[min(found)]]["region"] == units[order[max(found)]]["region"])
    merged: list[list[int]] = []
    for first, last in spans:
        if merged and first <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], last)
        else:
            merged.append([first, last])
    return [(first, last) for first, last in merged]


def load_ranges() -> list[dict]:
    data = json.loads(RANGES_PATH.read_text(encoding="utf-8"))
    ranges = sorted(data["ranges"], key=lambda entry: int(entry["from"], 16))
    for entry in ranges:
        if not entry.get("evidence"):
            raise SystemExit(f"error: the range from {entry['from']} in {RANGES_PATH.name} cites no evidence")
    return ranges


def module_of(address: int, ranges: list[dict]) -> dict:
    found = None
    for entry in ranges:
        if int(entry["from"], 16) <= address:
            found = entry
        else:
            break
    if found is None:
        raise SystemExit(f"error: no range in {RANGES_PATH.name} covers {address:08X}")
    return found


def build(decomp: Path) -> dict:
    units = built_units(decomp)
    order = sorted(units)
    ranges = load_ranges()
    bound = constant_files(decomp, units)
    files = []
    cursor = 0
    for first, last in bound + [(len(order), len(order))]:
        files += [(index, index, "single") for index in range(cursor, first)]
        if first < len(order):
            files.append((first, last, "constants"))
        cursor = last + 1
    result = []
    errors = []
    for first, last, evidence in files:
        modules = {module_of(order[index], ranges)["module"] for index in range(first, last + 1)}
        if len(modules) > 1:
            errors.append(f"the file {order[first]:08X}-{order[last]:08X} is bound by shared constants but "
                          f"its functions fall in {sorted(modules)}")
            continue
        result.append({
            "module": modules.pop(),
            "evidence": evidence,
            "functions": [f"fn_{order[index]:08X}" for index in range(first, last + 1)],
        })
    if errors:
        raise SystemExit("error: " + "\nerror: ".join(errors))
    return {
        "_comment": "Generated by tools/port/modules.py from the decomp, the sources under src/ and "
                    "config/module_ranges.json. Do not edit; curate module_ranges.json.",
        "files": result,
    }


def render(data: dict) -> str:
    lines = ["{", f' "_comment": {json.dumps(data["_comment"])},', ' "files": [']
    rows = [f'  {{"module": {json.dumps(entry["module"])}, "evidence": {json.dumps(entry["evidence"])}, '
            f'"functions": {json.dumps(entry["functions"])}}}' for entry in data["files"]]
    lines.append(",\n".join(rows))
    lines += [" ]", "}"]
    return "\n".join(lines) + "\n"


def documented_areas() -> dict[int, str]:
    areas = {}
    for line in FUNCTION_DOCS.read_text(encoding="utf-8").splitlines():
        match = re.match(r"\| `fn_([0-9A-F]{8})[^|]*\| ([^|]+) \|", line)
        if match:
            areas[int(match.group(1), 16)] = match.group(2).strip()
    return areas


def summary(data: dict) -> None:
    functions: Counter = Counter()
    files: Counter = Counter()
    bound: Counter = Counter()
    for entry in data["files"]:
        functions[entry["module"]] += len(entry["functions"])
        files[entry["module"]] += 1
        if entry["evidence"] == "constants":
            bound[entry["module"]] += len(entry["functions"])
    print(f"{'module':<22}{'functions':>10}{'files':>8}{'in constants files':>20}")
    for module in sorted(functions):
        print(f"{module:<22}{functions[module]:>10}{files[module]:>8}{bound[module]:>20}")
    print(f"{'total':<22}{sum(functions.values()):>10}{sum(files.values()):>8}{sum(bound.values()):>20}")


def evidence(data: dict, low: int, high: int) -> None:
    areas = documented_areas()
    for entry in data["files"]:
        addresses = [int(name[3:], 16) for name in entry["functions"]]
        if addresses[-1] < low or addresses[0] >= high:
            continue
        found = Counter(areas[address] for address in addresses if address in areas)
        if entry["evidence"] == "single" and not found:
            continue
        noted = ", ".join(f"{area} {count}" for area, count in found.most_common())
        print(f"{addresses[0]:08X}-{addresses[-1]:08X} {len(addresses):>4} {entry['evidence']:<10}"
              f"{entry['module']:<18}{noted}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", choices=("generate", "check", "summary", "evidence"))
    parser.add_argument("range", nargs="*", help="evidence: the first and one-past-last address")
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    args = parser.parse_args()
    data = build(addressed(args.decomp))
    text = render(data)
    if args.command == "generate":
        MODULES_PATH.write_text(text, encoding="utf-8")
        print(f"modules: wrote {MODULES_PATH.relative_to(REPO_ROOT)}")
        summary(data)
    elif args.command == "check":
        if not MODULES_PATH.exists() or MODULES_PATH.read_text(encoding="utf-8") != text:
            print("modules: config/modules.json is stale; run tools/port/modules.py generate", file=sys.stderr)
            return 1
        misplaced = []
        sources = function_sources()
        for entry in data["files"]:
            for name in entry["functions"]:
                if sources[int(name[3:], 16)].parent != REPO_ROOT / "src" / entry["module"]:
                    misplaced.append(f"{name} belongs in src/{entry['module']}")
        if misplaced:
            print("modules: " + "\nmodules: ".join(misplaced[:20]), file=sys.stderr)
            print(f"modules: {len(misplaced)} source(s) are not in their module's folder", file=sys.stderr)
            return 1
        print(f"modules: up to date; {sum(len(entry['functions']) for entry in data['files'])} functions in "
              f"{len(data['files'])} files")
    elif args.command == "summary":
        summary(data)
    else:
        low = int(args.range[0], 16) if args.range else 0
        high = int(args.range[1], 16) if len(args.range) > 1 else 1 << 32
        evidence(data, low, high)
    return 0


if __name__ == "__main__":
    sys.exit(main())
