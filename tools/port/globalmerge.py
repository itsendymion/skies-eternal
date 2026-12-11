#!/usr/bin/env python3
"""Give one global's record one shared type, built from its traced views.

    python3 tools/port/globalmerge.py GLOBAL:obj|ptr TypeName [--all] [--dry]

Reads build/naming/gviews.json and inv.json (globalviews.py, recordinventory.py), writes
src/game/include/<global>.h and merges the views into it with viewmerge.py. The type keeps
every member a view declared (filler aside) at its host offset, the largest view's size,
and both readings of a member the views read two ways (an anonymous union, so unoptimised
code stays the same). A member keeps the name the views gave it; where they gave none, or
disagree, it is named for its offset. --all also takes views with untraced uses; --dry
prints the type. Prove the result with `samecode.py --asm`, regenerate
config/retail_data.json and take back a merge that changes a symbol's ops.
"""
import sys, json, collections, re, subprocess
from pathlib import Path
kind, tname = sys.argv[1:3]
ALL = '--all' in sys.argv; DRY = '--dry' in sys.argv
gname, mode = kind.split(':')
res = json.load(open('build/naming/gviews.json'))
GENERIC = {'field', 'value', 'values', 'unk', 'unknown', 'pad', 'word', 'words', 'byte', 'bytes', 'half', 'data', 'ptr', 'member', 'var', 'reserved', 'unused', 'raw', 'gap', 'f', 'u', 's', 'unk0', 'float', 'int', 'short', 'flag', 'flags', 'state', 'x', 'y', 'z'}
views = {}; unproven = collections.defaultdict(list)
for src, vs, uses in res:
    for v in vs.get(kind, []):
        if re.match(r'^\w+$', v[0]): views[tuple(v)] = []
for src, vs, uses in res:
    for u in uses:
        v = tuple(u[1])
        if v in views:
            if u[0] == kind: views[v].append(u)
            else: unproven[v].append(u)
amb = {v for v in views if unproven[v]}
use = [v for v in views if ALL or v not in amb]
cand = collections.defaultdict(lambda: [0, collections.defaultdict(set)])
for v in use:
    for u in views[v] + unproven[v]:
        bk, _, off, tsp, canon, size, fname, line, fn, isptr, isrec = u
        if isrec and canon not in ('Vec3f', 'struct Vec3f'): continue
        if '(' in canon: continue
        canon = canon.replace('struct ', '')
        base = re.sub(r'(\[\d+\])+$', '', canon.replace('struct ', '')).strip()
        if not isptr and base not in ('signed char', 'unsigned char', 'char', 'short', 'unsigned short', 'int', 'unsigned int', 'float', 'double', 'long long', 'unsigned long long', 'Vec3f'): continue
        if isptr: canon, size = 'void *', 8
        c = cand[(off, canon, size)]; c[0] += 1; c[1][fname].add(v[0])
inv = json.load(open('build/naming/inv.json'))
byloc = {}
for srcp, recs in inv.items():
    for n, d in (recs or {}).items():
        if d['file']: byloc[(d['file'], d['line'])] = d
TD = {'u8': 'unsigned char', 's8': 'signed char', 'u16': 'unsigned short', 's16': 'short', 'u32': 'unsigned int', 's32': 'int', 'f32': 'float', 'f64': 'double', 'BattleVec3': 'Vec3f', 'uint': 'unsigned int', 'ushort': 'unsigned short', 'uchar': 'unsigned char'}
SCAL = ('signed char', 'unsigned char', 'char', 'short', 'unsigned short', 'int', 'unsigned int', 'float', 'double', 'long long', 'unsigned long long', 'Vec3f', 'GuestPtr')
FILL = re.compile(r'^_?(pad|padding|unk|unknown|gap|unused|reserved|filler|data|raw|bytes?|dummy|skip|rest|tail|head|_)\w*$', re.I)
maxsize = 0; declared = set()
for v in use:
    d = byloc.get((v[1], v[2]))
    if not d: continue
    maxsize = max(maxsize, d['size'])
    for fname, off, tsp, size, pointee in d['fields']:
        if off < 0 or size <= 0 or not fname: continue
        m = re.match(r'^(.*?)((?:\[\d+\])*)$', tsp.replace('struct ', '').strip())
        base, dims = m.group(1).strip(), m.group(2)
        base = TD.get(base, base)
        isptr = base.endswith('*')
        if isptr:
            if dims: continue
            canon, size = 'void *', 8
        else:
            if base not in SCAL: continue
            if dims and base in ('unsigned char', 'char', 'signed char') and FILL.match(fname): continue
            canon = base + dims
        c = cand[(off, canon, size)]; c[1][fname].add(v[0]); declared.add((off, canon, size))
