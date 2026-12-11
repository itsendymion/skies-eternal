#!/usr/bin/env python3
"""Give one record a shared type from a list of its views, and merge them into it.

    python3 tools/port/familymerge.py JOB.json [--dry]

JOB.json: {"type": "FieldActor", "header": "field_actor.h", "about": "one line",
           "views": [[name, file, line], ...], "extend": true|false}

Like globalmerge.py, for views grouped another way (viewflow.py: a pointer to one view
cast to another's, or one function's parameter declared with both). With "extend", the
header exists and was generated: its type's members are kept (it counts as a view) and
the header is written again. With "target_only" the header is hand-written and is left
alone: views that fit the type merge, the rest stay. Without either the header is new. The type keeps every member a
view declares (filler aside) at its host offset, the largest view's size, and both readings
of a member read two ways. Prove with `samecode.py --asm`.
"""
import sys, json, collections, re, subprocess
from pathlib import Path
job = json.load(open(sys.argv[1])); DRY = '--dry' in sys.argv
tname, hname = job['type'], job['header']
inv = json.load(open('build/naming/inv.json'))
byloc = {}; byname = {}
for srcp, recs in inv.items():
    for n, d in (recs or {}).items():
        if d['file']:
            byloc[(d['file'], d['line'])] = d
            byname.setdefault(n.replace('struct ', ''), d)
TD = {'u8': 'unsigned char', 's8': 'signed char', 'u16': 'unsigned short', 's16': 'short', 'u32': 'unsigned int', 's32': 'int', 'f32': 'float', 'f64': 'double', 'BattleVec3': 'Vec3f', 'uint': 'unsigned int', 'ushort': 'unsigned short', 'uchar': 'unsigned char'}
SCAL = ('signed char', 'unsigned char', 'char', 'short', 'unsigned short', 'int', 'unsigned int', 'float', 'double', 'long long', 'unsigned long long', 'Vec3f', 'GuestPtr')
ES = {'GuestPtr': 4, 'float': 4, 'int': 4, 'unsigned int': 4, 'short': 2, 'unsigned short': 2, 'signed char': 1, 'unsigned char': 1, 'char': 1}
FILL = re.compile(r'^_?(pad|padding|unk|unknown|gap|unused|reserved|filler|data|raw|bytes?|dummy|skip|rest|tail|head|_)\w*$', re.I)
GENERIC = {'field', 'value', 'values', 'unk', 'unknown', 'pad', 'word', 'words', 'byte', 'bytes', 'half', 'data', 'ptr', 'member', 'var', 'reserved', 'unused', 'raw', 'gap', 'float', 'int', 'short', 'flag', 'flags', 'state'}
cand = collections.defaultdict(lambda: [0, collections.defaultdict(set)])
maxsize = 0
views = [tuple(v) for v in job['views']]
sources = [(v, byloc.get((v[1], v[2]))) for v in views]
if job.get('extend'): sources.append(((tname, 'header', 0), byname.get(tname)))
for v, d in sources:
    if not d: continue
    weight = 100 if v[1] == 'header' else 1
    maxsize = max(maxsize, d['size'])
    for fname, off, tsp, size, pointee in d['fields']:
        if off < 0 or size <= 0 or not fname: continue
        m = re.match(r'^(.*?)((?:\[\d+\])*)$', tsp.replace('struct ', '').replace('const ', '').strip())
        base, dims = m.group(1).strip(), m.group(2)
        base = TD.get(base, base)
        if base.endswith('*'):
            if dims: continue
            canon, size = 'void *', 8
        else:
            if base not in SCAL: continue
            if dims and base in ('unsigned char', 'char', 'signed char') and FILL.match(fname): continue
            canon = base + dims
        c = cand[(off, canon, size)]; c[0] += weight; c[1][fname].add(v[0] + ('#' * weight))
for (off, canon, size) in list(cand):
    if canon == 'GuestPtr' and (off, 'unsigned int', 4) in cand:
        o = cand.pop((off, 'unsigned int', 4)); cand[(off, canon, size)][0] += o[0]
        for f_, vs_ in o[1].items(): cand[(off, canon, size)][1][f_] |= vs_
def elem(canon):
    if canon == 'Vec3f': return 'float'
    m = re.match(r'^(.*?)\[(\d+)\]$', canon)
    return m.group(1).strip() if m and '[' not in m.group(1) else None
