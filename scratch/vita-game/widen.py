#!/usr/bin/env python3
"""Copies the sources for a 32-bit build, with every pointer in memory as wide as on the Mac.

The game code's records hold host pointers, and its offsets, pads and sizes are written for 8-byte
ones. Rather than convert each record, this makes a copy of src/ in build/vita-game/src where
  - a pointer field is in a union with a 64-bit word, so it takes 8 bytes, aligned to 8;
  - an array of pointers in a record has twice the elements, and its subscripts are doubled;
  - `offsetof(T, array[1])` and `sizeof(void *)` are spelled for 8 bytes.
A global table of pointers keeps a 4-byte stride: the sources index those through casts, so the
loader has to lay them out that way. Every record's layout is then the 64-bit one, which the sources' own assertions check (survey.py --widened
--asserts). The pointer itself is the low 4 bytes, so a load through a cast at a written offset works.
The repository's sources are not changed. Needs Homebrew's llvm@21 (libclang and its Python module).
"""
import collections, ctypes, glob, json, multiprocessing, os, re, shutil, sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
LLVM = "/opt/homebrew/opt/llvm@21"
sys.path.insert(0, glob.glob(f"{LLVM}/lib/python3.{sys.version_info[1]}/site-packages")[0])
import clang.cindex as ci
from clang.cindex import CursorKind as K, TypeKind as T

ci.Config.set_library_file(f"{LLVM}/lib/libclang.dylib")
SRC, OUT = str(REPO / "src") + "/", REPO / "build/vita-game/src"
OWN = ("features/cheats/cheats.c",)  # its records hold arrays of pointers it hands to others, and nobody else reads them
# Records that are a second view of an array of bare pointers: they keep the array's 4-byte stride.
NARROW = {("game/field/script_animation.c", "KeyedPathSampleEasedPair"), ("game/field/script_flow.c", "ScriptCameraPathFreePair"),
          ("game/field/script_flow.c", "ScriptCameraPathAdvancePair"), ("game/shipbattle/rank_panel.c", "ResourcePair"),
          ("game/shipbattle/rank_panel.c", "ShipGridPanelTaskAssetPair"), ("game/shipbattle/rank_panel.c", "ShipRankPanelRunObject"),
          ("game/shipbattle/command_wheel.c", "ShipCommandWheelLoadResourcesResources"),
          # read from lbl_802B1700/lbl_802B1718, tables of six bare function pointers
          ("game/field/route_loader.c", "RouteGateTaskCallbacks")}
_text = {}


def narrow(record):
    f = record.extent.start.file
    return bool(f) and (os.path.normpath(f.name).replace(SRC, ""), record.spelling) in NARROW


def text(path):
    if path not in _text:
        _text[path] = open(path, "rb").read()
    return _text[path]


def is_pointer(t):
    return t.get_canonical().kind in (T.POINTER, T.BLOCKPOINTER)


def pointer_array(t):
    """The type is an array (of arrays) of pointers."""
    t = t.get_canonical()
    if t.kind not in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
        return False
    while t.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
        t = t.element_type
    return t.kind == T.POINTER


_lib = ci.conf.lib
_lib.clang_Cursor_Evaluate.argtypes, _lib.clang_Cursor_Evaluate.restype = [ci.Cursor], ctypes.c_void_p
_lib.clang_EvalResult_getKind.argtypes, _lib.clang_EvalResult_getAsInt.argtypes = [ctypes.c_void_p], [ctypes.c_void_p]
_lib.clang_EvalResult_dispose.argtypes, _lib.clang_EvalResult_dispose.restype = [ctypes.c_void_p], None


def value_of(cursor):
    """The value of an integer constant expression, or None."""
    result = _lib.clang_Cursor_Evaluate(cursor)
    if not result:
        return None
    value = _lib.clang_EvalResult_getAsInt(result) if _lib.clang_EvalResult_getKind(result) == 1 else None
    _lib.clang_EvalResult_dispose(result)
    return value


def split(source, start, end, name):
    """Where the declarator begins: after the base type, at the first '*', '(' or the name itself."""
    body = source[start:end].decode("latin1")
    depth, i = 0, 0
    for m in re.finditer(r"/\*.*?\*/|//[^\n]*|[A-Za-z_]\w*|.", body, re.S):
        tok = m[0]
        if tok == "{":
            depth += 1
        elif tok == "}":
            depth -= 1
        elif depth == 0 and (tok in ("*", "(") or tok == name) and not (tok == "(" and "__attribute__" in body[:m.start()][-20:]):
            return m.start()
    return None


