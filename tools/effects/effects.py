#!/usr/bin/env python3
"""Battle effect scripts (.std) and stage command buffers (.sst): read, dump, survey.

The formats are described in src/formats/battle_files.c (the byte-order converter the
port runs on them) and docs/effect-scripts.md; the design for a moddable form is
docs/design/effect-scripts.md. Field names come from config/effect_commands.json, whose
widths `check` keeps equal to the converter's layout table.

Nothing this tool prints from a disc may be committed: a dump is retail data. Run it on
your own extracted disc:

    effects.py dump  <file.std|file.sst> [--raw]      readable text of one file
    effects.py survey <extracted dir> [--json out]    counts over every file, and the
                                                      byte round trip of each one
    effects.py check                                  the schema agrees with battle_files.c
"""

import argparse
import json
import math
import os
import re
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCHEMA_PATH = Path(os.environ.get("SKIES_EFFECT_SCHEMA", ROOT / "config/effect_commands.json"))
CONVERTER = ROOT / "src/formats/battle_files.c"

WIDTH = {"u8": 1, "s8": 1, "s16": 2, "u16": 2, "s32": 4, "u32": 4, "f32": 4, "keyframe": 4}
LETTER = {1: "b", 2: "h", 4: "w"}
SUBKEY_KINDS = (0x18, 0x1D, 0x1E)  # battle_kind_sub_match: these kinds also match the sub


# --- AKLZ (as tools/textures/pack.py) ----------------------------------------------------


def aklz(data):
    """AKLZ: "AKLZ", magic, version, big-endian unpacked size, then LZSS with flag bytes
    read LSB first (1 = literal), 12-bit offsets into a 4 KB window that starts zeroed
    with its write position at 0xFEE, lengths 3..18. Data without the tag is returned."""
    if data[:4] != b"AKLZ":
        return data
    size = struct.unpack(">I", data[12:16])[0]
    window = bytearray(4096)
    pos = 0xFEE
    out = bytearray()
    i, n = 16, len(data)
    while len(out) < size and i < n:
        flags = data[i]
        i += 1
        for bit in range(8):
            if len(out) >= size or i >= n:
                break
            if flags >> bit & 1:
                byte = data[i]
                i += 1
                out.append(byte)
                window[pos] = byte
                pos = (pos + 1) & 0xFFF
            else:
                low, high = data[i], data[i + 1]
                i += 2
                offset = low | (high & 0xF0) << 4
                for k in range((high & 0xF) + 3):
                    byte = window[(offset + k) & 0xFFF]
                    out.append(byte)
                    window[pos] = byte
                    pos = (pos + 1) & 0xFFF
    return bytes(out)


# --- Layouts and the schema ----------------------------------------------------------------


def expand_layout(layout):
    """[(offset, width)] for a battle_files.c layout string ("4h3w", a count repeats the
    next letter)."""
    out, offset = [], 0
    for count, letter in re.findall(r"(\d*)([bhw])", layout):
        width = {"b": 1, "h": 2, "w": 4}[letter]
        for _ in range(int(count or 1)):
            out.append((offset, width))
            offset += width
    return out


def lua_name(label):
    """The command's identifier: its retail name in lower case, punctuation dropped,
    spaces as underscores, "+" as "_plus", a trailing "-" as "_minus"
    ("MOT PLAY(FP)" -> mot_play_fp, "PUTMODEL-" -> putmodel_minus)."""
    s = label.strip().lower().replace("+", " plus").replace("(", " ").replace(")", " ")
    if s.endswith("-"):
        s = s[:-1] + " minus"
    s = re.sub(r"[^a-z0-9]+", "_", s).strip("_")
    return s


def converter_layouts(text=None):
    """{("command"|"stage", group, id): (size, name, layout)} from battle_files.c."""
    text = text if text is not None else CONVERTER.read_text()
    out = {}
    section = None
    for line in text.splitlines():
        if "command_layouts[]" in line:
            section = "command"
        elif "stage_layouts[]" in line:
            section = "stage"
        m = re.match(r'^\s*\{(\d+),\s*(0x[0-9A-Fa-f]+),\s*(0x[0-9A-Fa-f]+),\s*"([^"]+)",\s*"([^"]+)"\},', line)
        if m and section:
            out[(section, int(m.group(1)), int(m.group(2), 16))] = (int(m.group(3), 16), m.group(4), m.group(5))
    return out


def load_schema(path=SCHEMA_PATH):
    with open(path) as f:
        schema = json.load(f)
    commands = {}
    for row in schema["commands"]:
        commands[(row["group"], row["id"])] = row
    stage = {row["type"]: row for row in schema["stage"]}
    return commands, stage


