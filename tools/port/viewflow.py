#!/usr/bin/env python3
"""viewflow.py scan: which local record views are the same record, by following typed
pointers: a cast from one view's pointer to another's, and one function's parameter or
result declared with different views in different sources. Writes build/naming/viewflow.json."""
import sys, json, collections, re
from pathlib import Path
from multiprocessing import Pool
sys.path.insert(0, 'tools/port')
from taskviews import compile_args
import clang.cindex as ci
K = ci.CursorKind; T = ci.TypeKind
ROOT = Path('.').resolve(); BUILD = ROOT/'build/units-only'
def rec_of_ptr(t):
    c = t.get_canonical()
    if c.kind != T.POINTER: return None
    p = c.get_pointee().get_canonical()
    if p.kind != T.RECORD: return None
    d = p.get_declaration()
    if not d.location.file: return None
    f = str(d.location.file)
    if '/src/' not in f: return None
    name = p.spelling.replace('struct ', '').replace('union ', '')
    if '(' in name: return None
    return (name, f, d.location.line, p.get_size())
def one(src):
    try: args = compile_args(BUILD, Path(src))
    except Exception: return src, None
    if args is None: return src, None
    tu = ci.Index.create().parse(src, args=args)
    casts = collections.Counter(); sigs = {}; fn = [None]; where = collections.defaultdict(set)
    def strip(c):
        while c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
            ch = list(c.get_children())
            if len(ch) != 1: break
            c = ch[0]
        return c
    def visit(c):
        for ch in c.get_children():
            if ch.location.file is None or '/src/' not in str(ch.location.file): continue
            if ch.kind == K.FUNCTION_DECL:
                ft = ch.type
                if ft.kind == T.FUNCTIONPROTO:
                    key = ch.spelling if ch.storage_class != ci.StorageClass.STATIC else None
                    if key:
                        r = rec_of_ptr(ft.get_result())
                        if r: sigs.setdefault((key, -1), set()).add(r)
                        for i, a in enumerate(ft.argument_types()):
                            r = rec_of_ptr(a)
                            if r: sigs.setdefault((key, i), set()).add(r)
                if ch.is_definition():
                    fn[0] = ch.spelling; visit(ch); fn[0] = None
                continue
            if ch.kind == K.CSTYLE_CAST_EXPR:
                to = rec_of_ptr(ch.type)
                kids = list(ch.get_children())
                if to and kids:
                    fr = rec_of_ptr(strip(kids[-1]).type)
                    if fr and fr[:3] != to[:3]: casts[(fr, to)] += 1
            if fn[0] and ch.kind in (K.VAR_DECL, K.PARM_DECL, K.CSTYLE_CAST_EXPR, K.MEMBER_REF_EXPR, K.DECL_REF_EXPR):
                r = rec_of_ptr(ch.type)
                if r: where[r].add(fn[0])
            visit(ch)
    visit(tu.cursor)
    return src, dict(casts=[[list(a), list(b), n] for (a, b), n in casts.items()],
                     sigs=[[k[0], k[1], [list(r) for r in v]] for k, v in sigs.items()],
                     where=[[list(r), sorted(f)] for r, f in where.items()])
if __name__ == '__main__':
    srcs = sorted(str(p) for d in ('src/game', 'src/engine') for p in (ROOT/d).rglob('*.c'))
    with Pool(8) as p: res = p.map(one, srcs, chunksize=4)
    Path('build/naming').mkdir(parents=True, exist_ok=True)
    json.dump(res, open('build/naming/viewflow.json', 'w'))
    print(len(res), 'sources', sum(1 for _, r in res if r is None), 'unparsed')
