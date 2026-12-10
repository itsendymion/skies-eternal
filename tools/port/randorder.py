#!/usr/bin/env python3
"""Find statements that draw from the game's random chain twice with no order between the draws.

C leaves the order of a binary operator's operands, and of a call's arguments, open. When
both draw from the random chain (game_rand, 0x8025ECC4, or a function that reaches it),
CodeWarrior picked one order and clang may pick the other, so each operand gets the
other's number. ship_card_score_clash (0x80147CC8) compared `left + rand % range` with
`right + rand % range`: retail drew the right side's first and the port the left's, and a
ship battle's clash went the other way from the same random state (docs/game/ship-battles.md,
"The clash's two draws"). Read the retail asm for the order and give each draw its own
statement.

`check` scans every game and engine source (comments removed) for a statement that calls
functions reaching the chain two or more times. A function reaches it when its body calls
game_rand or another function that does (found by name across the sources, to a fixed
point). Statements are split at ';', '{' and '}', so `a = rand(); b = rand();` is fine;
a `for` header or an `if (... && ...)` with two draws is reported (`&&`, `||` and ','
operators do order their operands; allowlist such a statement in ALLOWED with a note).

    python3 tools/port/randorder.py check
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ROOTS = ("game_rand", "fn_8025ECC4")
# "path: statement text" (whitespace collapsed) -> why its draws are ordered.
ALLOWED: dict[str, str] = {}

COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
DEF_RE = re.compile(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{}]*\)\s*\{", re.M)


def bodies(text: str):
    """(name, body) of each function definition in a comment-free source."""
    for m in DEF_RE.finditer(text):
        depth, i = 1, m.end()
        while depth and i < len(text):
            depth += text[i] == "{"
            depth -= text[i] == "}"
            i += 1
        yield m.group(1), text[m.end():i]


def call_re(names: set[str]) -> re.Pattern:
    return re.compile(r"\b(" + "|".join(sorted(names, key=len, reverse=True)) + r")\s*\(")


def reaching(sources: dict[str, str]) -> set[str]:
    defs = [(name, body) for text in sources.values() for name, body in bodies(text)]
    names = set(ROOTS)
    while True:
        pattern = call_re(names)
        more = {name for name, body in defs if name not in names and pattern.search(body)}
        if not more:
            return names
        names |= more


def find(sources: dict[str, str]) -> list[tuple[str, list[str], str]]:
    pattern = call_re(reaching(sources))
    hits = []
    for path, text in sources.items():
        for stmt in re.split(r"[;{}]", text):
            calls = pattern.findall(stmt)
            if len(calls) >= 2:
                flat = " ".join(stmt.split())
                if f"{path}: {flat}" not in ALLOWED:
                    hits.append((path, calls, flat))
    return hits


def load() -> dict[str, str]:
    files = sorted((ROOT / "src" / "game").rglob("*.c")) + sorted((ROOT / "src" / "engine").rglob("*.c"))
    return {str(p.relative_to(ROOT)): COMMENT_RE.sub("", p.read_text(errors="replace")) for p in files}


def main(argv: list[str]) -> int:
    if argv[1:] != ["check"]:
        print(__doc__)
        return 2
    hits = find(load())
    for path, calls, stmt in hits:
        print(f"{path}: two draws in one statement ({', '.join(calls)}): {stmt[:200]}")
    if hits:
        print(f"{len(hits)} statement(s) draw from the random chain in an order C leaves open; "
              "give each draw its own statement in retail's order")
        return 1
    print("randorder: no statement draws from the random chain twice")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
