#!/usr/bin/env python3
"""Lists where the game steps along pointers in memory through a `T **` that isn't an array it can see:
a subscript other than 0, ++, or + on a parameter, a local pointer or a cast. If what it points at is
a record widen.py gave 8-byte pointers, the step must be doubled (widen.py walk_by_hand)."""
import multiprocessing, os, sys
import widen
from widen import K, T, ci


def to_pointers(t):
    t = t.get_canonical()
    return t.kind == T.POINTER and t.get_pointee().get_canonical().kind == T.POINTER


def visit(args):
    path, flags = args
    tu = ci.Index.create().parse(path, args=flags, options=0)
    found = set()

    def walk(c, function):
        if c.kind == K.FUNCTION_DECL:
            function = c.spelling
        kids = list(c.get_children())
        base = None
        if c.kind == K.ARRAY_SUBSCRIPT_EXPR and len(kids) == 2 and widen.value_of(kids[1]) != 0:
            base = kids[0]
        elif c.kind == K.UNARY_OPERATOR and kids and to_pointers(c.type) and c.type.kind != T.INVALID:
            base = kids[0]
        elif c.kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR) and to_pointers(c.type) and len(kids) == 2 \
                and kids[1].type.get_canonical().kind != T.POINTER:
            base = kids[0]
        if base is not None:
            inner = base
            while inner.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR) and list(inner.get_children()):
                inner = list(inner.get_children())[0]
            t = inner.type.get_canonical()
            f = c.extent.start.file
            root, names = inner, []
            for n in [inner] + list(inner.walk_preorder()):
                if n.kind == K.DECL_REF_EXPR and n.referenced is not None:
                    names.append(n.referenced)
            world = names and names[0].kind == K.VAR_DECL and names[0].semantic_parent.kind == K.TRANSLATION_UNIT
            local = names and names[0].type.get_canonical().kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY)
            if to_pointers(t) and not world and not local and f and os.path.normpath(f.name).startswith(widen.SRC):
                found.add((os.path.normpath(f.name)[len(widen.SRC):], function or "", names[0].spelling if names else "?", c.extent.start.line))
        for k in kids:
            walk(k, function)

    walk(tu.cursor, None)
    return found


if __name__ == "__main__":
    found = set()
    with multiprocessing.Pool(max(2, os.cpu_count() - 4)) as pool:
        for part in pool.imap_unordered(visit, widen.port_jobs(), 4):
            found |= part
    groups = {}
    for file, function, name, line in sorted(found):
        groups.setdefault((file, function, name), []).append(line)
    for (file, function, name), lines in groups.items():
        shown = widen.text(widen.SRC + file).split(b"\n")[lines[0] - 1].decode("latin1").strip()[:120]
        print(f"{file}:{lines[0]} x{len(lines)} {function}({name}): {shown}")
