#!/usr/bin/env python3
"""Lists where the sources look at one piece of memory both as a record with pointers (8 bytes each
in this build) and as bare pointers (4 each): casts between `T **` and such a record's pointer, in
calls through a cast function too; and tables laid out at 4 bytes that a cast reads as a record."""
import multiprocessing, os, re
import widen
from widen import K, T, ci


def holds_pointers(t):
    t = t.get_canonical()
    if t.kind != T.RECORD:
        return False
    return sum(1 for f in t.get_fields() if widen.is_pointer(f.type) or widen.pointer_array(f.type)) > 0 and t.get_size() > 8


def sort_of(t):
    t = t.get_canonical()
    if t.kind != T.POINTER:
        return None
    p = t.get_pointee().get_canonical()
    return "pointers" if p.kind == T.POINTER else "record" if holds_pointers(p) else None


def visit(args):
    path, flags = args
    tu = ci.Index.create().parse(path, args=flags, options=0)
    found = set()

    def note(c, what):
        f = c.extent.start.file
        name = os.path.normpath(f.name) if f else ""
        if name.startswith(widen.SRC):
            found.add((name[len(widen.SRC):], c.extent.start.line, what))

    def walk(c, around):
        kids = list(c.get_children())
        if c.kind == K.CSTYLE_CAST_EXPR and kids:
            inner = kids[-1]
            while inner.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR) and list(inner.get_children()):
                inner = list(inner.get_children())[0]
            a, b = sort_of(c.type), sort_of(inner.type)
            if {a, b} == {"pointers", "record"}:
                note(c, f"{inner.type.spelling} as {c.type.spelling}")
            if a == "record" and inner.kind == K.UNARY_OPERATOR:
                d = next((n.referenced for n in inner.walk_preorder() if n.kind == K.DECL_REF_EXPR), None)
                if d is not None and d.kind == K.VAR_DECL and d.semantic_parent.kind == K.TRANSLATION_UNIT:
                    note(c, f"global {d.spelling} as {c.type.spelling}")
            fn, to = inner.type.get_canonical(), c.type.get_canonical()
            fn = fn.get_pointee() if fn.kind == T.POINTER else fn
            to = to.get_pointee() if to.kind == T.POINTER else to
            if fn.kind == T.FUNCTIONPROTO and to.kind == T.FUNCTIONPROTO:
                for x, y in zip(fn.argument_types(), to.argument_types()):
                    if {sort_of(x), sort_of(y)} == {"pointers", "record"}:
                        note(c, f"argument {x.spelling} as {y.spelling} of {inner.spelling}")
        for k in kids:
            walk(k, c)

    walk(tu.cursor, None)
    return found


if __name__ == "__main__":
    found = set()
    with multiprocessing.Pool(max(2, os.cpu_count() - 4)) as pool:
        for part in pool.imap_unordered(visit, widen.port_jobs(), 4):
            found |= part
    narrow = set()
    for line in (widen.REPO / "build/vita-game/widen-notes.txt").read_text().splitlines():
        if line.startswith("table of pointers at 4 bytes: "):
            narrow |= set(line.split(": ")[1].split(" [")[0].split())
    seen = set()
    for file, line, what in sorted(found):
        m = re.match(r"global (\S+) as", what)
        if m and m[1] not in narrow:
            continue
        key = (file, what)
        if key not in seen:
            seen.add(key)
            print(f"{file}:{line} {what}")
