#!/usr/bin/env python3
"""Merge per-function views of a record into the record's shared type (decision 0035).

The decomp gave each function its own view of every record it touched:

    typedef struct Fn801C3274Record {
        u8 pad_00[0x04];
        f32 field_04;
        ...
        u16 field_46;
    } Fn801C3274Record;

When the record has a shared type (PanelRecord, panel_record.h), this replaces such a
view with it: every member the source uses is renamed to the shared type's member at the
same offset and of the same type (`record->field_46` becomes `record->state`; a view of
an outer record reaches into a nested one, `payload->x_2C` becomes
`payload->panel.top_right_x`), the view's name becomes the shared type's, and the view's
typedef and its assertions go.

    python3 tools/port/viewmerge.py TARGET SOURCE:VIEW[,VIEW...] ... [--include header.h]

Which views are the record is the caller's call, with evidence (the view is the
parameter of a function that works on the record, or is read from where the record
lives); the tool only checks that the view fits. A view is left as it is, and listed,
when a member it uses has no counterpart of the same offset and type (an array, a
narrower or wider read; another signedness is merged and listed), when it is used by value or its size is
taken and differs, or when a use is reached through a macro's body.

It works on sources the build compiles, through libclang. Prove the result with
`samecode.py --asm`: a member is its offset and type, so the machine code stays the same.
"""

from __future__ import annotations

import argparse
import ctypes
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from taskviews import compile_args  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
SIGNED_PAIRS = {}
for _a, _b in (("char", "unsigned char"), ("signed char", "unsigned char"), ("short", "unsigned short"),
               ("int", "unsigned int"), ("long", "unsigned long"), ("long long", "unsigned long long")):
    SIGNED_PAIRS[_a], SIGNED_PAIRS[_b] = _b, _a


def layout(ci, struct_type, base=0, prefix="") -> list[tuple[int, str, str, bool]]:
    """[(byte offset, canonical type, member path, is a record)] of a struct type, nested
    records included both whole and member by member, and the members of an anonymous union
    as the struct's own."""
    out = []
    decl = struct_type.get_canonical().get_declaration()
    fields = []
    for child in decl.get_children():
        if child.kind == ci.CursorKind.FIELD_DECL:
            fields.append(child)
        elif child.kind in (ci.CursorKind.UNION_DECL, ci.CursorKind.STRUCT_DECL) and child.is_anonymous():
            # An anonymous union's members are the struct's own: the shared type keeps two
            # readings of one member there (`signed char slot` and `unsigned char slot_unsigned`).
            fields.extend(inner for inner in child.get_children() if inner.kind == ci.CursorKind.FIELD_DECL)
    for field in fields:
        offset = base + struct_type.get_canonical().get_offset(field.spelling) // 8
        canonical = field.type.get_canonical()
        path = prefix + field.spelling
        is_record = canonical.kind == ci.TypeKind.RECORD
        out.append((offset, canonical.spelling, path, is_record))
        if is_record:
            out.extend(layout(ci, canonical, offset, path + "."))
        elif canonical.kind == ci.TypeKind.CONSTANTARRAY and canonical.element_count <= 64:
            # An array's elements, for a view that names one (`void *payload_24` is `slots[0]`).
            # A record's elements are records in their own right (`lists[2].selected`).
            element = canonical.element_type.get_canonical()
            for index in range(canonical.element_count):
                at = offset + index * element.get_size()
                if element.kind == ci.TypeKind.RECORD:
                    out.append((at, element.spelling, f"{path}[{index}]", True))
                    out.extend(layout(ci, element, at, f"{path}[{index}]."))
                else:
                    out.append((at, element.spelling, f"{path}[{index}]", False))
    return out


def source_offset(ci, location, here: Path) -> int | None:
    """Where a location is written in the source `here`: a macro argument where it is spelled
    (after the macro's name), else the location itself; None for a macro body's token."""
    import ctypes
    handle = ci.c_object_p()
    line, column, offset = ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
    ci.conf.lib.clang_getSpellingLocation(location, ctypes.byref(handle), ctypes.byref(line), ctypes.byref(column),
                                          ctypes.byref(offset))
    spelled_in = ci.File(handle) if handle else None
    if spelled_in is not None and Path(spelled_in.name).resolve() == here:
        if offset.value >= location.offset:
            return offset.value
        return None
    return None


