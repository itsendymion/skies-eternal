#!/usr/bin/env python3
"""Merge the per-function views of a task's slot 0 into the task header (decision 0035).

The decomp wrote each function with its own view of every record it touches. A task
whose slot 0 holds a payload pointer (retail +0x24) was viewed hundreds of times as

    typedef struct Fn801786C0Node {
        u8 pad_00[0x24];
        Fn801786C0Payload *payload_24;
    } Fn801786C0Node;

which on the host puts the pointer at +0x28, where the host task header SkiesTask
(src/game/include/task.h, decision 0009) has slot 0. This replaces each such view with
the header: a read `node->payload_24` becomes `((Fn801786C0Payload *)TASK_SLOT0(node))`,
a store `node->payload_24 = p` becomes `TASK_SLOT0(node) = p`, the view's remaining uses
(casts, declarations) name SkiesTask, and the view's typedef goes. A view the tool cannot
rewrite cleanly (its member taken by address, incremented, read through `.`, reached in
a macro's body, or its size taken) is left as it is and listed.

    python3 tools/port/taskviews.py [--build build/units-only] [--dry-run] [--only TAG,...] SOURCE...

It works on sources the build compiles, through libclang; prove the result with
`samecode.py --asm`, where a field is its offset (decision 0035: one shared type per
record, a commit of its own, before the fields get names).
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SLOT_OFFSET_BITS = 0x28 * 8
CHAR_KINDS = ("CHAR_S", "SCHAR", "UCHAR", "CHAR_U")


def compile_args(build: Path, source: Path) -> list[str]:
    for entry in json.loads((build / "compile_commands.json").read_text(encoding="utf-8")):
        if Path(entry["file"]).resolve() == source.resolve():
            args = entry.get("arguments") or shlex.split(entry["command"])
            out, skip = [], False
            for arg in args[1:]:
                if skip:
                    skip = False
                    continue
                if arg in ("-o", "-c"):
                    skip = arg == "-o"
                    continue
                if arg == entry["file"]:
                    continue
                out.append(arg)
            return out
    raise SystemExit(f"taskviews: {source} is not in {build}/compile_commands.json")


def slot_views(ci, tu, path: str) -> dict:
    """{field cursor hash: view} for the views of slot 0 the source itself defines."""
    views = {}
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind != ci.CursorKind.STRUCT_DECL or not cursor.is_definition():
            continue
        if cursor.location.file is None or Path(cursor.location.file.name).resolve() != Path(path).resolve():
            continue
        fields = [field for field in cursor.get_children() if field.kind == ci.CursorKind.FIELD_DECL]
        if len(fields) != 2:
            continue
        pad, slot = fields
        pad_type = pad.type.get_canonical()
        if (pad_type.kind != ci.TypeKind.CONSTANTARRAY or pad_type.element_count != 0x24
                or pad_type.element_type.get_canonical().kind.name not in CHAR_KINDS):
            continue
        if slot.type.get_canonical().kind != ci.TypeKind.POINTER or cursor.type.get_offset(slot.spelling) \
                != SLOT_OFFSET_BITS:
            continue
        name = cursor.spelling
        views[slot.hash] = {"tag": name, "field": slot.spelling, "type": slot.type.spelling,
                            "struct": cursor, "uses": [], "problems": []}
    return views


def typedef_extent(text: str, tag: str) -> tuple[int, int] | None:
    """The whole `typedef struct TAG { ... } TAG;` statement, with the line it ends."""
    match = re.search(r"^typedef struct %s \{[^{}]*\} %s;[ \t]*\n(?:[ \t]*\n)?" % (re.escape(tag), re.escape(tag)),
                      text, re.MULTILINE)
    return (match.start(), match.end()) if match else None


def rewrite(source: Path, build: Path, dry_run: bool, only: set[str] | None = None) -> tuple[list[str], list[str]]:
    import clang.cindex as ci

    text = source.read_text(encoding="utf-8")
    data = text.encode("utf-8")
    tu = ci.Index.create().parse(str(source), args=compile_args(build, source))
    views = slot_views(ci, tu, str(source))
    if only is not None:
        views = {key: view for key, view in views.items() if view["tag"] in only}
    if not views:
        return [], []

    def walk(cursor):
        children = list(cursor.get_children())
        for index, child in enumerate(children):
            if child.kind == ci.CursorKind.MEMBER_REF_EXPR and child.referenced is not None \
                    and child.referenced.hash in views:
                view = views[child.referenced.hash]
                start, end = child.extent.start, child.extent.end
                if start.file is None or Path(start.file.name).resolve() != source.resolve():
                    view["problems"].append(f"line {start.line}: reached in a header or macro")
                else:
                    base = next(iter(child.get_children()), None)
                    # A store: the left side of an assignment, nothing between it and the `=`.
                    store = (cursor.kind == ci.CursorKind.BINARY_OPERATOR and index == 0
                             and re.match(rb"\s*=(?!=)", data[end.offset:end.offset + 4]) is not None)
                    view["uses"].append((start.offset, end.offset, base, child, store))
            walk(child)
    walk(tu.cursor)

    edits = []
    for view in views.values():
        for start, end, base, cursor, store in view["uses"]:
            whole = data[start:end].decode("utf-8")
            if base is None or base.extent.start.offset != start:
                view["problems"].append(f"line {cursor.location.line}: no base expression")
                continue
            base_text = data[base.extent.start.offset:base.extent.end.offset].decode("utf-8")
            tail = whole[len(base_text):]
            if not re.fullmatch(r"\s*->\s*%s" % re.escape(view["field"]), tail):
                view["problems"].append(f"line {cursor.location.line}: `{whole}` is not base->{view['field']}")
                continue
            before = data[max(0, start - 3):start].decode("utf-8", "replace")
            after = data[end:end + 3].decode("utf-8", "replace")
            if re.search(r"(?<!&)&\s*$", before) or re.search(r"(\+\+|--)\s*$", before) or \
                    re.match(r"\s*(\+\+|--|[-+*/%&|^]=|<<=|>>=)", after):
                view["problems"].append(f"line {cursor.location.line}: `{whole}` is taken by address or changed in place")
                continue
            template = "TASK_SLOT0({base})" if store else f"(({view['type']})TASK_SLOT0({{base}}))"
            edits.append((start, end, base.extent.start.offset, base.extent.end.offset, template, view["tag"]))
    converted, left = [], []
    for view in views.values():
        tag = view["tag"]
        if re.search(r"sizeof\s*\(\s*(struct\s+)?%s\b" % re.escape(tag), text):
            view["problems"].append("its size is taken")
        if view["problems"]:
            left.append(f"{source.relative_to(ROOT)}: {tag} left as it is: " + "; ".join(view["problems"][:3]))
        else:
            converted.append(tag)
    # A slot read may sit inside another's base (`a->payload_24->inner_24`): each edit's
    # base is rendered with the edits inside it applied.
    edits = sorted([edit for edit in edits if edit[5] in converted], key=lambda edit: (edit[0], -edit[1]))

    def bare(expression: str) -> str:
        """`(x)` as `x` when the parentheses enclose the whole expression (a macro argument needs none)."""
        if expression.startswith("(") and expression.endswith(")"):
            depth = 0
            for position, char in enumerate(expression):
                depth += {"(": 1, ")": -1}.get(char, 0)
                if depth == 0 and position < len(expression) - 1:
                    return expression
            return expression[1:-1]
        return expression

    def render(start: int, end: int, skip=None) -> bytes:
        out, at = [], start
        for edit in edits:
            if edit is skip or edit[0] < at or edit[1] > end:
                continue
            out.append(data[at:edit[0]])
            out.append(edit[4].format(base=bare(render(edit[2], edit[3]).decode("utf-8"))).encode("utf-8"))
            at = edit[1]
        out.append(data[at:end])
        return b"".join(out)
    data = render(0, len(data))
    text = data.decode("utf-8")
    fields = {view["tag"]: view["field"] for view in views.values()}
    for tag in converted:
        # An assertion that the view's pointer is slot 0 has nothing left to check.
        text = re.sub(r"^_Static_assert\(\s*__builtin_offsetof\(\s*%s\s*,\s*%s\s*\)[^;]*?\);[ \t]*\n"
                      % (re.escape(tag), re.escape(fields[tag])), "", text, flags=re.MULTILINE | re.DOTALL)
        extent = typedef_extent(text, tag)
        if extent is None:
            left.append(f"{source.relative_to(ROOT)}: {tag}: its typedef is not `typedef struct {tag} {{...}} {tag};`")
            continue
        text = text[:extent[0]] + text[extent[1]:]
        text = re.sub(r"\b(?:struct\s+)?%s\b" % re.escape(tag), "SkiesTask", text)
    if converted and not any(c.spelling == "SkiesTask" and c.kind == ci.CursorKind.STRUCT_DECL
                             for c in tu.cursor.get_children()):
        # The task header is not in view yet: include it after the source's last include.
        includes = list(re.finditer(r"^#include .*\n", text, re.MULTILINE))
        at = includes[-1].end() if includes else 0
        text = text[:at] + '#include "task.h"\n' + text[at:]
    if not dry_run and converted:
        source.write_text(text, encoding="utf-8")
    return converted, left


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sources", nargs="+", type=Path)
    parser.add_argument("--build", type=Path, default=ROOT / "build/units-only")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--only", help="TAG[,TAG...]: rewrite these views alone (the ones shown to be tasks)")
    args = parser.parse_args()
    only = set(args.only.split(",")) if args.only else None
    total = 0
    for source in args.sources:
        converted, left = rewrite(source.resolve(), args.build.resolve(), args.dry_run, only)
        total += len(converted)
        if converted:
            print(f"{source}: {len(converted)} view(s) merged into SkiesTask")
        for line in left:
            print("  " + line)
    print(f"taskviews: {total} view(s) merged")
    return 0


if __name__ == "__main__":
    sys.exit(main())
