#!/usr/bin/env python3
"""Name numbered parameters (`arg0`) for what their callers pass.

    python3 tools/port/argnames.py scan            writes build/naming/argnames.json
    python3 tools/port/argnames.py check|apply

The decomp left a parameter it did not understand as `argN`. Where the function's callers
agree on what they pass there (a variable or member called `slot` at two call sites or
more, and at six in ten of the sites that pass a named thing), the parameter takes that
name, in the definition and in its declarations. Nothing is renamed on a guess: a generic
name (`value`, `temp`, a name ending in a number) does not count, and a name already used
in the function, or by a global, function, macro or type its source can see, is left.
Renames only: prove with `samecode.py --asm`.
"""
import sys, json, collections, re
from pathlib import Path
from multiprocessing import Pool
sys.path.insert(0, str(Path(__file__).resolve().parent))
from taskviews import compile_args
import clang.cindex as ci
K = ci.CursorKind
ROOT = Path(__file__).resolve().parents[2]; BUILD = ROOT / 'build/units-only'
OUT = ROOT / 'build/naming/argnames.json'
ARG = re.compile(r'^arg\d+$')
GENERIC = re.compile(r'^(arg\d*|a\d*|v\d*|p\d*|var\w*|temp\w*|tmp\w*|value\w*|val|result\w*|ret|local\w*|unk\w*|field\w*|ptr\w*|pointer|data\w*|i|j|k|n|x|y|z|w|this|self|param\w*|out\w*|in|input|unused\w*|pad\w*|word\w*|byte\w*|flag|flags|state|object|obj|entry|record|node|item|index|count|size|base|buffer|buf|\w*\d)$', re.I)
def strip(c):
    while c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR, K.CSTYLE_CAST_EXPR) or (c.kind == K.UNARY_OPERATOR):
        ch = list(c.get_children())
        if not ch: break
        c = ch[-1]
    return c
def one(src):
    try: args = compile_args(BUILD, Path(src))
    except Exception: return None
    if args is None: return None
    tu = ci.Index.create().parse(src, args=args)
    calls = []; defs = []
    def key(f): return f.spelling if f.storage_class != ci.StorageClass.STATIC else f'{src}:{f.spelling}'
    def walk(c):
        for ch in c.get_children():
            if ch.location.file is None or '/src/' not in str(ch.location.file): continue
            if ch.kind == K.FUNCTION_DECL and str(ch.location.file) == src:
                params = [p for p in ch.get_children() if p.kind == K.PARM_DECL]
                if any(ARG.match(p.spelling) for p in params):
                    defs.append([key(ch), ch.is_definition(), ch.extent.start.offset, ch.extent.end.offset, [p.spelling for p in params]])
            if ch.kind == K.CALL_EXPR and ch.referenced is not None and ch.referenced.kind == K.FUNCTION_DECL:
                for i, a in enumerate(ch.get_arguments()):
                    a = strip(a)
                    if a.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and a.spelling:
                        calls.append([key(ch.referenced), i, a.spelling])
            walk(ch)
    walk(tu.cursor)
    return src, calls, defs
def scan():
    srcs = sorted(str(p) for d in ('src/game', 'src/engine') for p in (ROOT / d).rglob('*.c'))
    with Pool(8) as p: res = [r for r in p.map(one, srcs, chunksize=4) if r]
    OUT.parent.mkdir(parents=True, exist_ok=True); json.dump(res, open(OUT, 'w'))
    print(len(res), 'sources')
def plan():
    res = json.load(open(OUT))
    votes = collections.defaultdict(collections.Counter)
    for src, calls, defs in res:
        for f, i, name in calls: votes[(f, i)][name] += 1
    names = json.load(open(ROOT / 'config/names.json'))
    taken_all = set(dict(names["names"]).values()) | {v["name"] for v in dict(names["data"]).values()}
    out = collections.defaultdict(list); n = 0
    for src, calls, defs in res:
        text = Path(src).read_text()
        idents = collections.Counter(re.findall(r'\b[A-Za-z_]\w*\b', text))
        # a macro body that says `arg1` means the caller's parameter of that name
        in_macros = set(re.findall(r'\barg\d+\b', ' '.join(re.findall(r'^[ \t]*#[ \t]*define(?:[^\n\\]|\\\n|\\.)*', text, re.M))))
        for f, is_def, start, end, params in defs:
            body = set(re.findall(r'\b[A-Za-z_]\w*\b', text[start:end]))
            chosen = {}
            for i, p in enumerate(params):
                if not ARG.match(p) or p in in_macros: continue
                v = votes.get((f, i))
                if not v: continue
                good = [(nm, c) for nm, c in v.most_common() if not GENERIC.match(nm) and len(nm) >= 3 and not re.search(r'_[0-9A-Fa-f]{2,4}$', nm)]
                if not good: continue
                nm, c = good[0]
                if c < 2 or c * 10 < 6 * sum(v.values()): continue
                if nm in taken_all or nm in chosen.values() or nm in params: continue
                if is_def and nm in body: continue
                # a name the source uses outside this function may be a global, macro or type
                if not is_def and nm in body: continue
                if idents[nm] and not is_def: pass
                if nm in idents and re.search(r'^\s*(?:extern\s+|static\s+|#define\s+)[^;(\n]*\b%s\b' % re.escape(nm), text, re.M): continue
                chosen[p] = nm
            if chosen: out[src].append([start, end, chosen, f]); n += len(chosen)
    return out, n
def main():
    mode = sys.argv[1]
    if mode == 'scan': return scan()
    out, n = plan()
    if mode == 'apply':
        for src, edits in out.items():
            text = Path(src).read_text()
            data = text.encode()
            for start, end, chosen, f in sorted(edits, reverse=True):
                seg = data[start:end].decode()
                seg = re.sub(r'\b(' + '|'.join(chosen) + r')\b', lambda m: chosen[m.group(1)], seg)
                data = data[:start] + seg.encode() + data[end:]
            Path(src).write_text(data.decode())
    print(f'argnames: {n} parameter(s) {"renamed" if mode == "apply" else "to rename"} in {len(out)} source(s)')
    if mode == 'check':
        c = collections.Counter(nm for e in out.values() for _, _, ch, _ in e for nm in ch.values())
        print(c.most_common(40))
if __name__ == '__main__': main()