def format_schema(schema):
    """The schema file's text: one command per header line, one field per line, so a
    curation shows as a one-line diff."""
    def row(r):
        head = ", ".join("%s: %s" % (json.dumps(k), json.dumps(v)) for k, v in r.items() if k != "fields")
        fields = ",\n".join("    " + json.dumps(f) for f in r["fields"])
        return "  {%s, \"fields\": [\n%s\n  ]}" % (head, fields)
    parts = ["{", "\"about\": %s," % json.dumps(schema["about"]),
             "\"constants\": %s," % json.dumps(schema.get("constants", {})), "\"commands\": ["]
    parts.append(",\n".join(row(r) for r in schema["commands"]))
    parts += ["],", "\"stage\": ["]
    parts.append(",\n".join(row(r) for r in schema["stage"]))
    parts += ["],", "\"records\": ["]
    parts.append(",\n".join(row(r) for r in schema.get("records", [])))
    parts += ["]", "}"]
    return "\n".join(parts) + "\n"


LUA_KEYWORDS = set("and break do else elseif end false for function goto if in local nil not "
                   "or repeat return then true until while".split())


def field_slots(fields):
    """[(offset, width)] of a schema field list, keyframes as two halfwords."""
    out = []
    for f in fields:
        at = int(f["at"], 16)
        count = f.get("count", 1)
        if f["type"] == "keyframe":
            for k in range(count):
                out.append((at + 4 * k, 2))
                out.append((at + 4 * k + 2, 2))
        else:
            w = WIDTH[f["type"]]
            for k in range(count):
                out.append((at + w * k, w))
    return out


def check(schema_path=SCHEMA_PATH, converter_text=None):
    """Errors where the schema and the converter's table disagree (an empty list when
    they agree): the same rows, the same sizes, the same widths at the same offsets,
    unique field and command names, and identifiers that are Lua names."""
    errors = []
    layouts = converter_layouts(converter_text)
    commands, stage = load_schema(schema_path)
    seen = set()
    ident = re.compile(r"^[a-z_][a-z0-9_]*$")
    lua_names = set()

    def compare(key, row, label):
        size, name, layout = layouts[key]
        if int(row["size"], 16) != size:
            errors.append("%s: size %s, the converter says 0x%X" % (label, row["size"], size))
        if row["name"] != name:
            errors.append("%s: name %r, the converter says %r" % (label, row["name"], name))
        if field_slots(row["fields"]) != expand_layout(layout):
            errors.append("%s: field widths differ from the converter's %r" % (label, layout))
        names = [f["name"] for f in row["fields"]]
        for n in names:
            if not ident.match(n) or n in LUA_KEYWORDS:
                errors.append("%s: field name %r is not an identifier (or is a Lua keyword)" % (label, n))
        for n in set(names):
            if names.count(n) > 1:
                errors.append("%s: field name %r is used twice" % (label, n))
        if not ident.match(row["lua"]):
            errors.append("%s: lua name %r is not an identifier" % (label, row["lua"]))
        if row["lua"] in lua_names:
            errors.append("%s: lua name %r is used twice" % (label, row["lua"]))
        lua_names.add(row["lua"])

    for (group, ident_), row in sorted(commands.items()):
        key = ("command", group, ident_)
        label = "command %d/0x%02X %s" % (group, ident_, row.get("name"))
        if key not in layouts:
            errors.append("%s: not in the converter's table" % label)
            continue
        seen.add(key)
        compare(key, row, label)
    for type_, row in sorted(stage.items()):
        key = ("stage", 0, type_)
        label = "stage type %d %s" % (type_, row.get("name"))
        if key not in layouts:
            errors.append("%s: not in the converter's table" % label)
            continue
        seen.add(key)
        compare(key, row, label)
    for row in list(commands.values()) + list(stage.values()):
        for f in row["fields"]:
            if f.get("frames") and f["type"] in ("f32", "u32"):
                errors.append("%s.%s: a frame count must be an integer or keyframe field" % (row["lua"], f["name"]))
            if "constants" in f and f["constants"] not in schema_json(schema_path).get("constants", {}):
                errors.append("%s.%s: no constant table %r" % (row["lua"], f["name"], f["constants"]))
    records = schema_json(schema_path).get("records", [])
    m = re.search(r'record_layout\[\] = "([^"]+)"', converter_text if converter_text is not None else CONVERTER.read_text())
    if len(records) != 1 or m is None or field_slots(records[0]["fields"]) != expand_layout(m.group(1)):
        errors.append("records: the action record's fields differ from battle_files.c's record_layout")
    elif [f["name"] for f in records[0]["fields"]] != [f["name"] for f in RECORD_FIELDS]:
        errors.append("records: the action record's fields differ from effects.py's RECORD_FIELDS")
    for key in sorted(set(layouts) - seen):
        errors.append("%s %d/0x%02X %s: in the converter's table, not in the schema" % (key[0], key[1], key[2], layouts[key][1]))
    return errors


