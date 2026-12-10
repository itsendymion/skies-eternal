#!/usr/bin/env python3
"""Counts where the game's code steps state that lasts from one tick to the next.

For docs/design/true-high-fps.md. The game has no time step: a thing moves by adding
to a field or a global once a tick, and a timer is a field counted up or down. This
reads every consolidated source under src/game and src/engine, splits it at the
`/* --- 0x80xxxxxx` lines, and counts in each function the statements that add to,
subtract from or scale a struct field or a global (`a->x += v`, `a->x = a->x + v`,
`lbl_... *= k`), the ones that count one by one (`a->t--`, `a->t += 1`), and the
calls of rand (fn_8025ECC4).

It is a text match, so it is an order of magnitude, not a list: it also counts
cursors and totals that have nothing to do with time (most of engine/render's are
vertex cursors), and it misses a step made through a local
(`v = a->x + k; a->x = v;`).

    python3 tools/research/time_survey.py            the table by module
    python3 tools/research/time_survey.py --files    the 40 sources with most sites
"""
import collections
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
HEADER = re.compile(r"^/\* --- 0x([0-9A-F]{8})")
LVALUE = (
    r"((?:[\w\)\]]\s*(?:->|\.)\s*[A-Za-z_]\w*(?:\[[^\]=]*\])*)"
    r"|lbl_[0-9A-F]{8}(?:(?:\.|->)\w+|\[[^\]=]*\])*"
    r"|\*\s*\([^=;]*\)|[A-Z_]{3,}\([^)=]*\))"
)
COMPOUND = re.compile(LVALUE + r"\s*([-+*/]=)\s*([^;]*);")
INCDEC = re.compile(LVALUE + r"\s*(\+\+|--)|(\+\+|--)\s*" + LVALUE)
ASSIGN = re.compile(r"^\s*([^=;]*?(?:->|\.|lbl_)[^=;]*?)\s*=\s*([^;]*);")
RAND = "fn_8025ECC4("


def squeeze(text):
    return re.sub(r"\s+", "", text)


def survey():
    functions = {}
    for folder in ("src/game", "src/engine"):
        for directory, _, names in os.walk(os.path.join(ROOT, folder)):
            for name in sorted(names):
                if not name.endswith(".c"):
                    continue
                path = os.path.relpath(os.path.join(directory, name), ROOT)
                module = "/".join(path.split(os.sep)[1:3])
                current = None
                for line in open(os.path.join(ROOT, path), errors="replace"):
                    header = HEADER.match(line)
                    if header:
                        current = functions[header.group(1)] = dict(
                            module=module, path=path, step=0, count=0, rand=0)
                        continue
                    text = line.strip()
                    if current is None or text.startswith(("*", "/*", "//", "extern")):
                        continue
                    if RAND in line:
                        current["rand"] += 1
                    hit = False
                    for _ in INCDEC.finditer(line):
                        current["count"] += 1
                        hit = True
                    for match in COMPOUND.finditer(line):
                        hit = True
                        one = re.fullmatch(r"\(?1\)?|1u|0x1", match.group(3).strip(), re.I)
                        if match.group(2) in ("+=", "-=") and one:
                            current["count"] += 1
                        else:
                            current["step"] += 1
                    if hit:
                        continue
                    match = ASSIGN.match(line)
                    if not match:
                        continue
                    left, right = squeeze(match.group(1)), squeeze(match.group(2))
                    if len(left) <= 6 or left not in right or right == left:
                        continue
                    rest = right.replace(left, "", 1)
                    if not re.search(r"[-+*]", rest):
                        continue
                    if re.fullmatch(r"\(*[-+]1\)*|\(*1\+\)*", rest):
                        current["count"] += 1
                    else:
                        current["step"] += 1
    return functions


def main():
    functions = survey()
    key = "path" if "--files" in sys.argv else "module"
    rows = collections.defaultdict(collections.Counter)
    for function in functions.values():
        row = rows[function[key]]
        sites = function["step"] + function["count"]
        row["functions"] += 1
        row["stepping"] += sites > 0
        row["sites"] += sites
        row["rand functions"] += function["rand"] > 0
        row["rand calls"] += function["rand"]
    columns = ("functions", "stepping", "sites", "rand functions", "rand calls")
    names = sorted(rows, key=lambda name: -rows[name]["sites"])[:40] if key == "path" else sorted(rows)
    width = max(len(name) for name in names)
    print("%-*s %s" % (width, key, " ".join("%14s" % column for column in columns)))
    total = collections.Counter()
    for name in names:
        total.update(rows[name])
        print("%-*s %s" % (width, name, " ".join("%14d" % rows[name][column] for column in columns)))
    if key == "module":
        print("%-*s %s" % (width, "total", " ".join("%14d" % total[column] for column in columns)))
        sites = sorted((f["step"] + f["count"] for f in functions.values()), reverse=True)
        running = 0
        for index, count in enumerate(sites):
            running += count
            if running * 2 >= sum(sites):
                print("\nhalf of the sites are in %d functions" % (index + 1))
                break


if __name__ == "__main__":
    main()
