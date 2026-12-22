#!/usr/bin/env python3
"""Names code addresses of the last link: `where.py ADDRESS...`, or with none the registers of the
first crash in build/vita-game/emu.log."""
import re, subprocess, sys
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / "build/vita-game"
words = sys.argv[1:]
if not words:
    log = (OUT / "emu.log").read_text(errors="replace")
    m = re.search(r"\|E\| \[Memory(?:Read|Write)[^\n]*\n((?:.*: 0x.*\n)+)", log)
    if m is None:
        sys.exit("no crash in emu.log")
    print(m[0].split("\n")[0][-90:])
    words = [f"{n}={v}" for n, v in re.findall(r"(\w+)\s*: 0x(\w+)", m[1])]
for word in words:
    name, _, value = word.rpartition("=")
    address = int(value, 16)
    if 0x81000000 <= address < 0x82000000:
        out = subprocess.run(["/opt/homebrew/opt/llvm/bin/llvm-symbolizer", f"--obj={OUT}/app/game.elf", "--functions", "--inlines",
                              hex((address & ~1) - (2 if name == "LR" else 0))], capture_output=True, text=True).stdout.split("\n")
        print(f"{name:4}{address:08x}", " < ".join(f"{a} {Path(b).name}" for a, b in zip(out[::2], out[1::2]) if a))
    else:
        print(f"{name:4}{address:08x}")
