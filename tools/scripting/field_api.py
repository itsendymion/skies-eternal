#!/usr/bin/env python3
"""The field scripts' Lua API, generated from config/field_script_api.json (decision 0024).

    field_api.py generate   write src/features/scripting/field_api_generated.h and
                            docs/modding/field-api.md
    field_api.py check      fail when either is stale or the table is inconsistent

The table gives every handler of the field-script interpreter (each one in the
`handler_layouts` table of src/formats/script_data.c) the Lua name a converted script
calls it by, and names its operands. The operand layouts themselves stay in
script_data.c, which the port's byte-order conversion walks; this generator copies them
into the header, so the converter, the compiler and the conversion cannot disagree, and
`check` fails when script_data.c changes and the header has not been regenerated.

Which opcode runs which handler is read from the player's main.dol at run time (the
descriptor table lbl_802F7940), never from this file.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "config" / "field_script_api.json"
LAYOUTS = ROOT / "src" / "formats" / "script_data.c"
HEADER = ROOT / "src" / "features" / "scripting" / "field_api_generated.h"
REFERENCE = ROOT / "docs" / "modding" / "field-api.md"

# The handlers the language spells as syntax, not as calls (docs/modding/field-scripts.md).
SPECIALS = {
    "script_cmd_if": "IF",
    "script_cmd_switch": "SWITCH",
    "script_cmd_goto": "GOTO",
    "script_cmd_call": "CALL",
    "script_cmd_return": "RETURN",
    "script_cmd_skip_to_marker": "FRAME",
    "script_cmd_register_payload": "LATER",
    "script_cmd_set_battle_setting": "SET_VAR",
    "script_cmd_set_indexed_byte": "SET_BYTE",
    "script_cmd_set_route_float": "SET_TABLE",
}

# Operand types an X operand may carry: how a plain value there is written.
TYPES = {"": "n", "imm": "i", "object": "o", "flag": "f"}

# Names a command cannot take: Lua's keywords and the language's own words.
RESERVED = set(
    "and break do else elseif end false for function goto if in local nil not or repeat return then true "
    "until while".split()
) | set(
    "go call jump fall_into available later switch default all text var byte tbl flags flag party obj files "
    "none ground unset unset2 rpn imm num float_bits assign op_and op_or op_mul op_div op_mod op_add op_sub "
    "date entry_names require".split()
)

IDENT = re.compile(r"^[a-z_][a-z0-9_]*$|^fn_[0-9A-F]{8}$")


class TableError(Exception):
    pass


def handler_layouts(source: str) -> list[tuple[str, str]]:
    start = source.index("handler_layouts[] = {")
    body = source[start:source.index("};", start)]
    return re.findall(r"\{(\w+), \"([^\"]*)\"\}", body)


def operand_letters(layout: str) -> list[str]:
    """The letters of a layout that a Lua argument stands for (counts are implicit)."""
    if layout in ("#9", "#B") or layout.startswith("!"):
        return []
    if layout == "#A":
        return ["X", "L"]  # the expression, then the list (or `all`)
    return [c for c in layout if c in "XSTRWJ"]


def default_name(handler: str) -> str:
    name = handler
    for prefix in ("script_cmd_", "script_op_", "script_"):
        if handler.startswith(prefix):
            name = handler[len(prefix):]
            break
    return "cmd_" + name if name[0].isdigit() else name


def load():
    data = json.loads(TABLE.read_text())
    layouts = handler_layouts(LAYOUTS.read_text())
    layout_of = dict(layouts)
    rows = data["handlers"]
    seen, names, out = set(), {}, []
    for i, row in enumerate(rows):
        handler = row["handler"]
        where = f"handlers[{i}] ({handler})"
        if handler in seen:
            raise TableError(f"{where}: listed twice")
        seen.add(handler)
        if handler not in layout_of:
            raise TableError(f"{where}: not in the handler_layouts table of {LAYOUTS.relative_to(ROOT)}")
        layout = layout_of[handler]
        special = SPECIALS.get(handler, "")
        lua = row.get("lua", default_name(handler))
        if not IDENT.match(lua):
            raise TableError(f"{where}: {lua!r} is not a lower-case Lua name")
        if lua in RESERVED and not special:
            raise TableError(f"{where}: {lua!r} is a word of the language")
        if lua in names:
            raise TableError(f"{where}: Lua name {lua!r} is also {names[lua]}'s")
        names[lua] = handler
        letters = operand_letters(layout)
        args = row.get("args")
        if args is None:
            args = [f"{c.lower()}{n + 1}" for n, c in enumerate(letters)]
        if len(args) != len(letters):
            raise TableError(f"{where}: {len(args)} arguments named, but the layout {layout!r} has {len(letters)}")
        types = []
        for arg, letter in zip(args, letters):
            name, _, kind = arg.partition(":")
            if not re.fullmatch(r"[a-z_][a-z0-9_]*", name):
                raise TableError(f"{where}: argument {arg!r} is not a Lua name")
            if kind not in TYPES:
                raise TableError(f"{where}: argument {arg!r} has an unknown type (one of {sorted(t for t in TYPES if t)})")
            if kind and letter not in "XL":
                raise TableError(f"{where}: argument {arg!r} is not an expression, so it takes no type")
            types.append(TYPES[kind])
        # One type letter per layout character, in step with the layout string.
        if layout == "#A":
            type_string = "".join(types)
        else:
            it = iter(types)
            type_string = "".join(next(it) if c in "XSTRWJ" else "." for c in layout) if letters else "." * len(layout)
        out.append({
            "handler": handler, "lua": lua, "layout": layout, "types": type_string, "special": special,
            "args": args, "note": row.get("note", ""),
        })
    missing = [h for h, _ in layouts if h not in seen]
    if missing:
        raise TableError(f"handlers without a row: {', '.join(missing)}")
    order = {h: i for i, (h, _) in enumerate(layouts)}
    if [r["handler"] for r in out] != sorted(seen, key=order.get):
        raise TableError(f"rows must follow the order of handler_layouts in {LAYOUTS.relative_to(ROOT)}")
    for handler in SPECIALS:
        if handler not in seen:
            raise TableError(f"{handler} is missing")
    return out


def c_string(text: str) -> str:
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def header(rows) -> str:
    lines = [
        "/* Generated by tools/scripting/field_api.py from config/field_script_api.json and the",
        " * handler_layouts table of src/formats/script_data.c; do not edit. */",
        "",
        "#ifndef SKIES_FIELD_API_GENERATED_H",
        "#define SKIES_FIELD_API_GENERATED_H",
        "",
        "/* X(handler, Lua name, operand layout, operand types, special) for every handler of the",
        " * field-script interpreter: the layout as script_data.c steps over it, one type letter per",
        " * layout character (n number, i immediate, o object, f flag; '.' not an expression),",
        " * and FS_SPECIAL_<special> for the handlers the language spells as syntax. */",
        "#define SKIES_FIELD_API(X) \\",
    ]
    for row in rows:
        special = f"FS_SPECIAL_{row['special']}" if row["special"] else "FS_SPECIAL_NONE"
        lines.append(f"    X({row['handler']}, {c_string(row['lua'])}, {c_string(row['layout'])}, "
                     f"{c_string(row['types'])}, {special}) \\")
    lines.append("")
    lines.append(f"#define SKIES_FIELD_API_COUNT {len(rows)}")
    lines.append("")
    lines.append("#endif")
    return "\n".join(lines) + "\n"


def spelled(row) -> str:
    special = row["special"]
    if special == "IF":
        return "`if E then ... end`, `if not (E) then goto L end`"
    if special == "SWITCH":
        return "`switch(E, tag, L, ..., default, L)`"
    if special == "GOTO":
        return "`goto L`, `jump(F)`"
    if special == "CALL":
        return "`F()`, `go.call(F)`"
    if special == "RETURN":
        return "`return`"
    if special == "FRAME":
        return "`available(E)`, `available()`"
    if special == "LATER":
        return "`later(ticks, function() command end)`"
    if special == "SET_VAR":
        return "`var.x = E`, `set_var(E)`"
    if special == "SET_BYTE":
        return "`byte.bN = E`, `set_byte(E)`"
    if special == "SET_TABLE":
        return "`tbl.tN = E`, `set_table(E)`"
    layout = row["layout"]
    args = [a.split(":")[0] for a in row["args"]]
    if layout.startswith("!"):
        return f"`{row['lua']}()` (never returns)"
    if layout == "#A":
        return f"`{row['lua']}({args[0]}, {args[1]}...)`, `{row['lua']}({args[0]}, all)`"
    group = re.search(r"[NP]\(([^)]*)\)", layout)
    if group:
        fixed = len([c for c in layout[:group.start()] if c in "XSTRWJ"])
        size = len([c for c in group.group(1) if c in "XSTRWJ"])
        head = args[:fixed]
        repeat = args[fixed:fixed + size]
        return f"`{row['lua']}({', '.join(head + ['{' + ', '.join(repeat) + '}...'])})`"
    return f"`{row['lua']}({', '.join(args)})`"


def reference(rows) -> str:
    out = [
        "# Field script API",
        "",
        "Generated by `tools/scripting/field_api.py` from `config/field_script_api.json`; do not edit.",
        "The language itself (entries, `if`, `while`, `goto`, chaining with `go.`, expressions, text",
        "tables) is described in [field-scripts.md](field-scripts.md).",
        "",
        "Every command of the field-script interpreter, by its Lua name. Arguments are",
        "expressions unless the layout says otherwise: a string (`S`, `T`) is a constant",
        "(`files.x`, `text.x`), a message (`R`) is `text.<name>`, a word (`W`) a plain number. A",
        "group in braces repeats; its count is worked out from the arguments. An argument typed",
        "`imm` writes a plain number as an immediate (as the disc's messages do), `object` and",
        "`flag` write theirs as `party.x`/`obj.oN` and `flags.fN`. Names that are still a",
        "handler's port name (`post_type6_tag12`) are the ones not worked out yet.",
        "",
        "| Lua | Layout | Handler | Notes |",
        "| --- | --- | --- | --- |",
    ]
    for row in sorted(rows, key=lambda r: (r["special"] == "", r["lua"])):
        layout = row["layout"] or "(none)"
        out.append(f"| {spelled(row)} | `{layout}` | `{row['handler']}` | {row['note']} |")
    return "\n".join(out) + "\n"


def main(argv: list[str]) -> int:
    if len(argv) != 2 or argv[1] not in ("generate", "check"):
        print(__doc__.strip().splitlines()[2:5], file=sys.stderr)
        return 2
    try:
        rows = load()
    except (TableError, KeyError, ValueError) as error:
        print(f"{TABLE.relative_to(ROOT)}: {error}", file=sys.stderr)
        return 1
    wanted = {HEADER: header(rows), REFERENCE: reference(rows)}
    if argv[1] == "generate":
        for path, text in wanted.items():
            path.write_text(text)
            print(f"wrote {path.relative_to(ROOT)}")
        return 0
    stale = [p for p, text in wanted.items() if not p.exists() or p.read_text() != text]
    for path in stale:
        print(f"{path.relative_to(ROOT)} is stale: run tools/scripting/field_api.py generate", file=sys.stderr)
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
