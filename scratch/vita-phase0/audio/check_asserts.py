#!/usr/bin/env python3
"""Lists the 64-bit layout assertions src/musyx fails at 32 bits, with the 32-bit
value of each, and checks that every assertion label (the message, which names the
structure and field) comes out the same in every source that asserts it."""
import re, subprocess, sys, collections
from pathlib import Path
out = subprocess.run([sys.executable, str(Path(__file__).parent / "build_musyx.py"), "--target", "vita",
                      "--out", "build/musyx-vita-probe", "--define", "SKIES_PROBE"], capture_output=True, text=True).stderr
# Recompile failing files with no error limit to get every note.
files = sorted(set(re.findall(r"^FAIL (\S+)", out, re.M)))
vals = collections.defaultdict(set)
where = collections.defaultdict(set)
total = 0
for f in files:
    r = subprocess.run([sys.executable, str(Path(__file__).parent / "build_musyx.py"), "--target", "vita",
                        "--out", "build/musyx-vita-probe", "--only", f, "--define", "SKIES_PROBE"], capture_output=True, text=True,
                       env={**__import__('os').environ, "EXTRA": "1"}).stderr
    msgs = re.findall(r"requirement '(.*?) == (\d+)': ([^\n]*)\n(?:.*\n){0,2}?.*expression evaluates to '(\d+) == (\d+)'", r)
    for expr, want64, label, got32, _ in msgs:
        vals[label.strip()].add(int(got32))
        where[label.strip()].add(f)
        total += 1
print(f"{len(files)} sources fail, {total} assertions, {len(vals)} labels")
bad = {k: v for k, v in vals.items() if len(v) > 1}
for k, v in sorted(vals.items()):
    print(f"  {k}: 32-bit {sorted(v)}{'  <-- DISAGREES' if len(v) > 1 else ''}  ({len(where[k])} sources)")
print("disagreements:", len(bad))
