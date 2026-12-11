#!/usr/bin/env python3
"""Trace the per-function views of each global's record (decision 0035, point 8).

    python3 tools/port/globalviews.py scan       writes build/naming/gviews.json

For every game global: the local view types a source casts onto it (`(V *)&G`), onto what
it points at (`*(V **)&G`) or declares it as (`extern V G`), every member use of those
views, and the uses of a view that were not traced to that global (the view is then also
used for something else and is left alone unless asked for). Tracing, not shape, decides
which views belong together. Needs a configured units-only build and libclang.
"""
import sys, json, collections, re
from pathlib import Path
from multiprocessing import Pool
sys.path.insert(0, 'tools/port')
from taskviews import compile_args
import clang.cindex as ci
K = ci.CursorKind; T = ci.TypeKind
ROOT = Path('.').resolve(); BUILD = ROOT/'build/units-only'
WRAP = (K.PAREN_EXPR, K.UNEXPOSED_EXPR, K.CSTYLE_CAST_EXPR)

def rec_of(t):
    """(name, file, line) of the record a type is, or points at (one level)."""
    c = t.get_canonical()
    if c.kind == T.POINTER: c = c.get_pointee().get_canonical()
    if c.kind != T.RECORD: return None
    d = c.get_declaration()
    if d.location.file is None: return None
    return (re.sub(r'^(struct|union) ', '', c.spelling), str(d.location.file), d.location.line)

def first_tok(c):
    for t in c.get_tokens(): return t.spelling
    return None

