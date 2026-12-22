#!/usr/bin/env python3
"""Reads a Vita crash dump (psp2dmp): each stopped thread's registers, and the stack's code
addresses in the app, named with addr2line.

  core.py DUMP ELF
"""
import gzip
import os
import struct
import subprocess
import sys

d = open(sys.argv[1], "rb").read()
if d[:2] == b"\x1f\x8b":
    d = gzip.decompress(d)
elf = sys.argv[2]
notes, loads = {}, []
phoff, n = struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<H", d, 44)[0]
for i in range(n):
    kind, off, va, _, size = struct.unpack_from("<5I", d, phoff + 32 * i)
    if kind == 1:
        loads.append((va, off, size))
    elif kind == 4:
        p = off
        while p < off + size:
            a, b, _ = struct.unpack_from("<3I", d, p)
            q = p + 12 + ((a + 3) & ~3)
            notes[d[p + 12:p + 12 + a].rstrip(b"\0").decode()] = d[q:q + b]
            p = q + ((b + 3) & ~3)


def text(b):
    return b.split(b"\0")[0].decode("latin1")


def read(va, size):
    for start, off, length in loads:
        if start <= va < start + length:
            return d[off + va - start:off + min(length, va - start + size)]
    return b""


segments = []
m = notes["MODULE_INFO"]
p = 8
for _ in range(struct.unpack_from("<I", m, 4)[0]):
    name, count = text(m[p + 0x24:p + 0x44]), struct.unpack_from("<I", m, p + 0x4C)[0]
    q = p + 0x50
    for s in range(count):
        _, _, start, size, _ = struct.unpack_from("<5I", m, q)
        segments.append((start, size, name, s))
        q += 0x14
    p = q + 0x10
app = next((s for s in segments if s[2] == os.path.basename(sys.argv[2])), None) \
    or next(s for s in segments if not s[2].startswith(("Sce", "libSce", "vitacompanion")))  # the first is the app's


def where(a):
    for start, size, name, s in segments:
        if start <= a < start + size:
            return f"{name}@{s}+0x{a - start:x}"
    return ""


def line(a):
    tool = os.path.expanduser("~/vitasdk/bin/arm-vita-eabi-addr2line")
    return subprocess.run([tool, "-fpCe", elf, hex((a & ~1) - app[0] + 0x81000000)], capture_output=True, text=True).stdout.strip()


registers = {}
r = notes["THREAD_REG_INFO"]
p = 8
for _ in range(struct.unpack_from("<I", r, 4)[0]):
    size, tid = struct.unpack_from("<2I", r, p)
    registers[tid] = struct.unpack_from("<16I", r, p + 8)
    p += size
t = notes["THREAD_INFO"]
p = 8
for _ in range(struct.unpack_from("<I", t, 4)[0]):
    size, tid = struct.unpack_from("<2I", t, p)
    reason = struct.unpack_from("<I", t, p + 0x74)[0]
    regs = registers.get(tid)
    print(f"thread {text(t[p + 8:p + 40])} reason 0x{reason:x} pc {where(regs[15]) if regs else ''}")
    if regs and (reason or app[0] <= regs[15] < app[0] + app[1]):
        print("  " + " ".join(f"r{i}={v:08x}" for i, v in enumerate(regs)))
        for name, a in (("pc", regs[15]), ("lr", regs[14])):
            print(f"  {name} {a:08x} {where(a)} {line(a) if app[0] <= a < app[0] + app[1] else ''}")
        stack = read(regs[13], 0x1800)
        shown = 0
        for i in range(0, len(stack) - 3, 4):
            a = struct.unpack_from("<I", stack, i)[0]
            if app[0] <= a < app[0] + app[1] and a & 1 and shown < 40:
                print(f"  sp+{i:x} {a:08x} {line(a)}")
                shown += 1
    p += size
for s in segments[:3]:
    print(f"{s[2]} segment {s[3]} at {s[0]:08x}, {s[1]:x} bytes")