# --- The C header ---------------------------------------------------------------------------

GENERATED = ROOT / "src/formats/effect_schema_generated.h"
C_TYPE = {"u8": "SKIES_EFFECT_U8", "s8": "SKIES_EFFECT_S8", "u16": "SKIES_EFFECT_U16",
          "s16": "SKIES_EFFECT_S16", "u32": "SKIES_EFFECT_U32", "s32": "SKIES_EFFECT_S32",
          "f32": "SKIES_EFFECT_F32", "keyframe": "SKIES_EFFECT_KEYFRAME"}


def is_hex(f):
    """Whether the converter writes a field in hex: the flag words."""
    return f.get("hex", False) or (f["type"] in ("u32", "u16") and
                                   (f["name"] in ("flags", "options", "mask") or "flag" in f["name"]))


def generate_header(schema):
    """src/formats/effect_schema_generated.h's text: the schema as C tables for the
    converter and compiler (src/formats/effect_script.c)."""
    lines = ["/*",
             " * Generated by tools/effects/effects.py generate from config/effect_commands.json; do not",
             " * edit. The battle effect commands (.std) and stage commands (.sst): each type's retail",
             " * size and its fields' names, offsets and types (docs/effect-scripts.md). Included only",
             " * by src/formats/effect_script.c.",
             " */", "",
             "#ifndef SKIES_EFFECT_SCHEMA_GENERATED_H", "#define SKIES_EFFECT_SCHEMA_GENERATED_H", "",
             "/* {name, offset, type, count, flags}, each type's fields in a run. */",
             "static const SkiesEffectField skies_effect_fields[] = {"]
    types = {"commands": [], "stage": []}
    index = 0
    types["records"] = []
    for section in ("commands", "stage", "records"):
        for r in schema.get(section, []):
            first = index
            for f in r["fields"]:
                flags = []
                if f.get("frames"):
                    flags.append("SKIES_EFFECT_FRAMES")
                if is_hex(f):
                    flags.append("SKIES_EFFECT_HEX")
                if f.get("constants") == "control":
                    flags.append("SKIES_EFFECT_CONTROL")
                lines.append("    {\"%s\", 0x%X, %s, %d, %s}," % (f["name"], int(f["at"], 16), C_TYPE[f["type"]],
                                                              f.get("count", 1), " | ".join(flags) or "0"))
                index += 1
            types[section].append((r.get("group", 0), r.get("id", r.get("type")), r["name"], r["lua"],
                                   int(r["size"], 16), first, index - first))
    lines += ["};", "", "#define SKIES_EFFECT_FIELD_COUNT %d" % index, ""]
    for section, label in (("commands", "command"), ("stage", "stage")):
        lines.append("/* {group, id (stage: type), retail name, Lua name, size, first field, fields} */")
        lines.append("static const SkiesEffectType skies_effect_%s_types[] = {" % label)
        for g, i, name, lua, size, first, count in types[section]:
            lines.append("    {%d, 0x%02X, \"%s\", \"%s\", 0x%X, %d, %d}," % (g, i, name, lua, size, first, count))
        lines += ["};", "", "#define SKIES_EFFECT_%s_TYPE_COUNT %d" % (label.upper(), len(types[section])), ""]
    g, i, name, lua, size, first, count = types["records"][0]
    lines.append("/* A character's action record (the %s.STD tables). */")
    lines.append("static const SkiesEffectType skies_effect_record_type = {0, 0, \"%s\", \"%s\", 0x%X, %d, %d};" % (name, lua, size, first, count))
    lines.append("")
    lines.append("/* The named bits of a command's control halfword (control.<name>). */")
    lines.append("static const SkiesEffectConstant skies_effect_control_constants[] = {")
    for name, value in schema.get("constants", {}).get("control", {}).items():
        lines.append("    {\"%s\", %s}," % (name, value))
    lines += ["};", "", "#define SKIES_EFFECT_CONTROL_BIT_COUNT %d" % len(schema.get("constants", {}).get("control", {})),
              "", "#endif"]
    return "\n".join(lines) + "\n"