def analyse(src):
    args = compile_args(BUILD, Path(src))
    tu = ci.Index.create().parse(src, args=args)
    views = collections.defaultdict(set)      # kind -> {(name,file,line)}
    uses = []                                  # (kind|None, view, offset, type, canon, size, field, line, fn, isptr, pointee_is_record)
    for fn in tu.cursor.get_children():
        if fn.kind != K.FUNCTION_DECL or not fn.is_definition(): continue
        if not fn.location.file or str(fn.location.file) != src: continue
        var = {}
        def note(kind, t):
            r = rec_of(t)
            if r and kind and r[1] == src: views[kind].add(r)
        def gname(c):
            # a DECL_REF to a global variable defined outside functions
            if c.kind == K.DECL_REF_EXPR and c.referenced is not None and c.referenced.kind == K.VAR_DECL \
                    and c.referenced.semantic_parent is not None and c.referenced.semantic_parent.kind == K.TRANSLATION_UNIT:
                return c.spelling
            return None
        def strip(c):
            while c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR) and list(c.get_children()):
                c = list(c.get_children())[-1]
            return c
        def kind(c):
            """kinds: 'G:obj' = pointer to global G's storage; 'G:ptr' = pointer to what G points at."""
            k = c.kind
            if k in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
                ch = list(c.get_children())
                return kind(ch[-1]) if ch else None
            if k == K.CSTYLE_CAST_EXPR:
                ch = list(c.get_children())
                if not ch: return None
                r = kind(ch[-1])
                if r and r.endswith(':addr'):
                    # (V *)&G -> G:obj ; (V **)&G -> stays addr until dereferenced
                    ct = c.type.get_canonical()
                    if ct.kind == T.POINTER and ct.get_pointee().get_canonical().kind == T.RECORD:
                        r = r[:-5] + ':obj'; note(r, c.type); return r
                    return r
                if r: note(r, c.type)
                return r
            if k == K.UNARY_OPERATOR:
                ch = list(c.get_children())
                if not ch: return None
                op = first_tok(c)
                inner = strip(ch[0])
                if op == '&':
                    g = gname(inner)
                    if g:
                        if inner.type.get_canonical().kind == T.RECORD:
                            note(g + ':obj', inner.type); return g + ':obj'
                        return g + ':addr'
                    return None
                if op == '*':
                    r = kind(ch[0])
                    if r and r.endswith(':addr'):
                        # *(V **)&G : the pointer G holds
                        ct = c.type.get_canonical()
                        if ct.kind == T.POINTER and ct.get_pointee().get_canonical().kind == T.RECORD:
                            r = r[:-5] + ':ptr'; note(r, c.type); return r
                    return None
                return None
            if k == K.DECL_REF_EXPR:
                d = c.referenced
                if d is None: return None
                if d.hash in var: return var[d.hash]
                g = gname(c)
                if g:
                    ct = c.type.get_canonical()
                    if ct.kind == T.POINTER and ct.get_pointee().get_canonical().kind == T.RECORD:
                        note(g + ':ptr', c.type); return g + ':ptr'
                return None
            if k == K.BINARY_OPERATOR:
                sub = list(c.get_children())
                if len(sub) == 2:
                    toks = [t.spelling for t in c.get_tokens()]; lt = [t.spelling for t in sub[0].get_tokens()]
                    if len(toks) > len(lt) and toks[len(lt)] == '=': return kind(sub[1])
                return None
            return None
        def member(c):
            ch = list(c.get_children())
            if not ch or c.referenced is None: return
            base = ch[0]
            bt = base.type.get_canonical()
            direct = bt.kind == T.RECORD
            r = rec_of(base.type)
            if not r or r[1] != src: return
            bk = None
            if direct:
                g = gname(strip(base))
                if g: bk = g + ':obj'; views[bk].add(r)
            else:
                bk = kind(base)
                if bk and bk.endswith(':addr'): bk = None
            f = c.referenced
            try: off = f.get_field_offsetof() // 8
            except Exception: return
            ft = f.type; cf = ft.get_canonical()
            pointee_rec = cf.kind == T.POINTER
            uses.append((bk, list(r), off, ft.spelling, cf.spelling, cf.get_size(), f.spelling, c.location.line, fn.spelling,
                         cf.kind == T.POINTER, cf.kind == T.RECORD or (cf.kind == T.CONSTANTARRAY and cf.element_type.get_canonical().kind == T.RECORD)))
        def walk(c, record):
            for ch in c.get_children():
                if ch.kind == K.VAR_DECL:
                    sub = [x for x in ch.get_children() if x.kind.is_expression()]
                    if sub:
                        r = kind(sub[-1])
                        if r and not r.endswith(':addr'):
                            var[ch.hash] = r if var.get(ch.hash, r) == r else 'conflict'
                            note(r, ch.type)
                elif ch.kind == K.BINARY_OPERATOR:
                    sub = list(ch.get_children())
                    if len(sub) == 2 and sub[0].kind == K.DECL_REF_EXPR:
                        toks = [t.spelling for t in ch.get_tokens()]; lt = [t.spelling for t in sub[0].get_tokens()]
                        if len(toks) > len(lt) and toks[len(lt)] == '=':
                            r = kind(sub[1]); d = sub[0].referenced
                            if r and not r.endswith(':addr') and d is not None and d.semantic_parent is not None and d.semantic_parent.kind != K.TRANSLATION_UNIT:
                                var[d.hash] = r if var.get(d.hash, r) == r else 'conflict'
                                note(r, sub[0].type)
                elif ch.kind == K.MEMBER_REF_EXPR and record:
                    member(ch)
                elif ch.kind.is_expression() and not record:
                    kind(ch)
                walk(ch, record)
        for _ in range(3):
            before = dict(var); walk(fn, False)
            if var == before: break
        walk(fn, True)
    return src, {k: sorted(map(list, v)) for k, v in views.items()}, uses

if __name__ == '__main__':
    srcs = [e['file'] for e in json.load(open(BUILD/'compile_commands.json')) if '/src/game/' in e['file'] or '/src/engine/' in e['file']]
    with Pool(4) as p: res = p.map(analyse, srcs, chunksize=2)
    json.dump(res, open('build/naming/gviews.json', 'w'))
    fam = collections.defaultdict(set)
    for src, views, uses in res:
        for k, vs in views.items():
            for v in vs: fam[k].add(tuple(v))
    print(len(fam), sum(len(v) for v in fam.values()))
    for k, vs in sorted(fam.items(), key=lambda kv: -len(kv[1]))[:40]: print(len(vs), k)
