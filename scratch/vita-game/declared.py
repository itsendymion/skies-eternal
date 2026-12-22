#!/usr/bin/env python3
"""Lists functions whose parameter is a record with pointers in one source's declaration and bare
pointers in another's: the two disagree about the stride in this build (see casts.py)."""
import multiprocessing, os
import widen, casts
from widen import K, T, ci


def visit(args):
    path, flags = args
    tu = ci.Index.create().parse(path, args=flags, options=0)
    found = set()
    for c in tu.cursor.walk_preorder():
        if c.kind == K.FUNCTION_DECL and c.type.kind == T.FUNCTIONPROTO:
            f = c.extent.start.file
            name = os.path.normpath(f.name) if f else ""
            if name.startswith(widen.SRC):
                for i, t in enumerate([c.result_type] + list(c.type.argument_types())):
                    s = casts.sort_of(t)
                    if s:
                        found.add((c.spelling, i, s, t.spelling, f"{name[len(widen.SRC):]}:{c.extent.start.line}"))
    return found


if __name__ == "__main__":
    groups = {}
    with multiprocessing.Pool(max(2, os.cpu_count() - 4)) as pool:
        for part in pool.imap_unordered(visit, widen.port_jobs(), 4):
            for name, i, s, t, at in part:
                groups.setdefault((name, i), {}).setdefault(s, set()).add((t, at))
    for (name, i), sorts in sorted(groups.items()):
        if len(sorts) > 1:
            print(name, "result" if i == 0 else f"parameter {i}", {s: sorted(v)[:3] for s, v in sorts.items()})
