#!/usr/bin/env python3
"""Self time per function, and time under each of some, of the main thread in a `sample` report."""
import re, sys, collections
lines = open(sys.argv[1]).read().split("\n")
rows = []
on = False
for l in lines:
    if "Thread_" in l:
        on = "main-thread" in l
        continue
    if on:
        m = re.match(r"([ +!:|]*)(\d+) (\S+)", l)
        if m:
            rows.append((len(m[1]), int(m[2]), m[3]))
    if l.startswith("Total number"):
        break
total = rows[0][1]
self_, under = collections.Counter(), collections.Counter()
stack = []
for i, (d, n, f) in enumerate(rows):
    while stack and stack[-1][0] >= d:
        stack.pop()
    kids = 0
    for d2, n2, _ in rows[i + 1:]:
        if d2 <= d:
            break
        if d2 == min(x[0] for x in rows[i + 1:i + 2]):
            kids += n2
    self_[f] += n - kids
    if f not in [s[1] for s in stack]:
        under[f] += n
    stack.append((d, f))
idle = sum(v for k, v in self_.items() if re.search(r"semwait|usleep|nanosleep|mach_msg|psynch|swtch|wait", k))
print(f"{total} samples, {idle} waiting")
busy = total - idle
print("SELF"); [print(f"{100 * v / busy:5.1f}%  {k}") for k, v in self_.most_common(60) if not re.search("semwait|usleep|mach_msg|psynch", k)]
print("UNDER"); [print(f"{100 * v / busy:5.1f}%  {k}") for k, v in under.most_common(75)]