def double_last(declarator, name):
    """`*name[A][N]` -> `*name[A][2 * (N)]`"""
    m = re.search(r"\b%s\b((?:\s*\[[^\]]*\])+)" % re.escape(name), declarator)
    if not m:
        return None
    dims = m[1]
    at = dims.rindex("[")
    inner = dims[at + 1:dims.rindex("]")]
    if not inner.strip():
        return declarator
    return declarator[:m.start(1)] + dims[:at] + f"[2 * ({inner})]" + declarator[m.end(1):]


def visit(args):
    path, flags = args
    edits, notes = {}, []
    tu = ci.Index.create().parse(path, args=flags, options=0)
    bad = [d for d in tu.diagnostics if d.severity >= 3]
    for d in bad[:2]:
        notes.append(("parse", f"{path}: {d.spelling}"))

    def where(c):
        f = c.extent.start.file
        return os.path.normpath(f.name) if f else ""

    def note(kind, c, detail=""):
        notes.append((kind, f"{where(c).replace(SRC, '')}:{c.extent.start.line} {detail or c.spelling}"))

    def declare(group, file):
        """A declaration statement's declarators, each given its own widened declaration."""
        source = text(file)
        start, end = group[0].extent.start.offset, group[-1].extent.end.offset
        if source[start:end].count(b"#") or not re.match(rb"\s*(__attribute__\s*\(\(.*?\)\)\s*)?;", source[end:end + 80]):
            return note("field not plain", group[0])
        cut = split(source, start, group[0].extent.end.offset, group[0].spelling)
        if cut is None:
            return note("field not split", group[0])
        base, out, at = source[start:start + cut].decode("latin1"), [], start + cut
        for f in group:
            piece = source[at:f.extent.end.offset].decode("latin1").lstrip(", \t\r\n")
            at = f.extent.end.offset
            if is_pointer(f.type):
                out.append(f"union {{ {base}{piece}; unsigned long long {f.spelling}_wide; }}")
            elif pointer_array(f.type):
                doubled = double_last(piece, f.spelling)
                if doubled is None:
                    return note("array not doubled", f)
                out.append(f"__attribute__((aligned(8))) {base}{doubled}")
            else:
                out.append(f"{base}{piece}")
        edits[(file, start, end)] = "; ".join(out)

    def walk(c):
        if c.kind in (K.STRUCT_DECL, K.UNION_DECL) and c.is_definition() and where(c).startswith(SRC) and not where(c).endswith(OWN) \
                and not narrow(c):
            groups = collections.OrderedDict()
            for f in c.get_children():
                if f.kind == K.FIELD_DECL:
                    groups.setdefault(f.extent.start.offset, []).append(f)
            for g in groups.values():
                if any(is_pointer(f.type) or pointer_array(f.type) for f in g):
                    declare(g, where(c))
        elif c.kind == K.VAR_DECL and c.semantic_parent.kind == K.TRANSLATION_UNIT and c.storage_class != ci.StorageClass.STATIC:
            t = c.type.get_canonical()
            while t.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
                t = t.element_type
            notes.append(("global", f"{c.spelling} {'record' if t.kind == T.RECORD else 'pointer' if t.kind == T.POINTER else 'scalar'} {c.type.spelling}"))
            for k in c.get_children():
                walk(k)
            return
        elif c.kind == K.ARRAY_SUBSCRIPT_EXPR:
            base, index = list(c.get_children())
            if is_pointer(c.type):
                inner = base
                while inner.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR, K.ARRAY_SUBSCRIPT_EXPR):
                    kids = list(inner.get_children())
                    if not kids:
                        break
                    inner = kids[0]
                d = inner.referenced if inner.kind in (K.MEMBER_REF_EXPR, K.DECL_REF_EXPR) else None
                if d is not None and pointer_array(d.type) and d.kind == K.FIELD_DECL and not narrow(d.semantic_parent) \
                        and not where(d).endswith(OWN):
                    used.add((inner.extent.start.offset, inner.extent.end.offset))
                    file, s, e = where(c), index.extent.start.offset, index.extent.end.offset
                    body = text(file)[s:e].decode("latin1")
                    if value_of(index) != 0:
                        if text(file)[:s].rstrip().endswith(b"[") and text(file)[e:].lstrip().startswith(b"]"):
                            edits[(file, s, s)] = "2 * ("
                            edits[(file, e, e)] = ")"
                        else:
                            macros.add((file, c.extent.start.line, d.spelling))
        elif c.kind == K.UNARY_OPERATOR and text(where(c))[c.extent.start.offset:c.extent.start.offset + 1] == b"&" and is_pointer(next(c.get_children()).type):
            inner = next(c.get_children())  # &record.pointers[i], which may be stepped along
            while inner.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
                inner = next(inner.get_children())
            if inner.kind == K.ARRAY_SUBSCRIPT_EXPR:
                member = next(inner.get_children())
                while member.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
                    member = next(member.get_children())
                if member.kind == K.MEMBER_REF_EXPR and pointer_array(member.type):
                    note("element's address taken", c, text(where(c)).split(b"\n")[c.extent.start.line - 1].decode("latin1").strip()[:130])
            for k in c.get_children():
                walk(k)
            return
        elif c.kind in (K.MEMBER_REF_EXPR, K.DECL_REF_EXPR) and pointer_array(c.type) and c.referenced is not None:
            d = c.referenced
            if d.kind == K.FIELD_DECL and (c.extent.start.offset, c.extent.end.offset) not in used and where(c).startswith(SRC):
                line = text(where(c)).split(b"\n")[c.extent.start.line - 1].decode("latin1").strip()
                note("array used whole", c, line[:130])
        elif c.kind == K.INIT_LIST_EXPR and c.type.get_canonical().kind == T.RECORD:
            fields = list(c.type.get_canonical().get_fields())
            if any(pointer_array(f.type) for f in fields) and len(list(c.get_children())) > 1:
                note("initialised record", c, c.type.spelling)
        for k in c.get_children():
            walk(k)

    used, macros = set(), set()
    walk(tu.cursor)
    return path, edits, notes, macros


