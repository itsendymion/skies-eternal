#!/usr/bin/env python3
"""Group the views viewflow.py scanned into families (union-find over its edges); writes
build/naming/families.json, largest first. familymerge.py takes a family as its views."""
import json, collections, re, sys
res = json.load(open('build/naming/viewflow.json'))
par = {}
def find(x):
    par.setdefault(x, x)
    while par[x] != x: par[x] = par[par[x]]; x = par[x]
    return x
def union(a, b): par[find(a)] = find(b)
where = collections.defaultdict(set); size = {}
sig = collections.defaultdict(set)
ncast = 0
for src, r in res:
    for rec, fns in r['where']:
        k = tuple(rec[:3]); size[k] = rec[3]; where[k] |= set(fns); find(k)
    for a, b, n in r['casts']:
        ka, kb = tuple(a[:3]), tuple(b[:3]); size[ka] = a[3]; size[kb] = b[3]; union(ka, kb); ncast += 1
    for name, i, recs in r['sigs']:
        for rec in recs:
            k = tuple(rec[:3]); size[k] = rec[3]; sig[(name, i)].add(k)
for k, s in sig.items():
    s = list(s)
    for x in s[1:]: union(s[0], x)
fam = collections.defaultdict(list)
for k in par: fam[find(k)].append(k)
fams = sorted(fam.values(), key=len, reverse=True)
json.dump([[list(k) for k in f] for f in fams], open('build/naming/families.json', 'w'))
PH = re.compile(r'8[0-9A-Fa-f]{7}')
print('types', len(par), 'families', len(fams), 'cast edges', ncast)
multi = [f for f in fams if len(f) > 1]
print('families with >1 view:', len(multi), 'views in them:', sum(len(f) for f in multi))
print('placeholder-named views in multi families:', sum(1 for f in multi for k in f if PH.search(k[0])))
print('singletons placeholder:', sum(1 for f in fams if len(f) == 1 and PH.search(f[0][0])))
for f in fams[:25]:
    files = {k[1].split('/src/')[1] for k in f}
    names = collections.Counter(re.sub(r'(Fn)?_?8[0-9A-Fa-f]{7}_?', '', k[0]) for k in f)
    print(len(f), len(files), 'files', sorted({size[k] for k in f})[:6], names.most_common(5))