def schema_json(path=SCHEMA_PATH):
    with open(path) as f:
        return json.load(f)


# --- Values ---------------------------------------------------------------------------------


def be(fmt, data, offset):
    return struct.unpack_from(">" + fmt, data, offset)[0]


FMT = {"u8": "B", "s8": "b", "s16": "h", "u16": "H", "s32": "i", "u32": "I", "f32": "I"}


def f32_text(bits):
    """A float's shortest decimal text that reads back to the same bits (as Lua or C would
    round it to a float); the raw bits as `bits(0x...)` when it is not an ordinary
    number (NaN, infinity, a denormal), so that the text always converts back exactly."""
    value = struct.unpack(">f", struct.pack(">I", bits))[0]
    exponent = bits >> 23 & 0xFF
    if exponent == 0xFF or (exponent == 0 and bits & 0x7FFFFF):
        return "bits(0x%08X)" % bits
    for digits in range(1, 10):
        text = "%.*g" % (digits, value)
        if struct.unpack(">I", struct.pack(">f", float(text)))[0] == bits:
            if "e" in text and 1e-4 <= abs(value) < 1e15:
                text = repr(float(text))
            if "e" not in text and "." not in text:
                text += ".0"
            return text
    return "bits(0x%08X)" % bits


def f32_from_text(text):
    """The bits f32_text's output stands for."""
    m = re.match(r"^bits\((0x[0-9A-Fa-f]+)\)$", text)
    if m:
        return int(m.group(1), 16)
    return struct.unpack(">I", struct.pack(">f", float(text)))[0]


def read_fields(data, base, fields):
    """[(field, value)] for a payload at `base`; a value is an int, a float's bits (int)
    for f32, or a list for an array (keyframes as (value, duration) pairs)."""
    out = []
    for f in fields:
        at = base + int(f["at"], 16)
        count = f.get("count", 1)
        if f["type"] == "keyframe":
            value = [(be("h", data, at + 4 * k), be("h", data, at + 4 * k + 2)) for k in range(count)]
        else:
            w = WIDTH[f["type"]]
            items = [be(FMT[f["type"]], data, at + w * k) for k in range(count)]
            value = items if "count" in f else items[0]
        out.append((f, value))
    return out


def write_fields(values, size):
    """The payload's bytes from read_fields' output."""
    out = bytearray(size)
    for f, value in values:
        at = int(f["at"], 16)
        if f["type"] == "keyframe":
            for k, (v, d) in enumerate(value):
                struct.pack_into(">hh", out, at + 4 * k, v, d)
        else:
            w = WIDTH[f["type"]]
            items = value if "count" in f else [value]
            for k, item in enumerate(items):
                struct.pack_into(">" + FMT[f["type"]], out, at + w * k, item)
    return bytes(out)


def payload_from(row, values):
    """A payload's bytes from {field name: value} (f32 values as Python floats, arrays as
    lists, keyframes as (value, duration) pairs); fields left out are zero. Unknown
    names are an error, as a mod's misspelt field must be."""
    by_name = {f["name"]: f for f in row["fields"]}
    out = []
    for name in values:
        if name not in by_name:
            raise KeyError("%s has no field %r" % (row["name"], name))
    for f in row["fields"]:
        count = f.get("count", 1)
        value = values.get(f["name"])
        if f["type"] == "keyframe":
            pairs = list(value or [])
            value = pairs + [(0, 0)] * (count - len(pairs))
        else:
            items = value if isinstance(value, (list, tuple)) else [value if value is not None else 0]
            items = list(items) + [0] * (count - len(items))
            if f["type"] == "f32":
                items = [x if isinstance(x, int) and not isinstance(x, bool) and f.get("bits") else
                         struct.unpack(">I", struct.pack(">f", float(x)))[0] for x in items]
            value = items if "count" in f else items[0]
        out.append((f, value))
    return write_fields(out, int(row["size"], 16))


def value_text(f, value):
    t = f["type"]
    if t == "keyframe":
        used = [p for p in value if p != (0, 0)]
        last = max((k for k, p in enumerate(value) if p != (0, 0)), default=-1)
        return "{" + ", ".join("{%d, %d}" % p for p in value[:last + 1]) + "}" if used else "{}"
    if isinstance(value, list):
        while len(value) > 1 and value[-1] == 0 and t != "f32":
            value = value[:-1]
        return "{" + ", ".join(scalar_text(f, v) for v in value) + "}"
    return scalar_text(f, value)


