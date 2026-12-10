#!/usr/bin/env python3
"""Generate the definitions that let the game link: data placeholders and trap stubs.

After the game sources and the port's own runtime are compiled, this lists
every symbol they reference that nothing defines: not the objects themselves, not
aurora's libraries, and not the host C library. The runtime is host code that also
calls SDL and the platform's own libraries, so of its references only the game's
(`symbols.txt` names) count. Each one gets a definition in a
generated C file:

- retail data (a `symbols.txt` object or a label outside `.text`) becomes an alias
  into the retail image, or its own host definition when config/retail_data.json
  gives it a host layout; the retail data loader (decision 0005) fills both from the
  disc at startup;
- a name outside `symbols.txt` that the decomp declares as data becomes zeroed
  storage;
- everything else becomes a function that calls `skies_trap` with its own name, so
  the game stops with a clear message the first time it reaches code the port does
  not have yet.

It also writes the loader's tables (src/formats/retail_data.h): the image's swap
program, the symbols defined on their own with their ops, and every retail function
the link defines, so retail pointers can be turned into host ones.

The trap list is the measure of how far the port is from running the game without
stubs. A report (`BOOT.md`) records it; the `boot_report` target copies it to
docs/inventory/BOOT.md.
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

import names
from decomp_names import addressed
from decomp import DEFAULT_DECOMP, REPO_ROOT, InnerLabels, load_symbols, load_units

CALLS = REPO_ROOT / "docs/inventory/platform_calls.json"
RETAIL_DATA = REPO_ROOT / "config/retail_data.json"
INITIALIZED = (".data", ".rodata", ".sdata", ".sdata2", ".ctors", ".dtors")
IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")

# Standard C library functions the host provides. Game units call a few of these by
# name (strlen, sqrtf, ...); compilers also emit calls to memcpy and memset, and
# Apple's clang turns zeroing memsets into bzero.
HOST_C = set("""
abort abs atexit atof atoi atol bsearch calloc div exit free getenv labs ldiv malloc qsort rand
realloc srand strtod strtol strtoul
memchr memcmp memcpy memmove memset strcat strchr strcmp strcoll strcpy strcspn strerror strlen
strncat strncmp strncpy strpbrk strrchr strspn strstr strtok strxfrm
clearerr fclose feof ferror fflush fgetc fgetpos fgets fopen fprintf fputc fputs fread freopen
fscanf fseek fsetpos ftell fwrite getc getchar gets perror printf putc putchar puts remove rename
rewind scanf setbuf setvbuf snprintf sprintf sscanf tmpfile tmpnam ungetc vfprintf vprintf
vsnprintf vsprintf
isalnum isalpha iscntrl isdigit isgraph islower isprint ispunct isspace isupper isxdigit tolower
toupper
acos acosf asin asinf atan atan2 atan2f atanf ceil ceilf cos cosf cosh coshf exp expf fabs fabsf
floor floorf fmod fmodf frexp frexpf ldexp ldexpf log log10 log10f logf modf modff pow powf sin
sinf sinh sinhf sqrt sqrtf tan tanf tanh tanhf
fmaf lrintf
stdin stdout stderr
bzero
""".split())

NM_LINE = re.compile(r"^(?P<name>\S+) (?P<type>[A-Za-z?]) ?")


def nm_symbols(nm: str, files: list[str], strip_underscore: bool) -> tuple[set[str], set[str]]:
    """(defined, undefined) external symbol names across `files`."""
    defined: set[str] = set()
    if not files:
        return defined, set()
    undefined: set[str] = set()
    # Batch to stay under command-line limits (Windows allows about 32k characters).
    batch: list[str] = []
    batches = []
    length = 0
    for path in files:
        if batch and length + len(path) > 24000:
            batches.append(batch)
            batch, length = [], 0
        batch.append(path)
        length += len(path) + 1
    if batch:
        batches.append(batch)
    for chunk in batches:
        result = subprocess.run([nm, "-g", "-P", *chunk], capture_output=True, text=True)
        if result.returncode != 0:
            raise SystemExit(f"{nm} failed:\n{result.stderr[:4000]}")
        for line in result.stdout.splitlines():
            match = NM_LINE.match(line)
            if not match or line.endswith(":"):
                continue
            name, kind = match["name"], match["type"]
            if strip_underscore and name.startswith("_"):
                name = name[1:]
            if kind == "U":
                undefined.add(name)
            elif kind not in "wv":  # w and v are weak references, which may stay undefined
                defined.add(name)
    return defined, undefined - defined


def placeholder_size(size: int) -> int:
    """Host storage for a retail object of `size` bytes.

    Host types can be larger than the GameCube's: pointers double, and so can the
    padding before them, but no field more than doubles. Twice the retail size,
    rounded up to 16, holds any host layout of the same declaration.
    """
    return max(16, (2 * size + 15) // 16 * 16)


def declared_objects(decomp: Path, names: set[str]) -> dict[str, int]:
    """Names outside symbols.txt that the decomp declares as objects, with a size bound.

    MusyX refers to some retail tables by name (dspScale2IndexTab) rather than by
    address, so symbols.txt has no entry for them. Their `extern` declaration says
    they are data; an array's element count times 8 bounds its host size.
    """
    if not names:
        return {}
    pattern = re.compile(r"\bextern\b[^;(){}]*?\b(" + "|".join(sorted(map(re.escape, names))) +
                         r")\s*((?:\[\s*\w*\s*\])*)\s*;")
    found: dict[str, int] = {}
    for root in ("include", "src", "port", "third_party"):
        for path in sorted((decomp / root).rglob("*")):
            if path.suffix not in (".c", ".h", ".inc") or not path.is_file():
                continue
            for match in pattern.finditer(path.read_text(encoding="utf-8", errors="replace")):
                count = 1
                for dim in re.findall(r"\[\s*(\w*)\s*\]", match[2]):
                    count *= int(dim, 0) if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", dim) else 1
                found[match[1]] = max(found.get(match[1], 0), placeholder_size(4 * count))
    return found


def classify(missing: set[str], symbols: dict, decomp: Path) -> tuple[dict[str, int], list[str], list[str]]:
    data: dict[str, int] = {}
    traps: list[str] = []
    host: list[str] = []
    unknown = {name for name in missing if name not in symbols and not name.startswith(("fn_", "lbl_", "_"))
               and name not in HOST_C}
    objects = declared_objects(decomp, unknown)
    inner = InnerLabels(symbols)
    pieces = {name for name in missing if inner.container(name) is not None}
    for name in sorted(missing):
        symbol = symbols.get(name)
        if name in HOST_C or name.startswith("_"):
            # Host C library and compiler/runtime support (__stack_chk_fail, __asan_*, ...).
            host.append(name)
        elif symbol is not None and symbol.kind != "function" and symbol.section != ".text":
            data[name] = placeholder_size(symbol.size)
        elif name in objects:
            data[name] = objects[name]
        elif name in pieces:
            # A piece of a zero-initialized retail object that the decomp names by
            # address (the shared-state transform): zeroed storage of its own.
            data[name] = placeholder_size(inner.extent(name, pieces))
        else:
            traps.append(name)
    return data, traps, host


class Layout:
    """What linkgen emits for retail data, from config/retail_data.json and the link."""

    def __init__(self, retail_data: dict, symbols: dict, data: dict[str, int], defined: set[str],
                 traps: list[str]):
        image = retail_data["image"]
        self.sha1 = retail_data["dol_sha1"]
        self.start = int(image["start"], 16)
        self.end = int(image["end"], 16)
        self.swaps = image["swaps"]
        expanded = retail_data["symbols"]

        # Missing data: an alias into the image, a definition of its own, or (outside
        # symbols.txt) zeroed storage.
        self.aliases: dict[str, int] = {}
        self.own: dict[str, dict] = {}
        self.placeholders: dict[str, int] = {}
        inner = InnerLabels(symbols)
        for name, size in data.items():
            symbol = symbols.get(name)
            container = inner.container(name) if symbol is None else None
            if name in expanded:
                self.own[name] = expanded[name]
            elif symbol is not None and self.start <= symbol.address < self.end:
                self.aliases[name] = symbol.address - self.start
            elif container is not None and container.name not in expanded and self.start <= container.address < self.end:
                # A piece of an object that keeps retail's layout: its place in the image.
                self.aliases[name] = inner.address(name) - self.start
            else:
                self.placeholders[name] = size
        # Data no unit names but retail data points at (the render dispatch lbl_80345760,
        # reached only through lbl_80346A18's initializer): when its host layout is
        # larger than retail's, it needs storage of its own too, or its host fields run
        # into the next object in the image.
        for name, entry in expanded.items():
            symbol = symbols.get(name)
            if (name not in self.own and name not in defined and symbol is not None
                    and entry["host_size"] > symbol.size):
                self.own[name] = entry

        # The loader's symbol table: data defined here on its own, plus retail data a
        # unit defines (pointers into it resolve to the unit's definition).
        table: dict[int, tuple[str, dict | None, bool]] = {}
        for name in sorted(defined):
            symbol = symbols.get(name)
            if (symbol is not None and symbol.kind != "function" and symbol.section != ".text"
                    and IDENTIFIER.fullmatch(name)):
                table.setdefault(symbol.address, (name, expanded.get(name), False))
        for name, entry in self.own.items():
            table[symbols[name].address] = (name, entry, entry["section"] in INITIALIZED)
        # A retail word holding a symbol's end address names the object symbols.txt
        # starts there, if any, rather than one past the symbol's end.
        starts = {symbol.address for symbol in symbols.values() if symbol.kind != "function"}
        self.table = []
        for address in sorted(table):
            name, entry, load = table[address]
            size = symbols[name].size
            self.table.append((name, address, size, entry["host_size"] if entry else size,
                               entry["ops"] if entry else [], load, address + size in starts))

        # Every retail function the link defines.
        functions = {}
        for name in set(defined) | set(traps):
            symbol = symbols.get(name)
            if (symbol is not None and symbol.kind == "function" and name not in HOST_C
                    and not name.startswith("_") and IDENTIFIER.fullmatch(name)):
                functions.setdefault(symbol.address, name)
        self.functions = sorted(functions.items())

    def renamed(self, port: dict[str, str]) -> "Layout":
        """A copy with each global named by `port` ({lbl_<address>: name}) where it has one."""
        def name(symbol: str) -> str:
            return port.get(symbol, symbol)
        copy = object.__new__(Layout)
        copy.__dict__.update(self.__dict__)
        copy.aliases = {name(key): value for key, value in self.aliases.items()}
        copy.own = {name(key): value for key, value in self.own.items()}
        copy.placeholders = {name(key): value for key, value in self.placeholders.items()}
        copy.table = [(name(row[0]),) + tuple(row[1:]) for row in self.table]
        return copy


def _array(declaration: str, rows: list[str], empty: str) -> list[str]:
    """A C array definition; C has no empty arrays, so an empty one holds `empty`."""
    return [f"{declaration} = {{", *(f"    {row}," for row in (rows or [empty])), "};"]


def render_c(layout: Layout, traps: list[str], port_names: dict[str, str] | None = None) -> str:
    """The generated C file, each global named as the objects name it (`port_names`:
    {lbl_<address>: the name config/names.json gives it})."""
    port = port_names or {}
    layout = layout.renamed(port) if port else layout
    lines = [
        "/* Generated by tools/port/linkgen.py at build time; do not edit. */",
        "",
        '#include "retail_data.h"',
        '#include "trap.h"',
        "",
        "/*",
        " * The retail image, defined in assembly so data symbols can be labels inside it.",
        " * On Mach-O each label is an .alt_entry, so the linker keeps the image one atom",
        " * (it would otherwise split it at every label), and the image lives in __data,",
        " * since zerofill sections cannot hold labels.",
        " */",
        "#if defined(__APPLE__)",
        '#define SKIES_IMAGE_SECTION ".section __DATA,__data\\n"',
        '#define SKIES_IMAGE_START ".globl _skies_retail_image\\n_skies_retail_image:\\n"',
        '#define SKIES_LABEL(name) ".globl _" #name "\\n.alt_entry _" #name "\\n_" #name ":\\n"',
        "#else",
        '#define SKIES_IMAGE_SECTION ".bss\\n"',
        '#define SKIES_IMAGE_START ".globl skies_retail_image\\nskies_retail_image:\\n"',
        '#define SKIES_LABEL(name) ".globl " #name "\\n" #name ":\\n"',
        "#endif",
        "",
        f"const uint32_t skies_retail_image_start = 0x{layout.start:08X};",
        f"const uint32_t skies_retail_image_size = 0x{layout.end - layout.start:X};",
        f'const char skies_retail_dol_sha1[] = "{layout.sha1}";',
        "",
        "/* Data symbols whose host layout is retail's, at their place in the image. */",
        "__asm__(",
        "    SKIES_IMAGE_SECTION",
        '    ".p2align 5\\n"',
        "    SKIES_IMAGE_START",
    ]
    position = 0
    for name, offset in sorted(layout.aliases.items(), key=lambda item: (item[1], item[0])):
        if offset > position:
            lines.append(f'    ".zero 0x{offset - position:X}\\n"')
            position = offset
        lines.append(f"    SKIES_LABEL({name})")
    size = layout.end - layout.start
    if size > position:
        lines.append(f'    ".zero 0x{size - position:X}\\n"')
    lines += ['    ".text\\n");', ""]
    # At least 16 for 16 bytes or more: x86-64 takes a global array that big as 16-byte
    # aligned and may copy it with an aligned vector move (tools/port/aligncheck.py).
    lines += ["", "/* Data symbols laid out on their own (config/retail_data.json). */"]
    lines += [f"_Alignas({max(entry['align'], 16) if entry['host_size'] >= 16 else entry['align']}) "
              f"unsigned char {name}[{entry['host_size']}];"
              for name, entry in layout.own.items()]
    lines += ["", "/* Names outside symbols.txt that the decomp declares as data. */"]
    lines += [f"_Alignas(16) unsigned char {name}[{size}];" for name, size in layout.placeholders.items()]
    lines += ["", "/* Code the port does not provide yet. */"]
    lines += [f'void {name}(void) {{ skies_trap("{name}"); }}' for name in traps]

    lines += ["", "/* The retail data loader's tables (src/formats/retail_data.h). */"]
    lines += _array("const SkiesRetailSwap skies_retail_swaps[]",
                    [f"{{{offset}, {count}, {stride}, '{kind}'}}" for offset, kind, count, stride in layout.swaps],
                    "{0, 0, 0, 'b'}")
    lines.append(f"const uint32_t skies_retail_swap_count = {len(layout.swaps)};")
    externs = sorted({name for name, *_ in layout.table} - set(layout.own))
    lines += [f"extern unsigned char {name}[];" for name in externs]
    rows, ops = [], []
    for name, address, size, host_size, entry_ops, load, end_object in layout.table:
        flags = [flag for flag, on in (("SKIES_RETAIL_LOAD", load), ("SKIES_RETAIL_END_OBJECT", end_object)) if on]
        rows.append(f"{{0x{address:08X}, {size}, {name}, {host_size}, {len(ops)}, {len(entry_ops)}, "
                    f"{' | '.join(flags) or '0'}}}")
        ops += entry_ops
    lines += _array("const SkiesRetailSymbol skies_retail_symbols[]", rows, "{0, 0, 0, 0, 0, 0, 0}")
    lines.append(f"const uint32_t skies_retail_symbol_count = {len(rows)};")
    lines += _array("const SkiesRetailOp skies_retail_ops[]",
                    [f"{{{op[0]}, {op[1]}, {op[3]}, {op[4]}, {op[5]}, '{op[2]}'}}" for op in ops],
                    "{0, 0, 0, 0, 0, 'b'}")
    trap_names = set(traps)
    lines += [f"extern void {name}(void);" for _, name in layout.functions if name not in trap_names]
    lines += _array("const SkiesRetailFunction skies_retail_functions[]",
                    [f"{{0x{address:08X}, {name}}}" for address, name in layout.functions], "{0, 0}")
    lines.append(f"const uint32_t skies_retail_function_count = {len(layout.functions)};")
    return "\n".join(lines) + "\n"


def render_report(layout: Layout, traps: list[str], conflicts: list[str]) -> str:
    calls = {call["symbol"]: call for call in json.loads(CALLS.read_text(encoding="utf-8"))["calls"]}

    lines = [
        "# Boot inventory",
        "",
        "Generated by `tools/port/linkgen.py` from a full build (the `boot_report` target);",
        "do not edit. It lists what the game links against that the port does not",
        "provide yet.",
    ]
    lines += [
        "",
        "## Link stubs",
        "",
        f"- **{len(traps)}** functions trap when called.",
        f"- **{len(layout.aliases)}** retail data symbols live in the retail image "
        f"({layout.end - layout.start:,} bytes), and **{len(layout.own)}** are laid out on their own "
        f"({sum(entry['host_size'] for entry in layout.own.values()):,} bytes); the retail data loader "
        "fills both from the disc.",
        f"- **{len(layout.placeholders)}** names outside `symbols.txt` are zeroed storage.",
        "",
        "## Trapping functions",
        "",
        "Grouped by why nothing defines them.",
        "",
    ]
    groups: dict[str, list[str]] = {}
    for name in traps:
        call = calls.get(name)
        if call:
            label = call["sdk_name"] or ""
            groups.setdefault("SDK and C library calls", []).append(f"{name} ({label})" if label and label != name
                                                                      else name)
        elif name.startswith("fn_"):
            groups.setdefault("Other retail functions", []).append(name)
        else:
            groups.setdefault("Named symbols nothing defines", []).append(name)
    for title in ("SDK and C library calls", "Units the port does not compile yet", "Other retail functions",
                  "Named symbols nothing defines"):
        names = groups.get(title)
        if not names:
            continue
        lines += [f"### {title} ({len(names)})", ""]
        lines += [f"- `{name}`" for name in names]
        lines.append("")
    if conflicts:
        lines += [f"## Defined by both the game and aurora ({len(conflicts)})", "",
                  "The game's definition wins at link time.", ""]
        lines += [f"- `{name}`" for name in conflicts]
        lines.append("")
    return "\n".join(lines)


def by_label(found: set[str], port_names: dict[str, str]) -> set[str]:
    """`found` with each global's table name as its lbl_<address>, noting the name in `port_names`."""
    result = set()
    for name in found:
        retail = names.label(name)
        if retail != name:
            port_names[retail] = name
        result.add(retail)
    return result


