#!/usr/bin/env python3
"""Seed config/effect_commands.json from the layout table in src/formats/battle_files.c.

Used once, on 2026-11-18, to start the effect-command schema (docs/design/effect-scripts.md);
the JSON has been curated by hand since, so running this again discards that work.
The C table is the authority for widths: every row's layout string ("4h3w...") becomes
the field list, and the field comments above each row (`+0x14 s16 start frame ...`) give
the names, types and array shapes where they line up with the widths. A slot no comment
names keeps a mechanical name (`x14`), as unknown functions keep `fn_<address>`
(decision 0022). After seeding, the JSON is curated by hand; `effects.py check` keeps it
in step with the C table. Run again only to start over:

    python3 tools/effects/seed_schema.py > config/effect_commands.json
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "src/formats/battle_files.c"

sys.path.insert(0, str(Path(__file__).resolve().parent))
import effects  # noqa: E402

ROW = re.compile(r'^\s*\{(\d+),\s*(0x[0-9A-Fa-f]+),\s*(0x[0-9A-Fa-f]+),\s*"([^"]+)",\s*"([^"]+)"\},')
FIELD = re.compile(r'^\s*\*\s+\+0x([0-9A-Fa-f]+)\s+(.*)$')
SCALAR = {"s8": 1, "u8": 1, "s16": 2, "u16": 2, "s32": 4, "u32": 4, "f32": 4}
WIDTH_TYPE = {"b": "u8", "h": "s16", "w": "u32"}
CODE_WORD = re.compile(r"[(/;=]|^->|^\d|^0x|^data|^unread|^battle|^fn|^lbl|^chunk|^read|^via|^OVERWRITTEN|^ptr|^copied|^same|^DOL|^[0-9A-F]{4,8}$|_\w*\d|^\w*_$")
HEADER = [("kind", "s16"), ("slot", "s16"), ("sub", "s16"), ("control", "u16"),
          ("model", "u32"), ("field_0c", "u32")]


def blocks(text):
    """(row, comment lines) for every Layout row."""
    comment = []
    for line in text.splitlines():
        stripped = line.strip()
        if stripped.startswith("/*"):
            comment = []
        if stripped.startswith("*") or stripped.startswith("/*"):
            comment.append(line)
        m = ROW.match(line)
        if m:
            yield m.groups(), comment
            comment = []


def parse_type(rest):
    """(element type, count, element size, remaining words) from a field comment."""
    rest = rest.strip()
    # Stage rows: "h s16 index", "w f32 x", "3b unread", "w void *x".
    m = re.match(r"^(\d*)([bhw])\s+(.*)$", rest)
    if m:
        count = int(m.group(1) or 1)
        width = {"b": 1, "h": 2, "w": 4}[m.group(2)]
        rest = m.group(3)
        t = re.match(r"^(s8|u8|s16|u16|s32|u32|f32)\s+(.*)$", rest)
        if t and SCALAR[t.group(1)] == width:
            return t.group(1), count, width, t.group(2)
        return WIDTH_TYPE[m.group(2)], count, width, rest
    m = re.match(r"^\{\s*s16[ ,a-z;]*s16[ a-z;]*\}\s*\[(\d+)\]\s*(.*)$", rest)
    if m:
        return "keyframe", int(m.group(1)), 4, m.group(2)
    m = re.match(r"^s16\[(\d+)\]\[2\]\s*(.*)$", rest)
    if m:
        return "keyframe", int(m.group(1)), 4, m.group(2)
    m = re.match(r"^(s8|u8|s16|u16|s32|u32|f32)((?:\[(?:0x)?[0-9A-Fa-f]+\])*)[,;]?\s*(.*)$", rest)
    if m:
        dims = re.findall(r"\[((?:0x)?[0-9A-Fa-f]+)\]", m.group(2))
        count = 1
        for d in dims:
            count *= int(d, 0)
        return m.group(1), count, SCALAR[m.group(1)], m.group(3)
    return None


def name_from(words):
    out = []
    for word in words.replace("*", " ").split():
        suffixed = re.match(r"^([a-z]+(?:_[a-z]+)*)_[0-9A-Fa-f]{1,3}[,;]?$", word)
        if suffixed and not out:
            out.append(suffixed.group(1))
            break
        if CODE_WORD.search(word.rstrip(",;.")) or word in ("?", "(", "-"):
            break
        word = re.sub(r"[^A-Za-z0-9+_]", "", word)
        if not word:
            break
        out.append(word.lower().replace("+", "_plus"))
        if len(out) == 4:
            break
    return "_".join(out)


def seed_row(kind, ident, size, label, layout, comment):
    slots = effects.expand_layout(layout)
    assert sum(w for _, w in slots) == size, (label, size)
    named = {}
    pieces = []
    for line in comment:
        m = FIELD.match(line)
        if not m:
            continue
        # Several fields on one line: "+0x14 s16 start1, +0x16 s16 duration1".
        parts = re.split(r"[,;]\s+(?=\+0x[0-9A-Fa-f]+\s)", "+0x" + m.group(1) + " " + m.group(2))
        for part in parts:
            pm = re.match(r"^\+0x([0-9A-Fa-f]+)\s+(.*)$", part)
            if pm:
                pieces.append(pm)
    for m in pieces:
        offset = int(m.group(1), 16)
        parsed = parse_type(m.group(2))
        if parsed is None:
            continue
        ftype, count, width, words = parsed
        named.setdefault(offset, (ftype, count, width, name_from(words)))
    fields = []
    i = 0
    used = set()
    while i < len(slots):
        offset, width = slots[i]
        if kind != 0 and offset < 0x10 and slots[0][1] == 2:
            # The common header (battle_files.c: every type starts with it).
            hname, htype = HEADER[[0, 2, 4, 6, 8, 12].index(offset)]
            fields.append({"at": offset, "name": hname, "type": htype})
            used.add(hname)
            i += 1
            continue
        entry = named.get(offset)
        if entry:
            ftype, count, ewidth, name = entry
            span = []
            j = i
            if ftype == "keyframe":
                need = [(2, 2)] * count
            else:
                need = [(ewidth, 1)] * count
            ok = True
            for w, _ in need:
                if j >= len(slots) or slots[j][1] != w:
                    ok = False
                    break
                if ftype == "keyframe":
                    span.append(slots[j]); j += 1
                    if j >= len(slots) or slots[j][1] != 2:
                        ok = False
                        break
                span.append(slots[j]); j += 1
            if ok:
                if not name or name in used:
                    name = (name + "_" if name else "field_") + "%02x" % offset
                used.add(name)
                field = {"at": offset, "name": name, "type": ftype}
                if count != 1 or ftype == "keyframe":
                    field["count"] = count
                fields.append(field)
                i = j
                continue
        fields.append({"at": offset, "name": "field_%02x" % offset, "type": WIDTH_TYPE["bhw"[[1, 2, 4].index(width)]]})
        i += 1
    for f in fields:
        f["at"] = "0x%X" % f["at"]
    return {"group": kind, "id": ident, "name": label,
            "lua": effects.lua_name(label), "size": "0x%X" % size, "fields": fields}


def main():
    text = SOURCE.read_text()
    commands, stage = [], []
    for (kind, ident, size, label, layout), comment in blocks(text):
        row = seed_row(int(kind), int(ident, 16), int(size, 16), label, layout, comment)
        (stage if row["group"] == 0 else commands).append(row)
    for row in stage:
        row["type"] = row.pop("id")
        del row["group"]
    json.dump({"commands": commands, "stage": stage}, sys.stdout, indent=1)
    print()


if __name__ == "__main__":
    main()