def scalar_text(f, v):
    t = f["type"]
    if t == "f32":
        return f32_text(v)
    if t in ("u32", "u16") and (f["name"] in ("flags", "options", "mask") or "flag" in f["name"]):
        return "0x%X" % v
    return str(v)


# --- File kinds -----------------------------------------------------------------------------


class FormatError(Exception):
    pass


def classify(data, name=""):
    """'resource' (a command table: "%s0.STD", common.std, damage.std), 'records' (a
    character's action records, "%s.STD"), 'archive' (.sst/.sml/.mlk), or None."""
    lower = name.lower()
    if lower.endswith((".sst", ".sml", ".mlk")):
        return "archive"
    if len(data) >= 0x10:
        h0, h1 = be("h", data, 0), be("h", data, 2)
        count = be("I", data, 8)
        if h0 == 0 and h1 == 1 and 0x10 + 0x18 * count == len(data):
            return "records"
        if h1 == 4 and be("I", data, 12) + 0x10 <= len(data) + 0x10:
            return "resource"
        if h0 == 0 and h1 == 1:
            return "records"
    return None


def parse_resource(data, commands):
    """The command table: header, then 0x10-byte entries through one with a negative id,
    then each entry's payload at its offset (from the first entry). Returns a dict with
    the header words, the commands in file order and any bytes not covered."""
    if len(data) < 0x10:
        raise FormatError("shorter than the header")
    header = struct.unpack_from(">hhIII", data, 0)
    entries = []
    pos = 0x10
    while True:
        if pos + 0x10 > len(data):
            raise FormatError("no terminator entry")
        ident, group, word4, size, offset = struct.unpack_from(">hhIiI", data, pos)
        entries.append((ident, group, word4, size, offset))
        pos += 0x10
        if ident < 0:
            break
    covered = bytearray(len(data))
    for k in range(pos):
        covered[k] = 1
    out = []
    for index, (ident, group, word4, size, offset) in enumerate(entries[:-1]):
        at = 0x10 + offset
        row = commands.get((group, ident))
        if at + size > len(data):
            raise FormatError("entry %d's payload runs past the file" % index)
        for k in range(at, at + size):
            if covered[k] == 2:
                raise FormatError("entry %d's payload overlaps another" % index)
            covered[k] = 2
        values = None
        if row is not None and int(row["size"], 16) == size:
            values = read_fields(data, at, row["fields"])
        out.append({"index": index, "group": group, "id": ident, "word4": word4,
                    "size": size, "offset": offset, "row": row, "values": values,
                    "raw": data[at:at + size]})
    uncovered = [k for k in range(len(data)) if not covered[k]]
    return {"header": header, "commands": out, "terminator": entries[-1],
            "entries_end": pos, "uncovered": uncovered}


def scenes(parsed):
    """Runs of consecutive commands with one key (payload kind +0x00 and sub +0x04, the
    sub counting only for kinds 0x18, 0x1D and 0x1E), as battle_match_build_tree splits
    the table: [(kind, sub or None, [commands])]."""
    runs = []
    for c in parsed["commands"]:
        kind, sub = be("h", c["raw"], 0), be("h", c["raw"], 4)
        key = (kind, sub if kind in SUBKEY_KINDS else None)
        if runs and runs[-1][0] == key:
            runs[-1][1].append(c)
        else:
            runs.append((key, [c]))
    return [(k[0], k[1], cs) for k, cs in runs]


def read_mask(parsed):
    """The byte offsets of a command table the game reads: the header, the entries and
    every payload. The bytes between payloads (each payload starts 8-aligned, and the
    4-byte pads after the 0x...4-sized ones hold leftovers of the tool that wrote the
    files) are read by no unit: the loaders copy `size` bytes from each offset."""
    mask = set(range(parsed["entries_end"]))
    for c in parsed["commands"]:
        mask.update(range(0x10 + c["offset"], 0x10 + c["offset"] + c["size"]))
    return mask


def same_reads(parsed, a, b):
    """Whether two command tables agree in every byte the game reads. Bytes past the size
    the header declares are not compared (two files on the disc carry 48 more, unread)."""
    declared = 0x10 + parsed["header"][4]
    return (len(a) >= declared and len(b) >= declared
            and all(a[k] == b[k] for k in read_mask(parsed)))