items = sorted(cand.items(), key=lambda kv: (-kv[1][0], kv[0][0]))
def overl(a, off, size): return not (off + size <= a[0] or a[0] + a[2] <= off)
acc = []
for (off, canon, size), (n, names) in items:
    et = elem(canon); es = ES.get(et)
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
    if (off, canon, size) in [(a[0], a[1], a[2]) for a in acc]: continue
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
    m = re.match(r'^(.*?)((?:\[\d+\])+)$', canon)
    if m: return f'{m.group(1).strip()} {name}{m.group(2)}'
    return f'void *{name}' if canon == 'void *' else f'{canon} {name}'
TAG = {'GuestPtr': 'guest', 'signed char': 's8', 'unsigned char': 'u8', 'char': 'char', 'short': 's16', 'unsigned short': 'u16', 'int': 's32', 'unsigned int': 'u32', 'float': 'f32', 'void *': 'ptr', 'Vec3f': 'vec'}
lines = []; asserts = []; at = 0; i = 0
# the names the header already has are taken before any other member is named
used = {f for a in acc for f, vs in a[4].items() if any(x.endswith('#' * 100) for x in vs)}
while i < len(acc):
    grp = [acc[i]]; i += 1
    while i < len(acc) and acc[i][0] == grp[0][0]: grp.append(acc[i]); i += 1
    off, size = grp[0][0], grp[0][2]
    if off < at: continue
    if off > at: lines.append(f'    unsigned char pad_{at:02X}[0x{off - at:X}];')
    parts = []
    # a member the header already has keeps its exact name
    kept = [[f for f, vs in g[4].items() if any(x.endswith('#' * 100) for x in vs)] for g in grp]
    stems = collections.Counter()
    for g in grp:
        for fname, vs in g[4].items(): stems[stem_of(fname, off)] += len(vs)
    top = stems.most_common(1)[0][0]
    if not re.match(r'^[A-Za-z_]\w*$', top or ''): top = 'field'
    good = [(s_, c_) for s_, c_ in stems.most_common() if s_ and len(s_) > 2 and s_.lower() not in GENERIC and not FILL.match(s_) and not re.search(r'\d$', s_) and re.match(r'^[A-Za-z_]\w*$', s_)]
    if good and (len(good) == 1 or good[0][1] > good[1][1]) and good[0][0] not in used: name = good[0][0]
    else: name = f'{good[0][0] if good else top}_{off:02X}'
    if kept[0]: name = kept[0][0]
    for j, g in enumerate(grp):
        if kept[j]: nm = kept[j][0]
        elif j == 0: nm = name
        else: nm = f"{name}_{TAG.get(g[1], 'alt%d' % j) if '[' not in g[1] else ('xyz' if any(x[1] == 'Vec3f' for x in grp) else 'array' + ('' if j == 1 else str(j)))}"
        while nm in used and not kept[j]: nm += '_'
        used.add(nm); parts.append(decl(g[1], nm))
        if j == 0: first = nm
    lines.append(f'    {parts[0]};' if len(parts) == 1 else '    union { ' + '; '.join(parts) + '; };')
    asserts.append((first, off)); at = off + size
if not asserts and not job.get('target_only'): print('merged 0 (no members)'); sys.exit(0)
if maxsize > at: lines.append(f'    unsigned char tail_{at:02X}[0x{maxsize - at:X}];')
guard = 'SKIES_' + re.sub(r'\W', '_', hname).upper()
inc = ''.join(f'#include "{h}"\n\n' for h, t in (('vec3f.h', 'Vec3f'), ('guest.h', 'GuestPtr')) if any(t in a[1] for a in acc))
hdr = f'''/*
 * {tname}: {job.get("about", "a record of the game")}.
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef {guard}
#define {guard}

{inc}typedef struct {tname} {{
''' + '\n'.join(lines) + f'''
}} {tname};

''' + '\n'.join(f'_Static_assert(__builtin_offsetof({tname}, {n}) == 0x{o:X}, "{tname} +0x{o:X}");' for n, o in asserts) + '\n\n#endif\n'
print(f'{tname}: {len(views)} views, {len(acc)} members, size 0x{maxsize:X}')
if DRY: print(hdr[:6000]); sys.exit(0)
if not job.get('target_only'): Path('src/game/include/' + hname).write_text(hdr)
by = collections.defaultdict(list)
for v in views: by[v[1]].append(v[0])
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
print('merged', tot, 'left', len(left))
Path('build/naming').mkdir(parents=True, exist_ok=True)
open(f'build/naming/left_{tname}.txt', 'w').write('\n'.join(left) + '\n')