def double_subscripts(line, field):
    """Every `->field[x]` or `.field[x]` in the text, with its subscript doubled."""
    out, at = [], 0
    for m in re.finditer(r"(?:->|\.)\s*%s\[" % re.escape(field), line):
        depth, i = 1, m.end()
        while depth and i < len(line):
            depth += {"[": 1, "]": -1}.get(line[i], 0)
            i += 1
        inner = line[m.end():i - 1]
        if inner.startswith("2 * ("):
            continue
        out += [line[at:m.end()], f"2 * ({inner})"]
        at = i - 1
    return "".join(out) + line[at:]


def double_in_macros(uses, notes):
    """Doubles the subscripts that a macro's expansion hid: in the macro's argument, or in its body."""
    fields = collections.defaultdict(set)
    for file, line, field in uses:
        path = OUT / file[len(SRC):]
        lines = path.read_text("latin1").split("\n")
        new = double_subscripts(lines[line - 1], field)
        if new != lines[line - 1]:
            lines[line - 1] = new
            path.write_text("\n".join(lines), "latin1")
        elif not re.search(r"(?:->|\.)\s*%s\[2 \*" % field, lines[line - 1]):
            for name in re.findall(r"\b[A-Z][A-Z0-9_a-z]+\b", lines[line - 1]):
                fields[name].add(field)
    # A macro may be built from others: follow the names in its body.
    files = {p: p.read_text("latin1") for p in OUT.rglob("*.[ch]") if "vendor" not in p.parts}
    define = re.compile(r"^#define[ \t]+(\w+)(?:\\\n|[^\n])*", re.M)
    for _ in range(3):
        for data in files.values():
            for m in define.finditer(data):
                if m[1] in fields:
                    for name in re.findall(r"\b[A-Z][A-Z0-9_a-z]+\b", m[0]):
                        fields[name] |= fields[m[1]]
    changed = set()
    for path, data in files.items():
        def one(m):
            body = m[0]
            for field in fields.get(m[1], ()):
                body = double_subscripts(body, field)
            if body != m[0]:
                changed.add(m[1])
            return body
        new = define.sub(one, data)
        if new != data:
            path.write_text(new, "latin1")
    notes["macro doubled"] |= changed