for k in declared: cand[k][0] += 0.5
for (off, canon, size) in list(cand):
    if canon == 'GuestPtr' and (off, 'unsigned int', 4) in cand:
        o = cand.pop((off, 'unsigned int', 4)); cand[(off, canon, size)][0] += o[0]
        for f_, vs_ in o[1].items(): cand[(off, canon, size)][1][f_] |= vs_
acc = []
def elem(canon):
    c = canon.replace('struct ', '')
    if c == 'Vec3f': return 'float', 4
    m = re.match(r'^(.*?)\[(\d+)\]$', c)
    if m and '[' not in m.group(1):
        n = int(m.group(2))
        return m.group(1).strip(), None
    return None
items = sorted(cand.items(), key=lambda kv: (-kv[1][0], kv[0][0]))
def overl(a, off, size): return not (off + size <= a[0] or a[0] + a[2] <= off)
# aggregates first, where every scalar they cover reads one of their elements
for (off, canon, size), (n, names) in items:
    e = elem(canon)
    if not e or size <= 0: continue
    et = e[0]; es = {'GuestPtr': 4, 'float': 4, 'int': 4, 'unsigned int': 4, 'short': 2, 'unsigned short': 2, 'signed char': 1, 'unsigned char': 1, 'char': 1}.get(et)
    if not es: continue
    ok = True
    for (o2, c2, s2), _ in items:
        if (o2, c2, s2) == (off, canon, size) or not overl((off, canon, size), o2, s2): continue
        if elem(c2):
            if (o2, s2) != (off, size): ok = False; break
            continue
        if c2 != et or (o2 - off) % es or s2 != es: ok = False; break
    if not ok: continue
    if any(overl(a, off, size) and not (a[0] == off and a[2] == size) for a in acc): continue
    acc.append((off, canon, size, n, names))
for (off, canon, size), (n, names) in items:
    if size <= 0 or (off, canon, size) in [(a[0], a[1], a[2]) for a in acc]: continue
    clash = [a for a in acc if overl(a, off, size)]
    if clash and not all(a[0] == off and a[2] == size for a in clash): continue
    acc.append((off, canon, size, n, names))
acc.sort(key=lambda a: (a[0], -a[3]))
def stem_of(fname, off):
    m = re.match(r'^(.*?)_?0*%X$' % off, fname, re.I) if off or re.search(r'_?0+$', fname) else None
    s = m.group(1) if m else fname
    if off == 0: s = re.sub(r'_?0+$', '', fname)
    return s.rstrip('_')
def decl(canon, name):
    canon = canon.replace('struct ', '')
    m = re.match(r'^(.*?)((?:\[\d+\])+)$', canon)
    if m: return f'{m.group(1).strip()} {name}{m.group(2)}'
    if canon == 'void *': return f'void *{name}'
    return f'{canon} {name}'
NAMELOG = []; used = set(); lines = []; asserts = []; at = 0; i = 0
TAG = {'GuestPtr': 'guest', 'signed char': 's8', 'unsigned char': 'u8', 'char': 'char', 'short': 's16', 'unsigned short': 'u16', 'int': 's32', 'unsigned int': 'u32', 'float': 'f32', 'void *': 'ptr', 'Vec3f': 'vec'}
while i < len(acc):
    grp = [acc[i]]; i += 1
    while i < len(acc) and acc[i][0] == grp[0][0]: grp.append(acc[i]); i += 1
    off, size = grp[0][0], grp[0][2]
    if off < at: continue
    if off > at: lines.append(f'    unsigned char pad_{at:02X}[0x{off - at:X}];')
    # name from the group's views together
    stems = collections.Counter()
    for g in grp:
        for fname, vs in g[4].items(): stems[stem_of(fname, off)] += len(vs)
    top, cnt = stems.most_common(1)[0]
    low = top.lower()
    if not re.match(r'^[A-Za-z_]\w*$', top or ''): top, low = 'field', 'field'
    good = [(s_, c_) for s_, c_ in stems.most_common() if s_ and len(s_) > 2 and s_.lower() not in GENERIC and not FILL.match(s_) and not re.search(r'\d$', s_) and re.match(r'^[A-Za-z_]\w*$', s_)]
    if good and (len(good) == 1 or good[0][1] > good[1][1]) and good[0][0] not in used: name = good[0][0]
    else:
        if good: top = good[0][0]
        name = f'{top}_{off:02X}'
    NAMELOG.append((off, name, dict(stems)))
    while name in used: name += '_'
    parts = []
    for j, g in enumerate(grp):
        nm = name if j == 0 else f"{name}_{TAG.get(g[1].replace('struct ', ''), 'alt%d' % j) if '[' not in g[1] else ('xyz' if any('Vec3f' in x[1] for x in grp) else 'array' + ('' if j == 1 else str(j)))}"
        while nm in used: nm += '_'
        used.add(nm); parts.append(decl(g[1], nm))
    if len(parts) == 1: lines.append(f'    {parts[0]};')
    else: lines.append('    union { ' + '; '.join(parts) + '; };')
    asserts.append((name, off)); at = off + size