def read_list(path: Path) -> list[str]:
    return [line.strip() for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]


def write_if_changed(path: Path, text: str) -> None:
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--objects", type=Path, required=True,
                        help="file listing the game and override object files, one per line")
    parser.add_argument("--runtime", type=Path, help="file listing the port's runtime object files, one per line")
    parser.add_argument("--libraries", type=Path, help="file listing the aurora static libraries, one per line")
    parser.add_argument("--nm", default="llvm-nm")
    parser.add_argument("--strip-underscore", action="store_true", help="Mach-O: C names carry a leading _")
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    parser.add_argument("--retail-data", type=Path, default=RETAIL_DATA)
    parser.add_argument("--out", type=Path, required=True, help="generated C file")
    parser.add_argument("--report", type=Path, required=True, help="BOOT.md to write")
    args = parser.parse_args()

    objects = read_list(args.objects)
    libraries = read_list(args.libraries) if args.libraries else []
    runtime = read_list(args.runtime) if args.runtime else []
    decomp = addressed(args.decomp)
    symbols = load_symbols(decomp)
    # A function the port has named (config/names.json) is the decomp's fn_<address>.
    for name, retail in names.by_name().items():
        if retail in symbols:
            symbols.setdefault(name, symbols[retail])
    defined, undefined = nm_symbols(args.nm, objects, args.strip_underscore)
    runtime_defined, runtime_undefined = nm_symbols(args.nm, runtime, args.strip_underscore)
    # A global the port has named (config/names.json) is the decomp's lbl_<address>: the
    # layouts, the symbols and the pieces of objects all go by that. The generated file
    # names it as the objects do.
    port_names: dict[str, str] = {}
    defined, undefined, runtime_defined, runtime_undefined = (
        by_label(found, port_names) for found in (defined, undefined, runtime_defined, runtime_undefined))
    defined |= runtime_defined
    undefined = (undefined | {name for name in runtime_undefined if name in symbols}) - defined
    provided, _ = nm_symbols(args.nm, libraries, args.strip_underscore)
    data, traps, _ = classify(undefined - provided, symbols, decomp)
    conflicts = sorted(name for name in defined & provided if not name.startswith("_"))
    layout = Layout(json.loads(args.retail_data.read_text(encoding="utf-8")), symbols, data, defined, traps)

    write_if_changed(args.out, render_c(layout, traps, port_names))
    write_if_changed(args.report, render_report(layout, traps, conflicts))
    print(f"linkgen: {len(traps)} trap stubs; {len(layout.aliases)} data symbols in the retail image, "
          f"{len(layout.own)} laid out on their own, {len(layout.placeholders)} zeroed; "
          f"{len(layout.functions)} retail functions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