def retail_layouts(declared, notes):
    """config/retail_data.json for this build: tables of nothing but pointers get a 4-byte stride,
    unless the sources declare them as records. Written beside the copy."""
    data = json.loads((REPO / "config/retail_data.json").read_text())
    names = json.loads((REPO / "config/names.json").read_text())["data"]
    name_of = {}
    for key, row in (names.items() if isinstance(names, dict) else [(r.get("address"), r) for r in names]):
        label = key if str(key).startswith("lbl_") else "lbl_%08X" % int(str(key), 16)
        name_of[label] = row["name"] if isinstance(row, dict) else row
    kinds, types = collections.defaultdict(set), collections.defaultdict(set)
    for line in declared:
        name, kind, spelled = line.split(" ", 2)
        kinds[name].add(kind)
        types[name].add(spelled)
    for label, symbol in data["symbols"].items():
        ops = symbol["ops"]
        if not ops or symbol["size"] <= 4 or not any(op[2] == "p" for op in ops):
            continue
        if any(op[2] != "p" for op in ops):
            seen = kinds[label] | kinds[name_of.get(label, label)]
            if label != "lbl_8034718C" and "record" not in seen and any("[" in t for t in types[label] | types[name_of.get(label, label)]) and ops[0][2:] == ["p", ops[0][3], 4, 8] and ops[0][3] > 1:
                # a plain table of pointers with numbers after it: all of it where retail has it
                symbol["ops"] = [[op[0], op[0], op[2], op[3], op[4], op[4]] for op in ops]
                symbol["host_size"] = symbol["size"]
                notes["table of pointers at 4 bytes"].add(f"{label} {name_of.get(label, '')}, numbers after it")
            elif "record" not in seen:
                notes["mixed table, no record"].add(f"{label} {name_of.get(label, '')} {sorted(types[label] | types[name_of.get(label, label)])} {ops[:6]}")
            elif len(seen) > 1:
                notes["mixed table declared both ways"].add(f"{label} {name_of.get(label, '')} {sorted(types[label] | types[name_of.get(label, label)])} {ops[:6]}")
            continue
        seen = kinds[label] | kinds[name_of.get(label, label)]
        spelled = sorted(types[label] | types[name_of.get(label, label)])
        if "record" in seen:
            if len(seen) > 1 or any(kinds_ != {"record"} for kinds_ in [seen]):
                notes["table declared both ways"].add(f"{label} {name_of.get(label, '')} {spelled}")
            notes["table of pointers kept wide"].add(f"{label} {name_of.get(label, '')} {spelled}")
            continue
        symbol["ops"] = [[op[0], op[0], "p", op[3], op[4], op[4]] for op in ops]
        symbol["host_size"] = symbol["size"]
        notes["table of pointers at 4 bytes"].add(f"{label} {name_of.get(label, '')} {spelled}")
    (REPO / "build/vita-game/retail_data.json").write_text(json.dumps(data))


def walk_by_hand():
    """Loops that step a pointer along a record's array of pointers."""
    for file, old, new, *times in (
            ("engine/task/task.c", "                    count--;\n                    child++;", "                    count--;\n                    child += 2;"),
            ("game/battle/command_actions.c", "i < 16; i++, name++)", "i < 16; i++, name += 2)"),
            ("game/shipbattle/sides.c", "fn_8025EF88(names[i], name)", "fn_8025EF88(names[2 * i], name)"),
            ("game/shipbattle/ship_turns.c", "&sources[i], entries[i])", "&sources[i], entries[2 * i])"),
            # Outputs, a record of two pointers, goes through a cast to these as void **.
            ("game/field/effect_object.c", "ninja_tree_rotation_matrix, arg3[1]);", "ninja_tree_rotation_matrix, arg3[2]);", 2),
            # A ScrollSlot's fields from handle_04 on.
            ("engine/graphics/texture_slot.c", "(char *)handle - 4)", "(char *)handle - 8)"),
            ("engine/graphics/texture_slot.c", "handle[3]", "handle[6]", 3),
            ("engine/graphics/texture_slot.c", "handle[5]", "handle[10]", 3),
            ("game/shipbattle/command_wheel.c", "sizeof(ShipCommandWheelLoadResourcesResources) == 0x90", "sizeof(ShipCommandWheelLoadResourcesResources) == 0x48"),
            # resource_root_entries hands out the root's words from one of them on.
            ("game/menus/menu_sprites.c", "owners[entry->slot_10]", "owners[2 * entry->slot_10]", 2),
            ("game/menus/menu_sprites.c", "entries[items->slot_10]", "entries[2 * items->slot_10]"),
            # Four records of three pointers and a byte.
            ("game/battle/mld_references.c", "return slots[slot_index][0];", "return ((void **)slots)[8 * slot_index];"),
            # It clears a table of bare pointers, 4 bytes each here; the ships' crew entries come after it.
            ("engine/graphics/deferred.c", "#define MODEL_LIST_BYTES (0x40 * 8)", "#define MODEL_LIST_BYTES (0x40 * 4)"),
            # An array of pointers here, a record of them where it goes.
            ("game/battle/command_entries.c", "void *range[4];", "void *range[8];"),
            ("game/battle/command_entries.c", "range[1] = colors;", "range[2] = colors;"),
            # A path starts with a device of any length (ux0:/) here.
            ("sdk/card.c", r"path[0] != '\0' && path[1] == ':' && path[2] != '\0' ? path + 3 : path + 1", "strchr(path, ':') != NULL ? strchr(path, ':') + 2 : path + 1"),
            # The card menu's two work areas, a record here and an array there.
            ("game/menus/memory_card.c", "lbl_8034718C[channel]", "lbl_8034718C[2 * channel]", 12),
            ("game/menus/memory_card.c", "slots.resource_slot++;", "slots.resource_slot += 2;"),
            ("game/menus/memory_card.c", "flag++, resource++, index++", "flag++, resource += 2, index++"),
            ("game/menus/memory_card.c", "i < 2; i++, slot++)", "i < 2; i++, slot += 2)"),
    ):
        path = OUT / file
        data = path.read_text("latin1")
        if data.count(old) != (times[0] if times else 1):
            sys.exit(f"{file}: {old!r} is there {data.count(old)} times")
        path.write_text(data.replace(old, new), "latin1")


