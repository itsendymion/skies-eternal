#!/usr/bin/env python3
"""Find calls that use the result of a function defined as returning nothing.

Retail code sometimes reads a result a callee never declared: a function that ends by
tail-calling another one leaves that one's result in r3 (or f1), and its callers use it.
A copy of such a function declared `void` returns the value only while the host compiler
happens to leave the result register alone, as a tail call does. The function trace
build's wrappers (docs/coverage.md) do not, and MusyX's hwTransAddr crashed every
--trace-fn run that way (docs/lessons-learned.md, "Host runtime and aurora").

`check` compiles every game source of a configured build to unoptimised IR, finds each
call whose result is used, and fails when the function it calls is defined `void` (in
the same source, or with external linkage in another). Fix one by giving the definition
the result retail leaves (usually `return` on its last call) and its declarations the
same type.

    python3 tools/port/voidresult.py check [--build build/units-only]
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
DEFINE_RE = re.compile(r"^define ([^@\n]*)@([\w.$]+)\(")
CALL_RE = re.compile(r"^\s*(%[\w.\-]+) = call [^@\n]*?@([\w.$]+)\(")


def scan(ir: str) -> tuple[dict[str, bool], list[tuple[str, str]]]:
    """The module's definitions (name -> returns void, external ones with the key
    prefixed '!' when internal) and its used-result calls (caller, callee)."""
    definitions: dict[str, bool] = {}
    used_calls = []
    caller = None
    body: list[str] = []

    def finish() -> None:
        text = "\n".join(body)
        for line in body:
            match = CALL_RE.match(line)
            if match is None:
                continue
            value = match.group(1)
            if len(re.findall(re.escape(value) + r"(?![\w.\-])", text)) > 1:
                used_calls.append((caller, match.group(2)))

    for line in ir.splitlines():
        match = DEFINE_RE.match(line)
        if match:
            head, name = match.groups()
            internal = "internal" in head.split() or "private" in head.split()
            definitions[("!" if internal else "") + name] = head.split()[-1] == "void"
            caller, body = name, []
            continue
        if caller is None:
            continue
        if line == "}":
            finish()
            caller = None
            continue
        body.append(line)
    return definitions, used_calls


def _compile(job: tuple[str, list[str]]):
    source, command = job
    result = subprocess.run(command + IR_FLAGS + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, {}, [], result.stderr[-2000:]
    definitions, calls = scan(result.stdout)
    return source, definitions, calls, ""


def check(build: Path, jobs: int) -> int:
    modules = []
    failed = []
    with Pool(jobs) as pool:
        for source, definitions, calls, error in pool.imap_unordered(_compile, game_commands(build), chunksize=8):
            if error:
                failed.append((source, error))
            else:
                modules.append((source, definitions, calls))
    external_void = {name for _, definitions, _ in modules for name, void in definitions.items()
                     if void and not name.startswith("!")}
    found = set()
    for source, definitions, calls in modules:
        try:
            name = str(Path(source).resolve().relative_to(ROOT))
        except ValueError:
            name = source
        for caller, callee in calls:
            if ("!" + callee) in definitions:
                void = definitions["!" + callee]
            elif callee in definitions:
                void = definitions[callee]
            else:
                void = callee in external_void
            if void:
                found.add(f"{name}: {caller} uses the result of {callee}, which is defined void")
    for source, error in failed[:10]:
        print(f"error: {source} did not compile:\n{error}", file=sys.stderr)
    for line in sorted(found):
        print(line)
    print(f"voidresult: {len(found)} call(s) use the result of a function defined void")
    if failed:
        return 1
    if found:
        print("Give the definition the result retail leaves, and its declarations the same type.")
        return 1
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("check")
    run.add_argument("--build", type=Path, default=ROOT / "build" / "units-only")
    run.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    return check(args.build, args.jobs)


if __name__ == "__main__":
    sys.exit(main())