def find_struct(ci, tu, tag):
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind == ci.CursorKind.STRUCT_DECL and cursor.is_definition() and cursor.spelling == tag:
            return cursor
        if cursor.kind == ci.CursorKind.TYPEDEF_DECL and cursor.spelling == tag:
            underlying = cursor.underlying_typedef_type.get_canonical().get_declaration()
            if underlying.kind == ci.CursorKind.STRUCT_DECL and underlying.is_definition():
                return underlying
    return None


def typedef_extent(text: str, tag: str) -> tuple[int, int] | None:
    match = re.search(r"^typedef struct (?:%s )?\{[^{}]*\} %s;[ \t]*\n(?:[ \t]*\n)?" % (re.escape(tag), re.escape(tag)),
                      text, re.MULTILINE)
    return (match.start(), match.end()) if match else None


def merge(source: Path, target: str, view_tags: list[str], build: Path, include: str | None,
          dry_run: bool) -> tuple[list[str], list[str]]:
    import clang.cindex as ci

    text = source.read_text(encoding="utf-8")
    args = compile_args(build, source)
    tu = ci.Index.create().parse(str(source), args=args)
    target_cursor = find_struct(ci, tu, target)
    if target_cursor is None and include:
        includes = list(re.finditer(r"^#include .*\n", text, re.MULTILINE))
        at = includes[-1].end() if includes else 0
        text = text[:at] + f'#include "{include}"\n' + text[at:]
        tu = ci.Index.create().parse(str(source), args=args, unsaved_files=[(str(source), text)])
        target_cursor = find_struct(ci, tu, target)
    if target_cursor is None:
        return [], [f"{source.relative_to(ROOT)}: {target} is not in view (give --include)"]
    target_type = target_cursor.type
    target_size = target_type.get_size()
    members = layout(ci, target_type)
    data = text.encode("utf-8")

    views = {}
    for tag in view_tags:
        struct = find_struct(ci, tu, tag)
        if struct is None or struct.location.file is None or \
                Path(struct.location.file.name).resolve() != source.resolve():
            views[tag] = {"struct": None, "problems": ["not defined in this source"], "renames": {}, "uses": [],
                          "casts": {}, "casted": []}
            continue
        views[tag] = {"struct": struct, "problems": [], "renames": {}, "uses": [], "casts": {}, "casted": []}
    by_field = {}
    for tag, view in views.items():
        if view["struct"] is None:
            continue
        for field in view["struct"].get_children():
            if field.kind == ci.CursorKind.FIELD_DECL:
                by_field[field.hash] = (tag, field)

    signs = []
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind not in (ci.CursorKind.MEMBER_REF_EXPR, ci.CursorKind.MEMBER_REF):
            continue
        referenced = cursor.referenced
        if referenced is None or referenced.hash not in by_field:
            continue
        tag, field = by_field[referenced.hash]
        view = views[tag]
        name = field.spelling
        location = cursor.location
        at = source_offset(ci, location, source.resolve()) if location.file is not None and \
            Path(location.file.name).resolve() == source.resolve() else None
        if at is None or data[at:at + len(name)] != name.encode() or \
                re.match(rb"\w", data[at + len(name):at + len(name) + 1]):
            view["problems"].append(f"line {location.line}: {name} reached through a macro")
            continue
        if name not in view["renames"]:
            offset = view["struct"].type.get_offset(name) // 8
            canonical = field.type.get_canonical().spelling
            matches = [path for at, kind, path, _ in members if at == offset and kind == canonical]
            if not matches and canonical in SIGNED_PAIRS:
                # The same width read with the other signedness: the machine code says
                # whether it matters (a store does not; a comparison or a widening does).
                matches = [path for at, kind, path, _ in members if at == offset and kind == SIGNED_PAIRS[canonical]]
                if matches:
                    signs.append(f"{tag}.{name} -> {matches[0]}")
            if not matches and field.type.get_canonical().kind == ci.TypeKind.POINTER:
                # A typed pointer where the shared type keeps a `void *` (a task's slot): the
                # member is read through a cast to the view's pointer type.
                voids = [path for at_, kind, path, _ in members if at_ == offset and kind == "void *"]
                if voids:
                    matches = voids
                    view["casts"][name] = field.type.spelling
            if not matches:
                view["problems"].append(f"{name} (+0x{offset:X}, {canonical}) has no counterpart in {target}")
                view["renames"][name] = None
            else:
                view["renames"][name] = matches[0]
        if name in view["casts"]:
            # Rewrite the whole `base->member` as `((T *)base->path)`; not as a store.
            expression = cursor.extent
            start = source_offset(ci, expression.start, source.resolve())
            if start is None or start >= at:
                view["problems"].append(f"line {location.line}: {name} has no base to cast through")
                continue
            parent_text = data[at + len(name):at + len(name) + 4]
            if re.match(rb"\s*=(?!=)", parent_text) or re.match(rb"\s*(\+\+|--|[-+*/%&|^]=)", parent_text):
                view["problems"].append(f"line {location.line}: {name} is stored to")
                continue
            view["casted"].append((start, at, name))
            continue
        view["uses"].append((at, name))

    ci.conf.lib.clang_getCursorBinaryOperatorKind.argtypes = [ci.Cursor]
    ci.conf.lib.clang_getCursorBinaryOperatorKind.restype = ctypes.c_int
    ci.conf.lib.clang_getCursorUnaryOperatorKind.argtypes = [ci.Cursor]
    ci.conf.lib.clang_getCursorUnaryOperatorKind.restype = ctypes.c_int
    merged, left = [], []
    for tag, view in views.items():
        if view["struct"] is None:
            left.append(f"{source.relative_to(ROOT)}: {tag}: " + "; ".join(view["problems"]))
            continue
        size = view["struct"].type.get_size()
        unasserted = re.sub(r"_Static_assert\([^;]*\);", "", text)
        if size != target_size and re.search(r"sizeof\s*\(\s*(?:struct\s+)?%s\s*\)" % re.escape(tag), unasserted):
            view["problems"].append(f"its size (0x{size:X}) is taken")
        for cursor in tu.cursor.walk_preorder():
            if cursor.kind in (ci.CursorKind.VAR_DECL, ci.CursorKind.PARM_DECL, ci.CursorKind.FIELD_DECL) and \
                    cursor.location.file is not None and \
                    Path(cursor.location.file.name).resolve() == source.resolve():
                kind = cursor.type.get_canonical()
                while kind.kind == ci.TypeKind.CONSTANTARRAY:
                    kind = kind.element_type.get_canonical()
                if kind.kind == ci.TypeKind.RECORD and kind.get_declaration().hash == view["struct"].hash \
                        and size != target_size and not (
                            # An `extern VIEW symbol;` only names the symbol's storage: its members
                            # are offsets from the symbol whatever the view's size (a copy of the
                            # whole symbol would show in the same-code check).
                            cursor.kind == ci.CursorKind.VAR_DECL
                            and cursor.storage_class == ci.StorageClass.EXTERN):
                    view["problems"].append(f"line {cursor.location.line}: {cursor.spelling} holds one by value")
        if size != target_size:
            # Stepping or indexing a pointer to the view, or copying one, uses its size.
            def is_view(t):
                t = t.get_canonical()
                return t.kind == ci.TypeKind.RECORD and t.get_declaration().hash == view["struct"].hash

            def points_at_view(t):
                t = t.get_canonical()
                if t.kind in (ci.TypeKind.CONSTANTARRAY, ci.TypeKind.INCOMPLETEARRAY):
                    return is_view(t.element_type)
                return t.kind == ci.TypeKind.POINTER and is_view(t.get_pointee())

            lib = ci.conf.lib
            for cursor in tu.cursor.walk_preorder():
                if cursor.location.file is None or Path(cursor.location.file.name).resolve() != source.resolve():
                    continue
                kids = list(cursor.get_children())
                why = None
                if cursor.kind == ci.CursorKind.ARRAY_SUBSCRIPT_EXPR and kids and \
                        (points_at_view(kids[0].type) or (len(kids) > 1 and points_at_view(kids[1].type))):
                    why = "is indexed"
                elif cursor.kind == ci.CursorKind.UNARY_OPERATOR and points_at_view(cursor.type) and \
                        lib.clang_getCursorUnaryOperatorKind(cursor) in (1, 2, 3, 4):
                    why = "is stepped"
                elif cursor.kind in (ci.CursorKind.BINARY_OPERATOR, ci.CursorKind.COMPOUND_ASSIGNMENT_OPERATOR) and \
                        len(kids) == 2:
                    operator = lib.clang_getCursorBinaryOperatorKind(cursor)
                    if operator in (6, 7, 26, 27) and (points_at_view(kids[0].type) or points_at_view(kids[1].type)):
                        why = "has pointer arithmetic"
                    elif operator == 22 and is_view(cursor.type):
                        why = "is copied"
                if why:
                    view["problems"].append(f"line {cursor.location.line}: a pointer to it {why} and its size (0x{size:X}) differs")
                    break
        if view["problems"]:
            left.append(f"{source.relative_to(ROOT)}: {tag} left as it is: " + "; ".join(view["problems"][:4]))
        else:
            merged.append(tag)

    edits = []
    for tag in merged:
        view = views[tag]
        for offset, name in view["uses"]:
            edits.append((offset, offset + len(name), view["renames"][name]))
        for start, at, name in view["casted"]:
            base = data[start:at].decode("utf-8")
            cast = view["casts"][name]
            for other in merged:
                cast = re.sub(r"\b%s\b" % re.escape(other), target, cast)
            edits.append((start, at + len(name), f"(({cast}){base}{view['renames'][name]})"))
    # The view's name, wherever the source spells it (comments are not tokens).
    names = set(merged)
    if names:
        for token in tu.get_tokens(extent=tu.cursor.extent):
            if token.kind == ci.TokenKind.IDENTIFIER and token.spelling in names and \
                    token.location.file is not None and \
                    Path(token.location.file.name).resolve() == source.resolve():
                start = token.extent.start.offset
                edits.append((start, start + len(token.spelling), target))
    deletions = []
    for tag in merged:
        extent = typedef_extent(text, tag)
        if extent is None:
            left.append(f"{source.relative_to(ROOT)}: {tag}: its typedef is not `typedef struct {tag} {{...}} {tag};`")
            continue
        deletions.append(extent)
        # Assertions about the view (its size, a member's offset) check nothing once it is
        # gone, and a forward declaration names a type that is gone.
        for match in re.finditer(r"^_Static_assert\((?:(?!_Static_assert)[^;])*?\b%s\b[^;]*?\);[ \t]*\n" % re.escape(tag),
                                 text, re.MULTILINE):
            deletions.append((match.start(), match.end()))
        for match in re.finditer(r"^(?:typedef )?struct %s(?: %s)?;[ \t]*\n" % (re.escape(tag), re.escape(tag)),
                                 text, re.MULTILINE):
            deletions.append((match.start(), match.end()))
    for start, end in deletions:
        start_b, end_b = len(text[:start].encode()), len(text[:end].encode())
        edits = [edit for edit in edits if not (start_b <= edit[0] < end_b)]
        edits.append((start_b, end_b, ""))
    out = data
    last = None
    for start, end, new in sorted(set(edits), reverse=True):
        if last is not None and end > last:
            raise SystemExit(f"viewmerge: overlapping edits in {source} at byte {start}; merge the views one at a time")
        out = out[:start] + new.encode("utf-8") + out[end:]
        last = start
    text = out.decode("utf-8")
    for line in signs:
        left.append(f"{source.relative_to(ROOT)}: signedness differs (check the machine code): {line}")
    if merged and not dry_run:
        source.write_text(text, encoding="utf-8")
    return merged, left


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("target")
    parser.add_argument("views", nargs="+", help="SOURCE:VIEW[,VIEW...]")
    parser.add_argument("--include", help="the header that declares TARGET, added where a source lacks it")
    parser.add_argument("--build", type=Path, default=ROOT / "build/units-only")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    total = 0
    for spec in args.views:
        path, _, tags = spec.rpartition(":")
        merged, left = merge(Path(path).resolve(), args.target, tags.split(","), args.build.resolve(),
                             args.include, args.dry_run)
        total += len(merged)
        if merged:
            print(f"{path}: merged {', '.join(merged)}")
        for line in left:
            print("  " + line)
    print(f"viewmerge: {total} view(s) merged into {args.target}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