def rebuild_resource(parsed):
    """The file's bytes from parse_resource's output, payloads from their fields (or
    raw bytes for an unknown type), at their recorded offsets."""
    end = parsed["entries_end"]
    size = end
    for c in parsed["commands"]:
        size = max(size, 0x10 + c["offset"] + c["size"])
    size = max(size, 0x10 + parsed["header"][4])
    out = bytearray(size)
    struct.pack_into(">hhIII", out, 0, *parsed["header"])
    pos = 0x10
    for c in parsed["commands"]:
        struct.pack_into(">hhIiI", out, pos, c["id"], c["group"], c["word4"], c["size"], c["offset"])
        pos += 0x10
        at = 0x10 + c["offset"]
        body = write_fields(c["values"], c["size"]) if c["values"] is not None else c["raw"]
        out[at:at + c["size"]] = body
    struct.pack_into(">hhIiI", out, pos, *parsed["terminator"])
    return bytes(out)


RECORD_FIELDS = [
    {"at": "0x0", "name": "action", "type": "s16"},
    {"at": "0x2", "name": "type", "type": "s16"},
    {"at": "0x4", "name": "slot", "type": "s16"},
    {"at": "0x6", "name": "motion", "type": "s16"},
    {"at": "0x8", "name": "flags", "type": "u32"},
    {"at": "0xC", "name": "value", "type": "s16"},
    {"at": "0xE", "name": "height", "type": "s16"},
    {"at": "0x10", "name": "speed", "type": "f32"},
    {"at": "0x14", "name": "blend", "type": "f32"},
]


def parse_records(data):
    count = be("I", data, 8)
    if 0x10 + 0x18 * count > len(data):
        raise FormatError("%d records do not fit" % count)
    records = [read_fields(data, 0x10 + 0x18 * k, RECORD_FIELDS) for k in range(count)]
    return {"header": struct.unpack_from(">hhIII", data, 0), "records": records,
            "tail": data[0x10 + 0x18 * count:]}


def parse_archive(data):
    if len(data) < 8:
        raise FormatError("shorter than the archive header")
    h0, h1, count, h3 = struct.unpack_from(">hhhh", data, 0)
    if count < 0 or 8 + 0x10 * count > len(data):
        raise FormatError("archive count %d does not fit (a little-endian header?)" % count)
    entries = []
    for k in range(count):
        key, offset, size, pad = struct.unpack_from(">iIII", data, 8 + 0x10 * k)
        if offset + size > len(data):
            raise FormatError("archive entry %d runs past the file" % k)
        entries.append({"key": key, "offset": offset, "size": size, "pad": pad,
                        "data": data[offset:offset + size]})
    return {"header": (h0, h1, count, h3), "entries": entries}


def parse_stage_buffer(data, stage, first_entry):
    """A stage command buffer: u32 count, count + 1 records of 0x10 bytes (the last
    {-1, ...}), the payloads back to back sized by type, and in an archive's first
    entry the 81 or 87 board bytes."""
    count = be("I", data, 0)
    records = []
    pos = 4
    for k in range(count + 1):
        if pos + 0x10 > len(data):
            raise FormatError("stage record %d runs past the entry" % k)
        records.append(struct.unpack_from(">hhIII", data, pos))
        pos += 0x10
    commands = []
    for k, (type_, group, w4, w8, wC) in enumerate(records[:-1]):
        row = stage.get(type_)
        if row is None:
            raise FormatError("stage record %d has unknown type %d" % (k, type_))
        size = int(row["size"], 16)
        available = len(data) - pos
        body = data[pos:pos + size]
        if len(body) < size:
            body = body + bytes(size - len(body))  # 41 type-8 payloads end 2 bytes early
        values = read_fields(body, 0, row["fields"])
        commands.append({"type": type_, "group": group, "words": (w4, w8, wC), "row": row,
                         "values": values, "short": max(0, size - available)})
        pos += min(size, available)
    return {"count": count, "records": records, "commands": commands,
            "tail": data[pos:]}


# --- Text ------------------------------------------------------------------------------------


def kind_text(kind, sub):
    return "kind 0x%02X" % kind + (" sub %d" % sub if sub is not None else "")


def dump_resource(parsed, out, raw=False):
    p = parsed
    out.write("-- command table: %d commands, %d scenes\n" % (len(p["commands"]), len(scenes(p))))
    for kind, sub, cs in scenes(p):
        out.write("\nscene { %s }  -- %d commands\n" % (kind_text(kind, sub), len(cs)))
        for c in cs:
            row = c["row"]
            label = row["lua"] if row else "unknown_%d_%02x" % (c["group"], c["id"])
            if c["values"] is None:
                out.write("  %s  -- %d bytes, no layout: %s\n" % (label, c["size"], c["raw"].hex()))
                continue
            parts = []
            for f, v in c["values"]:
                if f["name"] in ("kind", "sub"):
                    continue
                if not raw and is_zero(v) and f["name"] not in ("slot", "start"):
                    continue
                parts.append("%s = %s" % (f["name"], value_text(f, v)))
            out.write("  %s { %s }\n" % (label, ", ".join(parts)))
    if p["uncovered"]:
        out.write("\n-- %d bytes no entry covers\n" % len(p["uncovered"]))


