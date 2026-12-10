#!/usr/bin/env python3
"""Turn raw-offset reads of a record into its shared type's members (decision 0035).

Where the decomp had no view of a record it read it by retail offset through a byte
pointer:

    payload = MENU_PAYLOAD_BYTES(node);
    *(f32 *)(payload + 0x14) = lbl_8034B4A0;
    label_node_setup_style(payload + 0x74, 3);

Given the record's shared type (MenuPayload, menu_payload.h) and the macro that yields
it, this writes the same reads as members:

    payload = MENU_PAYLOAD(node);
    payload->panel.target_x = lbl_8034B4A0;
    label_node_setup_style(&payload->draw, 3);

    python3 tools/port/rawfields.py TYPE --root BYTES=TYPED SOURCE...

`BYTES(args)` is a byte pointer to TYPE, `TYPED(args)` the same pointer as `TYPE *`. A
read becomes a member when TYPE has a member of the read's type at its offset (or one of
the same width and the other signedness: the machine code shows whether that matters);
a byte-pointer variable becomes a `TYPE *` (or a pointer to the nested record it points
at) when every value it is given is the record and every use of it can be written as a
member; a variable given the record through a cast to another pointer type (`(float *)(payload
+ 8)`) becomes one too. What can't is left as it was (grep for BYTES). Run it until it reports
no change: an edit inside another waits for the next run.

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
from viewmerge import SIGNED_PAIRS, find_struct  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEBUG = False
SCALAR_KINDS = ("BOOL", "UCHAR", "CHAR_U", "CHAR_S", "SCHAR", "USHORT", "SHORT", "UINT", "INT", "ULONG", "LONG",
                "ULONGLONG", "LONGLONG", "FLOAT", "DOUBLE")
BYTE_KINDS = ("CHAR_S", "SCHAR", "UCHAR", "CHAR_U", "VOID")


def flatten(ci, struct_type, base=0, prefix=""):
    """[(offset, size, canonical type, path, record declaration hash or None)]."""
    out = []
    canonical_struct = struct_type.get_canonical()
    for field in canonical_struct.get_declaration().get_children():
        if field.kind != ci.CursorKind.FIELD_DECL:
            continue
        offset = base + canonical_struct.get_offset(field.spelling) // 8
        canonical = field.type.get_canonical()
        path = prefix + field.spelling
        if canonical.kind == ci.TypeKind.RECORD:
            out.append((offset, canonical.get_size(), canonical.spelling, path, field.type))
            out.extend(flatten(ci, canonical, offset, path + "."))
        elif (canonical.kind == ci.TypeKind.CONSTANTARRAY and canonical.element_count <= 64
              and canonical.element_type.get_canonical().kind == ci.TypeKind.RECORD):
            # An array of records: each element is a record in its own right (`lists[2].selected`).
            out.append((offset, canonical.get_size(), canonical.spelling, path, None))
            element = canonical.element_type.get_canonical()
            for index in range(canonical.element_count):
                at = offset + index * element.get_size()
                out.append((at, element.get_size(), element.spelling, f"{path}[{index}]", canonical.element_type))
                out.extend(flatten(ci, element, at, f"{path}[{index}]."))
        else:
            out.append((offset, canonical.get_size(), canonical.spelling, path, None))
    return out


class Record:
    def __init__(self, ci, struct_type):
        self.ci = ci
        self.type = struct_type
        self.name = re.sub(r"^struct ", "", struct_type.spelling)
        self.members = flatten(ci, struct_type)

    def field(self, offset: int, canonical: str):
        """The path of the member at `offset` of type `canonical` (a scalar), or None."""
        for at, _, kind, path, record in self.members:
            if at == offset and record is None and kind == canonical:
                return path, False
        if canonical in SIGNED_PAIRS:
            for at, _, kind, path, record in self.members:
                if at == offset and record is None and kind == SIGNED_PAIRS[canonical]:
                    return path, True
        return None

    def start(self, offset: int):
        """(path, type name) of the record that starts at `offset`: the whole at 0."""
        if offset == 0:
            return "", self.name
        for at, _, _, path, record in self.members:
            if at == offset and record is not None:
                return path, re.sub(r"^struct ", "", record.spelling)
        return None


def strip(cursor, ci):
    """The expression under implicit conversions and parentheses."""
    while cursor is not None and cursor.kind in (ci.CursorKind.UNEXPOSED_EXPR, ci.CursorKind.PAREN_EXPR):
        children = list(cursor.get_children())
        if len(children) != 1:
            break
        cursor = children[0]
    return cursor


def run(source: Path, type_name: str, roots: dict[str, str], build: Path, dry_run: bool) -> dict:
    import clang.cindex as ci

    data = source.read_bytes()
    tu = ci.Index.create().parse(str(source), args=compile_args(build, source))
    struct = find_struct(ci, tu, type_name)
    if struct is None:
        raise SystemExit(f"rawfields: {type_name} is not in view in {source}")
    record = Record(ci, struct.type)
    here = source.resolve()

    def in_source(cursor) -> bool:
        return cursor.location.file is not None and Path(cursor.location.file.name).resolve() == here

    lib = ci.conf.lib

    def offset_of(location) -> int:
        """Where a location is in the source: a macro argument where it is written, a macro
        body's token at the macro's use."""
        handle = ci.c_object_p()
        line, column, offset = ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
        lib.clang_getSpellingLocation(location, ctypes.byref(handle), ctypes.byref(line), ctypes.byref(column),
                                      ctypes.byref(offset))
        spelled_in = ci.File(handle) if handle else None
        # A macro's argument is written after the macro's name; its body, before it.
        if spelled_in is not None and Path(spelled_in.name).resolve() == here and offset.value >= location.offset:
            return offset.value
        return location.offset

    def span(cursor) -> tuple[int, int]:
        return offset_of(cursor.extent.start), offset_of(cursor.extent.end)

    def text(cursor) -> str:
        start, end = span(cursor)
        return data[start:end].decode("utf-8")

    parents = {}

    def index(cursor):
        for child in cursor.get_children():
            parents[child.hash] = cursor
            index(child)
    for top in tu.cursor.get_children():
        if in_source(top) and top.kind == ci.CursorKind.FUNCTION_DECL and top.is_definition():
            index(top)

    def parent(cursor):
        """The nearest parent that is not an implicit conversion or parentheses."""
        node = parents.get(cursor.hash)
        while node is not None and node.kind in (ci.CursorKind.UNEXPOSED_EXPR, ci.CursorKind.PAREN_EXPR):
            node = parents.get(node.hash)
        return node

    def operator(cursor) -> str:
        """The operator of a unary or binary expression, from its tokens."""
        tokens = [token.spelling for token in cursor.get_tokens()]
        if cursor.kind == ci.CursorKind.UNARY_OPERATOR:
            return tokens[0] if tokens else ""
        children = list(cursor.get_children())
        if len(children) == 2:
            # The text between the operands (tokens are missing when an operand is a macro).
            between = data[span(children[0])[1]:span(children[1])[0]].decode("utf-8", "replace")
            return between.strip()
        return ""

    def literal(cursor):
        cursor = strip(cursor, ci)
        if cursor is not None and cursor.kind == ci.CursorKind.INTEGER_LITERAL:
            spelled = text(cursor).rstrip("uUlL")
            try:
                return int(spelled, 0)
            except ValueError:
                return None
        return None

    root_re = re.compile(r"(%s)\(" % "|".join(re.escape(name) for name in roots))

    def root_call(cursor):
        """(macro, its arguments' text) when the cursor is exactly a BYTES(...) call."""
        spelled = text(cursor)
        match = root_re.match(spelled)
        if not match or not spelled.endswith(")"):
            return None
        depth = 0
        for position in range(match.end() - 1, len(spelled)):
            depth += {"(": 1, ")": -1}.get(spelled[position], 0)
            if depth == 0:
                if position != len(spelled) - 1:
                    return None
                return match.group(1), spelled[match.end():-1]
        return None

    variables: dict[int, dict] = {}

    def pointer_to_bytes(kind) -> bool:
        kind = kind.get_canonical()
        return kind.kind == ci.TypeKind.POINTER and kind.get_pointee().get_canonical().kind.name in BYTE_KINDS

    def pointer_to_scalar(kind) -> bool:
        """A pointer to bytes, or to a number (a `float *` view of a record's floats)."""
        kind = kind.get_canonical()
        if kind.kind != ci.TypeKind.POINTER:
            return False
        pointee = kind.get_pointee().get_canonical()
        return pointee.kind.name in BYTE_KINDS or pointee.kind.name in SCALAR_KINDS

    def element(kind) -> int:
        """The step of pointer arithmetic on `kind`: 1 for bytes and `void *`."""
        pointee = kind.get_canonical().get_pointee().get_canonical()
        return 1 if pointee.kind == ci.TypeKind.VOID else pointee.get_size()

    def value(cursor):
        """(base text maker, offset) when the cursor's value is a byte pointer into the record."""
        cursor = strip(cursor, ci)
        if cursor is None:
            return None
        call = root_call(cursor)
        if call is not None:
            macro, args = call
            return ("root", roots[macro], args), 0
        if cursor.kind == ci.CursorKind.DECL_REF_EXPR and cursor.referenced is not None and \
                cursor.referenced.hash in variables and variables[cursor.referenced.hash]["ok"] and \
                variables[cursor.referenced.hash]["offset"] is not None:
            variable = variables[cursor.referenced.hash]
            return ("var", variable["name"], cursor.referenced.hash), variable["offset"]
        if cursor.kind == ci.CursorKind.CSTYLE_CAST_EXPR and pointer_to_bytes(cursor.type):
            inner = list(cursor.get_children())[-1]
            found = value(inner)
            return found
        if cursor.kind == ci.CursorKind.BINARY_OPERATOR and operator(cursor) == "+" and pointer_to_scalar(cursor.type):
            lhs, rhs = list(cursor.get_children())
            found = value(lhs)
            amount = literal(rhs)
            if found is not None and amount is not None and pointer_to_scalar(strip(lhs, ci).type):
                return found[0], found[1] + amount * element(strip(lhs, ci).type)
        return None

    def relative(base, path: str):
        """`path` (from the record's start) as seen from the base: a variable may point at a nested record."""
        if base[0] != "var":
            return path
        start = record.start(variables_offset(base))
        prefix = start[0] + "." if start and start[0] else ""
        if not path.startswith(prefix):
            return None
        return path[len(prefix):]

    def base_text(base) -> str:
        return f"{base[1]}({base[2]})" if base[0] == "root" else base[1]

    def member(base, path: str) -> str:
        return f"{base_text(base)}->{path}" if path else f"(*{base_text(base)})"

    def address(base, offset: int):
        """The typed pointer to the record starting at `offset`, and its type name."""
        start = record.start(offset)
        if start is None:
            return None
        path, name = start
        own = variables_offset(base) if base[0] == "var" else 0
        if offset == own:
            return base_text(base), name
        path = relative(base, path)
        if path is None:
            return None
        return f"&{base_text(base)}->{path}", name

    def climb(cursor):
        """The outermost expression around `cursor` that is still a byte pointer into the record
        (`p` in `p + 0x14` is the sum)."""
        while True:
            up = parent(cursor)
            if up is None or value(up) is None:
                return cursor
            cursor = up

    def access(cursor):
        """(outer cursor, replacement) when `cursor` (a record value) is read as a member."""
        found = value(cursor)
        if found is None:
            return None
        base, offset = found
        up = parent(cursor)
        if up is None:
            return None
        # *(T *)(p + K)  /  ((T *)(p + K))[I]
        if up.kind == ci.CursorKind.CSTYLE_CAST_EXPR and up.type.get_canonical().kind == ci.TypeKind.POINTER:
            pointee = up.type.get_canonical().get_pointee().get_canonical()
            outer = parent(up)
            index_value = None
            if outer is not None and outer.kind == ci.CursorKind.UNARY_OPERATOR and operator(outer) == "*":
                index_value = 0
            elif outer is not None and outer.kind == ci.CursorKind.ARRAY_SUBSCRIPT_EXPR:
                children = list(outer.get_children())
                if strip(children[0], ci) == up or strip(children[0], ci).hash == up.hash:
                    index_value = literal(children[1])
            if index_value is None or pointee.kind == ci.TypeKind.RECORD:
                return None
            at = offset + index_value * pointee.get_size()
            found_field = record.field(at, pointee.spelling)
            if found_field is None:
                return None
            path, signed = found_field
            path = relative(base, path)
            if path is None:
                return None
            return outer, member(base, path), signed
        # *p, p[I] on the byte pointer itself
        if up.kind == ci.CursorKind.UNARY_OPERATOR and operator(up) == "*":
            at = offset
        elif up.kind == ci.CursorKind.ARRAY_SUBSCRIPT_EXPR and strip(list(up.get_children())[0], ci).hash == strip(cursor, ci).hash:
            amount = literal(list(up.get_children())[1])
            if amount is None:
                return None
            at = offset + amount * element(strip(cursor, ci).type)
        else:
            return None
        found_field = record.field(at, up.type.get_canonical().spelling)
        if found_field is None:
            return None
        path, signed = found_field
        path = relative(base, path)
        if path is None:
            return None
        return up, member(base, path), signed

    def variables_offset(base) -> int:
        return variables[base[2]]["offset"]

    # Byte-pointer variables of the functions, with every value they are given.
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind == ci.CursorKind.VAR_DECL and in_source(cursor) and pointer_to_scalar(cursor.type) and \
                cursor.semantic_parent is not None and cursor.semantic_parent.kind == ci.CursorKind.FUNCTION_DECL:
            variables[cursor.hash] = {"cursor": cursor, "name": cursor.spelling, "ok": True, "offset": None,
                                      "values": [], "uses": []}
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind == ci.CursorKind.DECL_REF_EXPR and cursor.referenced is not None and \
                cursor.referenced.hash in variables and in_source(cursor):
            variables[cursor.referenced.hash]["uses"].append(cursor)
    for variable in variables.values():
        children = [child for child in variable["cursor"].get_children() if child.kind != ci.CursorKind.TYPE_REF]
        if children:
            variable["values"].append(children[-1])

    def given_value(given):
        """A value given to a variable, through a cast to a pointer of another type
        (`record = (float *)(payload + 8)`)."""
        found = value(given)
        if found is None:
            given = strip(given, ci)
            if given is not None and given.kind == ci.CursorKind.CSTYLE_CAST_EXPR and pointer_to_scalar(given.type):
                found = value(list(given.get_children())[-1])
        return found

    def assignment_of(use):
        up = parent(use)
        if up is not None and up.kind == ci.CursorKind.BINARY_OPERATOR and operator(up) == "=":
            lhs = strip(list(up.get_children())[0], ci)
            if lhs.hash == use.hash:
                return up
        return None

    for variable in variables.values():
        for use in variable["uses"]:
            assigned = assignment_of(use)
            if assigned is not None:
                variable["values"].append(list(assigned.get_children())[1])
    def scalar_member(base, offset: int, pointee):
        """`&base->member` for an argument whose parameter points at a scalar the record has
        at `offset` (`menu_record_set_five_flags(u32 *flags, ...)` given the record's start)."""
        if pointee.kind == ci.TypeKind.VOID or pointee.kind == ci.TypeKind.RECORD:
            return None
        found = record.field(offset, pointee.spelling)
        if found is None or found[1]:
            return None
        path = relative(base, found[0])
        if path is None:
            return None
        return f"&{base_text(base)}->{path}"

    def argument_parameter(use):
        """The canonical pointee of the parameter that `use` is passed as, or None."""
        up = parent(use)
        if up is None or up.kind != ci.CursorKind.CALL_EXPR:
            return None
        arguments = list(up.get_arguments())
        for position, argument in enumerate(arguments):
            if strip(argument, ci).hash == strip(use, ci).hash:
                kind = strip(list(up.get_children())[0], ci).type.get_canonical()
                if kind.kind == ci.TypeKind.POINTER:
                    kind = kind.get_pointee().get_canonical()
                if kind.kind != ci.TypeKind.FUNCTIONPROTO:
                    return None
                params = list(kind.argument_types())
                if position >= len(params) or params[position].get_canonical().kind != ci.TypeKind.POINTER:
                    return None
                return params[position].get_canonical().get_pointee().get_canonical()
        return None

    def passable(use):
        """A use that can take the typed pointer: an argument whose parameter is `void *`
        or the record's pointer, a value given to a record variable, a null test."""
        found = value(use)
        if found is None:
            return False
        typed = address(found[0], found[1])
        up = parent(use)
        if up is None:
            return False
        if typed is None:
            # Only a scalar member's address can stand for it.
            if up.kind == ci.CursorKind.CSTYLE_CAST_EXPR and pointer_to_scalar(up.type):
                caller = parent(up)
                pointee = argument_parameter(up) if caller is not None and caller.kind == ci.CursorKind.CALL_EXPR else None
                if pointee is not None and scalar_member(found[0], found[1], pointee) is not None:
                    return up
            elif up.kind == ci.CursorKind.CALL_EXPR:
                pointee = argument_parameter(use)
                if pointee is not None and scalar_member(found[0], found[1], pointee) is not None:
                    return use
            return False
        if up.kind == ci.CursorKind.CALL_EXPR:
            arguments = list(up.get_arguments())
            for position, argument in enumerate(arguments):
                if strip(argument, ci).hash == strip(use, ci).hash:
                    callee = strip(list(up.get_children())[0], ci)
                    kind = callee.type.get_canonical()
                    if kind.kind == ci.TypeKind.POINTER:
                        kind = kind.get_pointee().get_canonical()
                    if kind.kind != ci.TypeKind.FUNCTIONPROTO:
                        return False
                    params = list(kind.argument_types())
                    if position >= len(params):
                        return False
                    param = params[position].get_canonical()
                    if param.kind != ci.TypeKind.POINTER:
                        return False
                    pointee = param.get_pointee().get_canonical()
                    if pointee.kind == ci.TypeKind.VOID or pointee.spelling == typed[1] or \
                            (pointee.kind == ci.TypeKind.RECORD and pointee.spelling.split()[-1] == typed[1]):
                        return use
                    if scalar_member(found[0], found[1], pointee) is not None:
                        return use
                    return False
            return False
        replaced = use
        if up.kind == ci.CursorKind.CSTYLE_CAST_EXPR and pointer_to_scalar(up.type):
            # `(float *)(payload + 8)` given to a variable that becomes the record's pointer.
            replaced, up = up, parent(up)
            if up is None:
                return False
            if up.kind == ci.CursorKind.CALL_EXPR:
                # `f((u32 *)record, ...)`: the member the parameter points at.
                pointee = argument_parameter(replaced)
                if pointee is not None and scalar_member(found[0], found[1], pointee) is not None:
                    return replaced
                return False
        if up.kind == ci.CursorKind.BINARY_OPERATOR and operator(up) == "=":
            lhs = strip(list(up.get_children())[0], ci)
            if lhs.kind == ci.CursorKind.DECL_REF_EXPR and lhs.referenced is not None and \
                    lhs.referenced.hash in variables and variables[lhs.referenced.hash]["ok"]:
                return replaced
        if up.kind == ci.CursorKind.VAR_DECL and up.hash in variables and variables[up.hash]["ok"]:
            return replaced
        return False

    # Where each variable points, from the values it is given (a variable given another's
    # value waits for that one).
    for _ in range(8):
        for variable in variables.values():
            if variable["offset"] is not None or not variable["values"]:
                continue
            found = [given_value(given) for given in variable["values"]]
            offsets = {item[1] for item in found if item is not None}
            if all(item is not None for item in found) and len(offsets) == 1 and \
                    record.start(next(iter(offsets))) is not None:
                variable["offset"] = next(iter(offsets))
    # Settle which variables hold the record: start from all, drop any given another value
    # or used in a way a member can't express, until nothing changes.
    changed = True
    while changed:
        changed = False
        for variable in variables.values():
            if not variable["ok"]:
                continue
            offsets = set()
            for given in variable["values"]:
                found = given_value(given)
                if found is None or (found[0][0] == "var" and found[0][2] == variable["cursor"].hash):
                    if DEBUG and variable["values"] and any(given_value(v) for v in variable["values"]):
                        print(f"  {variable['name']} (line {given.location.line}): given `{text(given)[:60]}`")
                    offsets = None
                    break
                offsets.add(found[1])
            if not offsets or len(offsets) != 1 or record.start(next(iter(offsets))) is None:
                variable["ok"] = False
                changed = True
                continue
            variable["offset"] = next(iter(offsets))
            for use in variable["uses"]:
                if assignment_of(use) is not None:
                    continue
                use = climb(use)
                if access(use) is None and not passable(use):
                    if DEBUG:
                        print(f"  {variable['name']} (line {use.location.line}): "
                              f"`{text(parent(use) or use)[:80]}` can't be a member")
                    variable["ok"] = False
                    changed = True
                    break

    edits = []
    stats = {"members": 0, "variables": 0, "signedness": []}

    # Members: every record value in the functions that is read as one.
    seen = set()
    for cursor in tu.cursor.walk_preorder():
        if not in_source(cursor) or cursor.hash in seen:
            continue
        if cursor.kind not in (ci.CursorKind.BINARY_OPERATOR, ci.CursorKind.DECL_REF_EXPR, ci.CursorKind.CSTYLE_CAST_EXPR,
                               ci.CursorKind.PAREN_EXPR, ci.CursorKind.UNEXPOSED_EXPR, ci.CursorKind.MACRO_INSTANTIATION) \
                and root_call(cursor) is None:
            continue
        if cursor.hash not in parents:
            continue
        if value(cursor) is None:
            continue
        up = parents.get(cursor.hash)
        # Only the outermost expression with this value.
        if up is not None and value(up) is not None and value(up) == value(cursor):
            continue
        found = access(cursor)
        if found is not None:
            outer, replacement, signed = found
            edits.append((*span(outer), replacement))
            stats["members"] += 1
            if signed:
                stats["signedness"].append(f"line {outer.location.line}: {replacement}")
            seen.add(cursor.hash)
            continue
        replaced = passable(cursor)
        if replaced:
            found_value = value(cursor)
            base, offset = found_value
            typed = address(base, offset)
            pointee = argument_parameter(replaced)
            scalar = scalar_member(base, offset, pointee) if pointee is not None else None
            if scalar is not None and (typed is None or pointee.spelling != typed[1]):
                edits.append((*span(replaced), scalar))
                continue
            if typed is not None:
                edits.append((*span(replaced), typed[0]))
                continue

    # Variables that hold the record become pointers to it.
    for variable in variables.values():
        if not variable["ok"]:
            continue
        declaration = variable["cursor"]
        start, end = span(declaration)
        spelled = data[start:end].decode("utf-8")
        name = variable["name"]
        match = re.match(r"((?:const\s+)?(?:unsigned\s+|signed\s+)?\w+\s*\*\s*)%s\b" % re.escape(name), spelled)
        if not match:
            continue
        type_name = record.start(variable["offset"])[1]
        edits.append((start, start + len(match.group(1)), f"{type_name} *"))
        stats["variables"] += 1

    # Apply the outermost edits; a nested one waits for the next run.
    edits.sort(key=lambda edit: (edit[0], -edit[1]))
    applied, last_end = [], -1
    for edit in edits:
        if edit[0] >= last_end:
            applied.append(edit)
            last_end = edit[1]
    out = data
    for start, end, new in sorted(applied, reverse=True):
        out = out[:start] + new.encode("utf-8") + out[end:]
    stats["changed"] = out != data
    if not dry_run and out != data:
        source.write_bytes(out)
    return stats


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("type")
    parser.add_argument("sources", nargs="+", type=Path)
    parser.add_argument("--root", action="append", required=True, help="BYTES=TYPED")
    parser.add_argument("--build", type=Path, default=ROOT / "build/units-only")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("-v", "--verbose", action="store_true", help="say why a variable stays a byte pointer")
    args = parser.parse_args()
    global DEBUG
    DEBUG = args.verbose
    roots = dict(spec.split("=", 1) for spec in args.root)
    for source in args.sources:
        stats = run(source.resolve(), args.type, roots, args.build.resolve(), args.dry_run)
        print(f"{source}: {stats['members']} member(s), {stats['variables']} variable(s) typed"
              + ("" if stats["changed"] else " (no change)"))
        for line in stats["signedness"][:20]:
            print(f"  signedness differs (check the machine code): {line}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
