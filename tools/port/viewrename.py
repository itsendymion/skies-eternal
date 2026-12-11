#!/usr/bin/env python3
"""Name a view type for its function instead of the function's address.

    python3 tools/port/viewrename.py check|apply [SOURCE ...]

The decomp named each function's view of a record for the function's address
(`Fn80011400Object`, `State_800B676C`, `MapState801E5608`). Where the address is a function
the port has named (config/names.json), the type takes the function's name in its place:
`BattleCharacterUnfadeObject`. Only types a source declares for itself are renamed (a
shared header's types have real names), and only where the new name is not already an
identifier in the source or a type in a shared header. An address the table does not name
is left. A rename changes no code: prove it with `samecode.py --asm` and regenerate
config/retail_data.json (its type spellings).
"""
import json, re, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
names = dict(json.load(open(ROOT / 'config/names.json'))['names'])
ADDR = re.compile(r'^(?:(?P<pre>[A-Za-z]\w*?)_?)?(?:Fn|fn_?)?_?(?P<addr>8[0-9A-Fa-f]{7})_?(?P<post>[A-Za-z]\w*)?$')
TYPE = re.compile(r'\}\s*(\w+)\s*;|\b(?:struct|union)\s+(\w+)\s*\{')
def camel(n): return ''.join(w[:1].upper() + w[1:] for w in n.split('_') if w)
def new_name(old):
    m = ADDR.match(old)
    if not m: return None
    fn = names.get(m.group('addr').upper())
    if not fn: return None
    pre, post = m.group('pre') or '', m.group('post') or ''
    if pre in ('Fn', 'fn'): pre = ''
    stem = (pre + post) or 'Record'
    return camel(fn) + stem[:1].upper() + stem[1:]
def main():
    mode = sys.argv[1]; only = sys.argv[2:]
    shared = set()
    for h in (ROOT / 'src').rglob('*.h'):
        shared |= {a or b for a, b in TYPE.findall(h.read_text(errors='replace'))}
    total = left = 0
    for src in sorted(p for d in ('src/game', 'src/engine') for p in (ROOT / d).rglob('*.c')):
        if only and str(src.relative_to(ROOT)) not in only: continue
        text = src.read_text()
        idents = set(re.findall(r'\b[A-Za-z_]\w*\b', text))
        mine = {a or b for a, b in TYPE.findall(text)}
        plan = {}
        for old in sorted(mine):
            new = new_name(old)
            if not new: continue
            if new in idents or new in shared or new in plan.values(): left += 1; continue
            plan[old] = new
        if not plan: continue
        total += len(plan)
        if mode == 'apply':
            text = re.sub(r'\b(' + '|'.join(map(re.escape, sorted(plan, key=len, reverse=True))) + r')\b', lambda m: plan[m.group(1)], text)
            src.write_text(text)
    print(f'viewrename: {total} type(s) {"renamed" if mode == "apply" else "to rename"}; {left} left (the new name is taken)')
if __name__ == '__main__': main()