def is_zero(v):
    if isinstance(v, list):
        return all(is_zero(x) for x in v)
    if isinstance(v, tuple):
        return all(x == 0 for x in v)
    return v == 0


def dump_records(parsed, out):
    out.write("-- action records: %d\n" % len(parsed["records"]))
    for values in parsed["records"]:
        out.write("  record { %s }\n" % ", ".join("%s = %s" % (f["name"], value_text(f, v)) for f, v in values))


def dump_stage(archive, stage, out, raw=False):
    out.write("-- stage archive: %d entries\n" % len(archive["entries"]))
    for k, e in enumerate(archive["entries"]):
        buf = parse_stage_buffer(e["data"], stage, k == 0)
        out.write("\nentry { key = 0x%X }  -- %d commands\n" % (e["key"], len(buf["commands"])))
        for c in buf["commands"]:
            parts = ["%s = %s" % (f["name"], value_text(f, v)) for f, v in c["values"]
                     if raw or not is_zero(v) or f["name"] == "index"]
            out.write("  %s { %s }\n" % (c["row"]["lua"], ", ".join(parts)))
        if buf["tail"]:
            out.write("  -- %d bytes after the commands%s\n" % (len(buf["tail"]), " (the board's cell kinds)" if k == 0 else ""))


def command_dump(args):
    commands, stage = load_schema()
    data = aklz(Path(args.file).read_bytes())
    kind = classify(data, args.file)
    out = sys.stdout
    out.write("-- %s (%d bytes unpacked)\n" % (args.file, len(data)))
    if kind == "resource":
        dump_resource(parse_resource(data, commands), out, args.raw)
    elif kind == "records":
        dump_records(parse_records(data), out)
    elif kind == "archive" and args.file.lower().endswith(".sst"):
        dump_stage(parse_archive(data), stage, out, args.raw)
    else:
        sys.exit("%s: not a command table, record table or stage archive" % args.file)


# --- Survey -----------------------------------------------------------------------------------


def survey(root, commands, stage):
    """Counts over every .std and .sst under `root` (no values), and the byte round trip
    of every command table and stage buffer."""
    stats = {
        "files": Counter(), "errors": [], "roundtrip_failures": [],
        "commands": Counter(), "commands_files": defaultdict(set), "kinds": Counter(),
        "scenes": 0, "scene_sizes": Counter(), "subs_per_kind": defaultdict(set),
        "stage_types": Counter(), "stage_entries": 0, "stage_short": 0,
        "unknown_payloads": Counter(), "records": 0, "record_actions": Counter(),
        "field_values": defaultdict(Counter), "slots": Counter(),
        "start_frames": [], "uncovered": 0, "tables_with_nonzero_pads": 0,
    }
    paths = []
    for dirpath, _, filenames in os.walk(root):
        for name in filenames:
            if name.lower().endswith((".std", ".sst")):
                paths.append(os.path.join(dirpath, name))
    seen_bytes = {}
    for path in sorted(paths):
        raw = Path(path).read_bytes()
        rel = os.path.relpath(path, root)
        if raw in seen_bytes:
            stats["files"]["duplicate of another path"] += 1
            continue
        seen_bytes[raw] = rel
        try:
            data = aklz(raw)
            kind = classify(data, path)
            stats["files"][kind or "unrecognised"] += 1
            if kind == "resource":
                p = parse_resource(data, commands)
                rebuilt = rebuild_resource(p)
                if not same_reads(p, rebuilt, data):
                    stats["roundtrip_failures"].append(rel)
                if rebuilt != data:
                    stats["tables_with_nonzero_pads"] += 1
                stats["uncovered"] += len(p["uncovered"])
                for kind_, sub, cs in scenes(p):
                    stats["scenes"] += 1
                    stats["scene_sizes"][len(cs)] += 1
                    stats["kinds"][kind_] += 1
                    if sub is not None:
                        stats["subs_per_kind"][kind_].add(sub)
                    for c in cs:
                        label = c["row"]["name"] if c["row"] else "unknown %d/0x%02X" % (c["group"], c["id"])
                        stats["commands"][label] += 1
                        stats["commands_files"][label].add(rel)
                        if c["values"] is None:
                            stats["unknown_payloads"][label] += 1
                            continue
                        stats["slots"][be("h", c["raw"], 2)] += 1
                        for f, v in c["values"]:
                            if f["name"] == "start" and not isinstance(v, list):
                                stats["start_frames"].append(v)
            elif kind == "records":
                r = parse_records(data)
                stats["records"] += len(r["records"])
                rebuilt = struct.pack(">hhIII", *r["header"]) + b"".join(
                    write_fields(values, 0x18) for values in r["records"]) + r["tail"]
                if rebuilt != data:
                    stats["roundtrip_failures"].append(rel)
                for values in r["records"]:
                    stats["record_actions"][values[0][1]] += 1
            elif kind == "archive":
                a = parse_archive(data)
                for k, e in enumerate(a["entries"]):
                    buf = parse_stage_buffer(e["data"], stage, k == 0)
                    stats["stage_entries"] += 1
                    for c in buf["commands"]:
                        stats["stage_types"][c["row"]["name"]] += 1
                        stats["stage_short"] += 1 if c["short"] else 0
                    # Whole-entry round trip: records, payloads, tail.
                    out = bytearray(struct.pack(">I", buf["count"]))
                    for rec in buf["records"]:
                        out += struct.pack(">hhIII", *rec)
                    for c in buf["commands"]:
                        body = write_fields(c["values"], int(c["row"]["size"], 16))
                        out += body[:len(body) - c["short"]]
                    out += buf["tail"]
                    if bytes(out) != e["data"]:
                        stats["roundtrip_failures"].append("%s entry %d" % (rel, k))
        except (FormatError, struct.error) as error:
            stats["errors"].append("%s: %s" % (rel, error))
    return stats


