#!/usr/bin/env python3
"""Inventory the record types each game source declares (decision 0035, point 8).

    python3 tools/port/recordinventory.py        writes build/naming/inv.json

Per source: every struct and union with its size and its members (name, host offset, type,
size, pointee). globalmerge.py reads it for the members a view declares but never uses, so
a merged type keeps their names and the record's size. Needs a configured units-only build
and libclang.
"""
import sys, json
from pathlib import Path
from multiprocessing import Pool
sys.path.insert(0, 'tools/port')
from taskviews import compile_args
import clang.cindex as ci
ROOT = Path('.').resolve()
BUILD = ROOT/'build/units-only'
def one(src):
    src = Path(src)
    try:
        args = compile_args(BUILD, src)
    except Exception as e:
        return str(src), None
    if args is None: return str(src), None
    idx = ci.Index.create()
    tu = idx.parse(str(src), args=args)
    recs = {}
    def visit(c):
        for ch in c.get_children():
            if ch.kind in (ci.CursorKind.STRUCT_DECL, ci.CursorKind.UNION_DECL) and ch.is_definition():
                t = ch.type
                name = t.spelling
                fields = []
                def members(rt):
                    for f in rt.get_fields():
                        if not f.spelling or '(anonymous' in f.spelling or '(unnamed' in f.spelling:      # an anonymous struct or union: its members are the record's
                            yield from members(f.type.get_canonical())
                        else:
                            yield f
                for f in members(t):
                    try: off = t.get_offset(f.spelling)
                    except Exception: off = -1
                    ft = f.type
                    pointee = None
                    ct = ft.get_canonical()
                    if ct.kind == ci.TypeKind.POINTER:
                        pointee = ct.get_pointee().get_canonical().spelling
                    fields.append([f.spelling, off//8 if off>=0 else -1, ft.spelling, ft.get_size(), pointee])
                loc = ch.location
                recs[name] = dict(file=str(loc.file) if loc.file else None, line=loc.line, size=t.get_size(), fields=fields)
            if ch.kind in (ci.CursorKind.STRUCT_DECL, ci.CursorKind.UNION_DECL, ci.CursorKind.TYPEDEF_DECL):
                visit(ch)
    visit(tu.cursor)
    return str(src.relative_to(ROOT)), recs
if __name__ == '__main__':
    srcs = [e['file'] for e in json.load(open(BUILD/'compile_commands.json'))]
    srcs = [s for s in srcs if '/src/game/' in s or '/src/engine/' in s]
    with Pool(4) as p:
        out = dict(p.map(one, srcs, chunksize=4))
    json.dump(out, open('build/naming/inv.json','w'))
    print(len(out), sum(len(v or {}) for v in out.values()))
