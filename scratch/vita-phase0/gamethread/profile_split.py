#!/usr/bin/env python3
"""Splits a macOS `sample` profile's main thread into waiting, audio, GX emission and the rest
(game code): each sample goes to the outermost frame that names a category."""
import re, sys
text = open(sys.argv[1]).read().splitlines()
start = next(i for i, l in enumerate(text) if "com.apple.main-thread" in l)
end = next(i for i in range(start + 1, len(text)) if re.match(r"^    \d+ Thread_", text[i]))
nodes = []
for l in text[start + 1:end]:
    m = re.match(r"^(\s*[+!:| ]*)(\d+)\s+(\S+)", l)
    if m:
        nodes.append((len(m[1]), int(m[2]), m[3]))
def category(name):
    if re.match(r"(__semwait_signal|__ulock_wait|__psynch|semaphore_wait|mach_msg|kevent|nanosleep|usleep|SDL_Delay|SDL_Wait)", name): return "wait"
    if re.match(r"(deliver_ai|deliver_dsp|skies_dsp_run|fn_8028[45]|fn_8027|fn_8026[A-F]|salCallback)", name): return "audio"
    if re.match(r"(GX|skies_gx|skies_fifo|aurora::gx|C_GX|_GX)", name): return "gx"
    if re.match(r"(fmaf|DYLD-STUB\$\$fmaf)", name): return "fmaf"
    return None
# Self samples of each node (its count less its children's), assigned to "wait" when the
# frame itself waits, otherwise to the outermost categorised ancestor (or itself).
children = [0] * len(nodes)
stack = []
for i, (depth, count, name) in enumerate(nodes):
    while stack and nodes[stack[-1]][0] >= depth:
        stack.pop()
    if stack:
        children[stack[-1]] += count
    stack.append(i)
cats = {}
stack = []
for i, (depth, count, name) in enumerate(nodes):
    while stack and stack[-1][0] >= depth:
        stack.pop()
    inherited = next((c for _, c in stack if c), None)
    own = category(name)
    self_count = count - children[i]
    key = "wait" if own == "wait" else (inherited or own or "rest")
    cats[key] = cats.get(key, 0) + self_count
    stack.append((depth, None if own == "wait" else (inherited or own)))
top = nodes[0][1]
work = top - cats.get("wait", 0)
print(f"main thread samples {top}, working {work} ({100*work/top:.0f}%)")
for k in ("wait", "audio", "gx", "fmaf", "rest"):
    v = cats.get(k, 0)
    print(f"  {k:6s} {v:5d}  {100*v/top:5.1f}% of samples" + (f", {100*v/work:5.1f}% of work" if k != "wait" else ""))
