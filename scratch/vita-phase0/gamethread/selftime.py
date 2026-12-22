#!/usr/bin/env python3
"""selftime.py PROFILE [THREAD_MATCH]: self samples per function of one thread in a macOS
`sample` profile (default "Main thread"), with each function's library, waits excluded."""
import re, sys
text = open(sys.argv[1]).read().splitlines()
match = sys.argv[2] if len(sys.argv) > 2 else "Main thread"
start = next(i for i, l in enumerate(text) if match in l and "Thread_" in l)
end = next((i for i in range(start + 1, len(text)) if re.match(r"^    \d+ Thread_", text[i])), len(text))
nodes = []
for l in text[start + 1:end]:
    m = re.match(r"^(\s*[+!:| ]*)(\d+)\s+(.*)$", l)
    if m:
        name = m[3]
        lib = re.search(r"\(in ([^)]+)\)", name)
        fn = re.split(r"\s+\(in |  \+ ", name)[0].strip()
        nodes.append((len(m[1]), int(m[2]), fn, lib[1] if lib else "?"))
children = [0] * len(nodes)
stack = []
for i, (d, c, f, l) in enumerate(nodes):
    while stack and nodes[stack[-1]][0] >= d:
        stack.pop()
    if stack:
        children[stack[-1]] += c
    stack.append(i)
WAIT = re.compile(r"^(__semwait_signal|__ulock_wait|__psynch|semaphore_wait|mach_msg|kevent|nanosleep|usleep|__workq|swtch)")
selfc = {}
for i, (d, c, f, l) in enumerate(nodes):
    s = c - children[i]
    if s > 0 and not WAIT.match(f):
        selfc[(f, l)] = selfc.get((f, l), 0) + s
work = sum(selfc.values())
print(f"thread samples {nodes[0][1]}, working {work}")
for (f, l), v in sorted(selfc.items(), key=lambda x: -x[1])[: int(sys.argv[3]) if len(sys.argv) > 3 else 60]:
    print(f"{v:6d} {100*v/work:5.1f}%  {f}  [{l}]")