if not asserts: print('merged 0 (no members)'); sys.exit(0)
if maxsize > at: lines.append(f'    unsigned char tail_{at:02X}[0x{maxsize - at:X}];')
what = subprocess.run(['python3', 'tools/port/names.py', 'find', gname], capture_output=True, text=True).stdout.split('\n')[0]
what = re.sub(r'^\S+\s+\S+\s+', '', what).strip()
hname = f'{gname}.h'
guard = 'SKIES_' + gname.upper() + '_H'
needs_vec = any('Vec3f' in a[1] for a in acc); needs_guest = any('GuestPtr' in a[1] for a in acc)
hdr = f'''/*
 * {tname}: {"what " + gname + " points at" if mode == "ptr" else "the record at " + gname}.
 * {what}
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto {gname} itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef {guard}
#define {guard}

{'#include "vec3f.h"' + chr(10) + chr(10) if needs_vec else ''}{'#include "guest.h"' + chr(10) + chr(10) if needs_guest else ''}typedef struct {tname} {{
''' + '\n'.join(lines) + f'''
}} {tname};

''' + '\n'.join(f'_Static_assert(__builtin_offsetof({tname}, {n}) == 0x{o:X}, "{gname} +0x{o:X}");' for n, o in asserts) + '\n\n#endif\n'
print(f'{kind}: {len(views)} views, {len(amb)} with untraced uses, {len(use)} taken, {len(acc)} members')
if DRY: print(hdr[:3000]); sys.exit(0)
Path('src/game/include/' + hname).write_text(hdr)
by = collections.defaultdict(list)
for v in use: by[v[1]].append(v[0])
tot = 0; left = []
for f, names in sorted(by.items()):
    names = sorted(set(names))
    r = subprocess.run(['python3', 'tools/port/viewmerge.py', tname, f"{f}:{','.join(names)}", '--include', hname, '--dry-run'], capture_output=True, text=True)
    if r.returncode: left.append(f'{f}: viewmerge failed: {r.stderr[-300:]}'); continue
    bad = set(re.findall(r'signedness differs \(check the machine code\): (\w+)\.', r.stdout))
    lf = [l.strip() for l in r.stdout.split('\n') if 'left as it is' in l or 'not defined' in l or 'its typedef' in l]
    left += lf + [f'{f}: {b} skipped: signedness' for b in bad]
    good = [n for n in names if n not in bad and not any(re.search(r': %s[ :]' % re.escape(n), l) for l in lf)]
    if good:
        r2 = subprocess.run(['python3', 'tools/port/viewmerge.py', tname, f"{f}:{','.join(good)}", '--include', hname], capture_output=True, text=True)
        m = re.search(r'viewmerge: (\d+) view', r2.stdout); tot += int(m.group(1)) if m else 0
        if not m: left.append(f'{f}: {r2.stderr[-300:]}')
print('merged', tot, 'left', len(left), 'ambiguous', len(amb))
open(f'build/naming/gleft_{gname}.txt', 'w').write('\n'.join(left) + '\n' + '\n'.join(f'AMBIGUOUS {v[0]} {v[1].split("/")[-1]} ' + ' '.join(f'{u[8]}:{u[7]}' for u in unproven[v][:4]) for v in amb) + '\n')