def command_survey(args):
    commands, stage = load_schema()
    s = survey(args.extracted, commands, stage)
    out = {
        "files": dict(s["files"]),
        "errors": s["errors"],
        "roundtrip_failures": s["roundtrip_failures"],
        "uncovered_bytes": s["uncovered"],
        "tables_with_nonzero_pads": s["tables_with_nonzero_pads"],
        "scenes": s["scenes"],
        "scene_sizes": dict(sorted(s["scene_sizes"].items())),
        "kinds": {"0x%02X" % k: v for k, v in sorted(s["kinds"].items())},
        "subs_per_kind": {"0x%02X" % k: len(v) for k, v in sorted(s["subs_per_kind"].items())},
        "commands": {k: [v, len(s["commands_files"][k])] for k, v in s["commands"].most_common()},
        "unknown_payloads": dict(s["unknown_payloads"]),
        "slots": dict(sorted(s["slots"].items())),
        "start_frames": {"count": len(s["start_frames"]),
                         "max": max(s["start_frames"], default=None),
                         "min": min(s["start_frames"], default=None)},
        "records": s["records"],
        "record_actions": len(s["record_actions"]),
        "stage_entries": s["stage_entries"],
        "stage_types": dict(s["stage_types"]),
        "stage_short_payloads": s["stage_short"],
    }
    text = json.dumps(out, indent=1)
    if args.json:
        Path(args.json).write_text(text + "\n")
    print(text)


def command_check(args):
    errors = check()
    if GENERATED.exists() and GENERATED.read_text() != generate_header(schema_json()):
        errors.append("%s is stale: run tools/effects/effects.py generate" % GENERATED.relative_to(ROOT))
    for e in errors:
        print(e)
    if errors:
        sys.exit("effects.py check: %d errors" % len(errors))
    commands, stage = load_schema()
    named = sum(1 for r in list(commands.values()) + list(stage.values())
                for f in r["fields"] if not re.match(r"^field_[0-9a-f]+$", f["name"]))
    total = sum(len(r["fields"]) for r in list(commands.values()) + list(stage.values()))
    print("effect command schema agrees with battle_files.c: %d commands, %d stage types, "
          "%d of %d fields named" % (len(commands), len(stage), named, total))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("dump")
    p.add_argument("file")
    p.add_argument("--raw", action="store_true", help="print zero fields too")
    p.set_defaults(func=command_dump)
    p = sub.add_parser("survey")
    p.add_argument("extracted")
    p.add_argument("--json")
    p.set_defaults(func=command_survey)
    p = sub.add_parser("generate", help="write src/formats/effect_schema_generated.h")
    p.set_defaults(func=lambda args: GENERATED.write_text(generate_header(schema_json())))
    p = sub.add_parser("check")
    p.set_defaults(func=command_check)
    args = parser.parse_args(argv)
    args.func(args)


if __name__ == "__main__":
    main()
