#!/usr/bin/env python3
"""Check that every declaration of a game function agrees with its definition on float
and double, and that no compiled definition takes an 8- or 16-bit parameter (decision 0013).

The PowerPC EABI passes and returns float and double alike in floating-point
registers, so the console tolerates a caller that declares a parameter or result float
where the definition says double, or the reverse. A host passes them differently and
the callee reads garbage. This tool reads every game source with
libclang (from a configured build's compile_commands.json;
`cmake --preset units-only` is enough) and lists each declaration of an `fn_` function
whose floating-point parameter or result type differs from the definition's, a
compiled one or the bridge's (src/sdk/bridge_generated.c, the SDK's math). Fix the
declaration in its source.

Integer results have the same hazard: a PowerPC callee extends an 8- or 16-bit result,
but x86-64 and Android arm64 callees leave its upper bits undefined, so every
declaration of such a function must say 8 or 16 bits as its definition does.

Integer parameters have the converse hazard: a PowerPC callee narrows its own 8- and
16-bit parameters, a host callee trusts its caller to have done it. Every
definition takes an `int` there, narrowed on entry, and this
tool fails on any compiled definition (a game source or the bridge)
that still takes a narrow one. Widen it like this:

    void fn_80000000(int value_wide) {
        u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */

It also fails where a declaration says 8 or 16 bits for a parameter that Apple's arm64
ABI passes on the stack (after eight integer arguments): that ABI packs narrow stack
arguments, so the caller and the widened callee would disagree on where the argument
and those after it are. It needs libclang (`pip install libclang`).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
from multiprocessing import Pool
from pathlib import Path

import names
from decomp import REPO_ROOT

DEFAULT_BUILD = REPO_ROOT / "build/units-only"

# The retail functions the port has given names (config/names.json).
NAMED = set(names.by_name())


def _kind(ci, t) -> str:
    t = t.get_canonical()
    if t.kind == ci.TypeKind.FLOAT:
        return "float"
    if t.kind in (ci.TypeKind.DOUBLE, ci.TypeKind.LONGDOUBLE):
        return "double"
    return "other"


def _int_kind(ci, t) -> str:
    """'narrow' for an 8- or 16-bit integer (or _Bool), 'int' for a 32-bit one."""
    kind = t.get_canonical().kind
    if kind in (ci.TypeKind.CHAR_S, ci.TypeKind.SCHAR, ci.TypeKind.UCHAR, ci.TypeKind.CHAR_U, ci.TypeKind.SHORT,
                ci.TypeKind.USHORT, ci.TypeKind.BOOL):
        return "narrow"
    if kind in (ci.TypeKind.INT, ci.TypeKind.UINT):
        return "int"
    return "other"


def _shown(path: str) -> str:
    return os.path.relpath(path, REPO_ROOT)


def _scan(entry: dict) -> tuple[dict, list[str]]:
    import clang.cindex as ci
    from datalayout import _compile_args

    if not re.search(r"/src/(game|engine|musyx)/", entry["file"]):
        return {}, []
    tu = ci.Index.create().parse(entry["file"], args=_compile_args(entry))
    found: dict = {}
    narrow: list[str] = []
    for cursor in tu.cursor.get_children():
        if cursor.kind != ci.CursorKind.FUNCTION_DECL or cursor.type.kind != ci.TypeKind.FUNCTIONPROTO:
            continue
        defined_here = cursor.is_definition() and cursor.location.file is not None
        if defined_here and re.search(r"/src/(game|engine|musyx)/", cursor.location.file.name):
            for argument in cursor.get_arguments():
                if _int_kind(ci, argument.type) == "narrow":
                    narrow.append(f"{_shown(cursor.location.file.name)}:{cursor.location.line}: {cursor.spelling} "
                                  f"takes {argument.type.spelling} {argument.spelling or '(unnamed)'}; "
                                  f"take an int and narrow it on entry")
        if not cursor.spelling.startswith("fn_") and cursor.spelling not in NAMED:
            continue
        arguments = list(cursor.type.argument_types())
        signature = [_kind(ci, cursor.type.get_result())] + [_kind(ci, a) for a in arguments]
        integers = [_int_kind(ci, a) for a in arguments] + [_int_kind(ci, cursor.type.get_result())]
        found.setdefault(cursor.spelling, []).append((signature, cursor.is_definition(), _shown(entry["file"]),
                                                      integers))
    return found, narrow


BRIDGE = REPO_ROOT / "src/sdk/bridge_generated.c"
BRIDGE_DEFINITION_RE = re.compile(r"^(?P<result>[A-Za-z_][\w \t*]*?)\b(?P<name>fn_[0-9A-F]{8})\((?P<params>[^)]*)\)\s*\{", re.M)


def _text_kind(declaration: str) -> str:
    words = re.sub(r"\b(const|volatile)\b", " ", declaration).split()
    if "*" in declaration or not words:
        return "other"
    if words[0] in ("double", "f64"):
        return "double"
    if words[0] in ("float", "f32"):
        return "float"
    return "other"


def bridge_definitions() -> dict[str, list]:
    """The SDK functions the bridge defines (src/sdk/bridge_generated.c): the game's
    declarations of them must agree with them too (atan2, floor, sin and the like take
    and return doubles)."""
    found: dict[str, list] = {}
    for match in BRIDGE_DEFINITION_RE.finditer(BRIDGE.read_text(encoding="utf-8")):
        params = match["params"].strip()
        params = [] if params in ("", "void") else params.split(",")
        signature = [_text_kind(match["result"])] + [_text_kind(p) for p in params]
        integers = ["narrow" if _text_narrow(p) else "other" for p in params] + ["other"]  # the result last
        found[match["name"]] = [(signature, True, os.path.relpath(BRIDGE, REPO_ROOT), integers)]
    return found


BRIDGE_NARROW = {"u8", "s8", "u16", "s16", "char", "short", "GXBool", "unsigned char", "signed char",
                 "unsigned short"}


def _text_narrow(declaration: str) -> bool:
    words = [w for w in re.sub(r"\b(const|volatile)\b", " ", declaration).split()]
    return "*" not in declaration and "(" not in declaration and "[" not in declaration and \
        len(words) >= 2 and " ".join(words[:-1]) in BRIDGE_NARROW


def bridge_narrow() -> list[str]:
    """Bridge wrappers that take an 8- or 16-bit parameter (tools/port/bridge.py widens them)."""
    problems = []
    for match in BRIDGE_DEFINITION_RE.finditer(BRIDGE.read_text(encoding="utf-8")):
        for param in match["params"].split(","):
            if _text_narrow(param):
                problems.append(f"{os.path.relpath(BRIDGE, REPO_ROOT)}: {match['name']} takes {param.strip()}; "
                                f"regenerate it with tools/port/bridge.py")
    return problems


def _stack_position(signature: list[str], position: int) -> bool:
    """Whether Apple's arm64 ABI passes parameter `position` on the stack: after eight
    integer-register arguments (floating-point ones use their own eight registers)."""
    return sum(1 for kind in signature[1:position + 1] if kind == "other") >= 8


def mismatches(build: Path) -> list[str]:
    commands = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    commands.sort(key=lambda entry: entry["file"])
    with Pool(os.cpu_count() or 4) as pool:
        results = pool.map(_scan, commands, chunksize=16)
    functions: dict[str, list] = {}
    for result in [found for found, _ in results] + [bridge_definitions()]:
        for name, declarations in result.items():
            functions.setdefault(name, []).extend(declarations)
    problems = [problem for _, narrow in results for problem in narrow] + bridge_narrow()
    for name, declarations in sorted(functions.items()):
        definitions = [d for d in declarations if d[1]]
        if not definitions:
            continue
        defined, defined_integers = definitions[0][0], definitions[0][3]
        for signature, is_definition, where, integers in declarations:
            if is_definition:
                continue
            for position, (have, want) in enumerate(zip(signature, defined)):
                if have != want and "other" not in (have, want):
                    what = "result" if position == 0 else f"parameter {position}"
                    problems.append(f"{where}: {name} {what} is declared {have}; {definitions[0][2]} defines it {want}")
            if integers and defined_integers and integers[-1] == "int" and defined_integers[-1] == "narrow":
                problems.append(f"{where}: {name} result is declared 32 bits; {definitions[0][2]} returns 8 or 16 "
                                f"bits, which a host callee need not extend: declare it as defined")
            for position, (have, want) in enumerate(zip(integers[:-1], defined_integers[:-1])):
                if have == "narrow" and want == "int" and _stack_position(signature, position):
                    problems.append(f"{where}: {name} parameter {position + 1} is declared 8 or 16 bits; "
                                    f"{definitions[0][2]} takes an int, and arm64 macOS passes it on the stack")
    return sorted(set(problems))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", choices=("check",))
    parser.add_argument("--build", type=Path, default=DEFAULT_BUILD)
    args = parser.parse_args()
    problems = mismatches(args.build.resolve())
    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        print(f"prototypes: {len(problems)} problem(s)", file=sys.stderr)
        return 1
    print("prototypes: every declaration agrees with its definition on float and double, "
          "no definition takes an 8- or 16-bit parameter, and every 8- or 16-bit result is declared as defined")
    return 0


if __name__ == "__main__":
    sys.exit(main())
