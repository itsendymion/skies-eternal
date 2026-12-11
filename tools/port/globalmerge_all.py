#!/usr/bin/env python3
"""Run globalmerge.py over every traced global, one commit each.

    python3 tools/port/globalmerge_all.py [GLOBAL ...]

Skips a global with no name, one whose record already has a shared header, task pointers
(taskviews.py merges those) and a lone view that already has a real name. The type takes a
view's own name when exactly one real name stands out, else the global's. Builds after each
merge and takes it back when the build fails; the log is build/naming/batch_done.json. Each
merge is a local "wip" commit to squash once samecode.py and the layout checks have passed.
"""
import json, collections, re, subprocess, sys, os
res = json.load(open('build/naming/gviews.json'))
names = json.load(open('config/names.json'))['data']
what = {v['name']: v['what'] for v in names.values()}
fam = collections.defaultdict(set)
for src, views, uses in res:
    for k, vs in views.items():
        for v in vs: fam[k].add(tuple(v))
hdr_text = ''.join(open(os.path.join('src/game/include', f)).read() for f in os.listdir('src/game/include') if f.endswith('.h'))
def camel(n): return ''.join(p.capitalize() for p in n.split('_'))
SING = {'entries': 'entry', 'records': 'record', 'slots': 'slot', 'items': 'item', 'nodes': 'node', 'windows': 'window', 'panels': 'panel', 'members': 'member', 'rows': 'row', 'cells': 'cell', 'lights': 'light', 'waves': 'wave', 'labels': 'label'}
done = json.load(open('build/naming/batch_done.json')) if os.path.exists('build/naming/batch_done.json') else {}
only = sys.argv[1:] 
for k, vs in sorted(fam.items(), key=lambda kv: -len(kv[1])):
    if k.count(':') != 1: continue
    g, mode = k.split(':')
    if only and g not in only: continue
    if k in done: continue
    if g not in what: done[k] = 'skip: unnamed global'; continue
    if re.search(r'\b%s\b' % g, hdr_text): done[k] = 'skip: has a shared header'; continue
    if mode == 'ptr' and (g.endswith('_task') or g.endswith('_tasks') or 'task' in what[g].lower().split('.')[0]): done[k] = 'skip: a task'; continue
    if g in ('event_flag_bits', 'pad_status_current'): done[k] = 'skip: bit array'; continue
    PH = re.compile(r'8[0-9A-Fa-f]{7}')
    vnames = collections.Counter(v[0] for v in vs)
    goodn = [n for n in vnames if not PH.search(n)]
    if len(vs) == 1 and goodn: done[k] = 'skip: one view, already named'; continue
    w = what[g]
    last = g.split('_')[-1]
    tn = g
    if mode == 'obj' and last in SING and re.search(r'\d.*(byte|each|per)|one per|array of', w): tn = '_'.join(g.split('_')[:-1] + [SING[last]])
    tname = camel(tn)
    if subprocess.run(['grep', '-rqw', tname, 'src', 'extern/aurora/include'], capture_output=True).returncode == 0:
        tname += 'Record' if mode == 'ptr' else 'Data'
        if subprocess.run(['grep', '-rqw', tname, 'src'], capture_output=True).returncode == 0: done[k] = 'skip: type name taken'; continue
    GEN = {'State', 'Entry', 'Record', 'Context', 'Data', 'Object', 'Task', 'Table', 'Globals', 'Info', 'Header', 'Node', 'Item', 'Slot', 'Work', 'Params', 'Config'}
    pick = [n for n in goodn if len(n) >= 8 and n not in GEN and not n.startswith('Fn') and vnames[n] == max(vnames[x] for x in goodn)]
    if len(pick) == 1 and not os.path.exists('build/naming/noviewname_' + g): tname = pick[0]
    r = subprocess.run(['python3', 'tools/port/globalmerge.py', k, tname], capture_output=True, text=True)
    out = r.stdout.strip().split('\n')[-1] if r.stdout.strip() else r.stderr[-200:]
    m = re.search(r'merged (\d+)', out)
    if not m or int(m.group(1)) == 0:
        subprocess.run('git checkout -q -- src; git clean -fdq src/game/include', shell=True)
        done[k] = f'nothing merged: {out}'; print(k, done[k], flush=True); continue
    b = subprocess.run(['ninja', '-C', 'build/units-only'], capture_output=True, text=True)
    if b.returncode:
        err = [l for l in b.stdout.split('\n') if 'error:' in l][:2]
        subprocess.run('git checkout -q -- src; git clean -fdq src/game/include', shell=True)
        done[k] = f'build failed, reverted: {err}'; print(k, done[k][:300], flush=True); continue
    subprocess.run(f'git add -A src && git commit -qm "wip {tname}: {out}"', shell=True)
    done[k] = f'{tname}: {out}'; print(k, done[k], flush=True)
    json.dump(done, open('build/naming/batch_done.json', 'w'), indent=0)
json.dump(done, open('build/naming/batch_done.json', 'w'), indent=0)