def port_jobs():
    """(source, compiler flags) of everything in this build that comes from src/."""
    sys.argv = [sys.argv[0]]
    import survey
    resources = glob.glob(f"{LLVM}/lib/clang/*")[0]
    jobs = []
    for s in survey.sources_of(["game", "engine", "musyx"]):
        flags = [str(f) for f in survey.flags_of(s, SRC)[1:]]
        flags = [f"{resources}/include" if f == survey.resources + "/include" else f for f in flags]
        jobs.append((str(s), flags))
    import runtime  # the port's own sources share some of those records
    for s in runtime.port_sources():
        flags = runtime.command(s.endswith(".cpp"), runtime.includes(SRC[:-1]))[1:]
        jobs.append((SRC + s, [f"{resources}/include" if f == survey.resources + "/include" else f for f in flags]))
    return jobs


def main():
    jobs = port_jobs()
    merged, notes, clashes, macros = {}, collections.defaultdict(set), 0, set()
    with multiprocessing.Pool(max(2, os.cpu_count() - 4)) as pool:
        for path, edits, found, inside in pool.imap_unordered(visit, jobs, 4):
            macros |= inside
            for key, new in edits.items():
                if merged.setdefault(key, new) != new:
                    clashes += 1
                    notes["clash"].add(f"{key[0].replace(SRC, '')} at {key[1]}: {merged[key][:90]!r} or {new[:90]!r}")
            for kind, detail in found:
                notes[kind].add(detail)
    by_file = collections.defaultdict(list)
    for (file, s, e), new in merged.items():
        by_file[file].append((s, e, new))
    shutil.rmtree(OUT, ignore_errors=True)
    shutil.copytree(REPO / "src", OUT)
    for file, edits in by_file.items():
        data, out, at = text(file), [], 0
        # An insertion that ends something at a place comes before one that starts something there.
        for s, e, new in sorted(edits, key=lambda x: (x[0], x[2] != ")", x[1])):
            if s < at:
                notes["overlap"].add(f"{file.replace(SRC, '')} at {s}")
                continue
            out += [data[at:s], new.encode("latin1")]
            at = e
        out.append(data[at:])
        (OUT / file[len(SRC):]).write_bytes(b"".join(out))
    for path in [p for p in OUT.rglob("*.[ch]") if "vendor" not in p.parts]:
        data = path.read_text("latin1")
        new = re.sub(r"(offsetof\(\w+, slots\[)(\d)\]", lambda m: f"{m[1]}{2 * int(m[2])}]", data)
        new = re.sub(r"sizeof\(void ?\*\)", "8", new)
        # One source's `extern const` is a value another one writes; whole-program optimisation believes it.
        if path.relative_to(OUT).parts[0] in ("game", "engine", "musyx"):
            new = re.sub(r"^(\s*extern )([^;(]*);", lambda m: m[0] if re.search(r"const [^;=(]*%s[^;=(]* = " % re.escape(re.findall(r"\w+", re.sub(r"\[.*?\]", "", m[2]))[-1]), new)
                         else m[1] + re.sub(r"\bconst\b ?", "", m[2]) + ";", new, flags=re.M)
        if new != data:
            path.write_text(new, "latin1")
    double_in_macros(macros, notes)
    walk_by_hand()
    print(f"{len(merged)} edits in {len(by_file)} files, {clashes} clashes")
    retail_layouts(notes.pop("global"), notes)
    with open(REPO / "build/vita-game/widen-notes.txt", "w") as f:
        for kind, details in sorted(notes.items()):
            print(f"{kind:<28}{len(details)}")
            f.writelines(f"{kind}: {d}\n" for d in sorted(details))


if __name__ == "__main__":
    main()
