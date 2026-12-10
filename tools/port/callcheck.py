#!/usr/bin/env python3
"""Find calls an optimised build would rewrite into the wrong arguments.

A source may call a function through a cast to another function type:

    ((void (*)(f32, s32, s32))fn_800E88FC)(depth, row, item);

where the definition is `void fn_800E88FC(int row, s32 item, f32 depth)`. While the
definition is in another file this works on the hosts we build for: floats and integers
travel in separate registers, so each value arrives whatever the order. Once the
definition is in the same file, the optimiser turns the call into a direct call of the
definition's type and converts each argument *by position*, reusing the bits where the
two types have the same size (a float for an s32, a double for a pointer). Every
argument then lands in the wrong parameter. The same-code check compares code before
optimisation and does not see it (lessons-learned, "A call through a cast to a function
in the same file").

A declaration in the same file is enough for clang 18 (the Linux and Steam Deck
build's compiler): it converts a cast call to the declared type in the same way, where
the Mac's Apple clang leaves the call alone. GXSetFog called through a cast that put
the colour second, in a file declaring it with the colour last, fogged the Deck's
whole field (lessons-learned, "x86-64 and clang 18 on the Steam Deck").

`check` compiles every game source of a configured build to unoptimised IR and fails on
each call to a function defined or declared in the same source whose argument types
differ from that definition's or declaration's in a way the optimiser can convert in
place. Fix one by calling the function directly with its arguments in the definition's
order, and give the source's declaration the definition's parameters.

    python3 tools/port/callcheck.py check [--build build/units-only] [--all]

`--all` also lists the calls that disagree with their definition but cannot be
converted in place (another size or count), which stay as they were.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from samecode import IR_FLAGS, game_commands  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEFINE_RE = re.compile(r"^define [^@\n]*@([\w.$]+)\((.*)\)[^()\n]*\{$", re.MULTILINE)
DECLARE_RE = re.compile(r"^declare [^@\n]*@([\w.$]+)\((.*)\)[^()\n]*$", re.MULTILINE)
CALL_RE = re.compile(r"\bcall [^@\n]*?@([\w.$]+)\((.*)\)(?:[^()\n]*)$", re.MULTILINE)
TYPE_RE = re.compile(r"^(ptr|float|double|x86_fp80|fp128|i\d+|%[\w.$\-\"]+|\{.*?\}|\[.*?\]|<.*?>|metadata|\.\.\.)")
# Same-size groups the optimiser converts between by reusing the bits (the host is
# 64-bit: a pointer is eight bytes).
BITS = {"float": 32, "i32": 32, "double": 64, "i64": 64, "ptr": 64}
CLASS = {"float": "f", "double": "f", "i32": "i", "i64": "i", "ptr": "i"}


def split_arguments(text: str) -> list[str]:
    parts, depth, start = [], 0, 0
    for index, char in enumerate(text):
        if char in "([{<":
            depth += 1
        elif char in ")]}>":
            depth -= 1
        elif char == "," and depth == 0:
            parts.append(text[start:index])
            start = index + 1
    tail = text[start:].strip()
    if tail:
        parts.append(tail)
    return parts


def types_of(text: str) -> list[str]:
    types = []
    for part in split_arguments(text):
        match = TYPE_RE.match(part.strip())
        types.append(match.group(1) if match else part.strip().split(" ")[0])
    return types


def verdict(arguments: list[str], parameters: list[str]) -> str | None:
    """None when the call agrees with the definition; "converted" when the optimiser
    rewrites it in place and a value changes register class; else "kept"."""
    if arguments == parameters:
        return None
    if parameters and parameters[-1] == "...":
        return None
    if len(arguments) < len(parameters):
        return "kept"
    crossed = False
    for argument, parameter in zip(arguments, parameters):
        if argument == parameter:
            continue
        if BITS.get(argument) is None or BITS.get(argument) != BITS.get(parameter):
            return "kept"
        if CLASS[argument] != CLASS[parameter]:
            crossed = True
    return "converted" if crossed else "kept"


def calls_of(ir: str) -> list[tuple[str, str, list[str], list[str], str]]:
    """(caller, callee, argument types, parameter types, verdict) for each call that
    disagrees with a definition or declaration in the same module."""
    definitions = {m.group(1): types_of(m.group(2)) for m in DECLARE_RE.finditer(ir)}
    definitions.update({m.group(1): types_of(m.group(2)) for m in DEFINE_RE.finditer(ir)})
    found = []
    caller = "?"
    for line in ir.splitlines():
        match = DEFINE_RE.match(line)
        if match:
            caller = match.group(1)
            continue
        match = CALL_RE.search(line)
        if not match or match.group(1) not in definitions:
            continue
        arguments = types_of(match.group(2))
        parameters = definitions[match.group(1)]
        result = verdict(arguments, parameters)
        if result:
            found.append((caller, match.group(1), arguments, parameters, result))
    return found


def _compile(job: tuple[str, list[str]]):
    source, command = job
    result = subprocess.run(command + IR_FLAGS + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, [], result.stderr[-2000:]
    return source, calls_of(result.stdout), ""


def check(build: Path, jobs: int, show_all: bool) -> int:
    converted = kept = 0
    failed = []
    lines = []
    with Pool(jobs) as pool:
        for source, calls, error in pool.imap_unordered(_compile, game_commands(build), chunksize=8):
            if error:
                failed.append((source, error))
                continue
            try:
                name = str(Path(source).resolve().relative_to(ROOT))
            except ValueError:
                name = source
            for caller, callee, arguments, parameters, result in calls:
                if result == "converted":
                    converted += 1
                else:
                    kept += 1
                    if not show_all:
                        continue
                lines.append(f"{name}: {caller} calls {callee}({', '.join(arguments)}); it is defined "
                             f"({', '.join(parameters)}): {result}")
    for source, error in failed[:10]:
        print(f"error: {source} did not compile:\n{error}", file=sys.stderr)
    for line in sorted(set(lines)):
        print(line)
    print(f"callcheck: {converted} call(s) an optimised build converts in place; {kept} other call(s) "
          f"disagree with a definition in their source and stay in register order")
    if failed:
        return 1
    if converted:
        print("Call the function directly, with its arguments in the definition's order.")
        return 1
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("check")
    run.add_argument("--build", type=Path, default=ROOT / "build" / "units-only")
    run.add_argument("--jobs", type=int, default=8)
    run.add_argument("--all", action="store_true")
    args = parser.parse_args()
    return check(args.build, args.jobs, args.all)


if __name__ == "__main__":
    sys.exit(main())
