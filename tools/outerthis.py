#!/usr/bin/env python3
"""
jadx2 writes this.x inside anonymous / inner classes where the original reads the outer object's field (this$0.x):
at each javac "cannot find symbol ... variable x" error on a line with this.x, it becomes <Outer>.this.x, with
<Outer> the top-level class of the file. run on a build log, rebuild, repeat.

usage: outerthis.py <javac log>
"""
import re
import sys
from collections import defaultdict

log = open(sys.argv[1]).read().splitlines()
fix = defaultdict(set)
for i, l in enumerate(log):
    m = re.match(r'^(\S+\.java):(\d+): error: cannot find symbol', l)
    if not m:
        continue
    for k in range(i + 1, min(i + 6, len(log))):
        sm = re.match(r'\s+symbol:\s+(?:variable|method) (\w+)', log[k])
        if sm:
            fix[m.group(1)].add((int(m.group(2)), sm.group(1)))
            break
# an anonymous class passes "this" where the outer object is meant
anon = defaultdict(set)
for i, l in enumerate(log):
    m = re.match(r'^(\S+\.java):(\d+): error: incompatible types: <anonymous [^>]+> cannot be converted to', l)
    if m and i + 2 < len(log) and "^" in log[i + 2]:
        anon[m.group(1)].add((int(m.group(2)), log[i + 2].index("^")))
for f, items in anon.items():
    lines = open(f).read().split("\n")
    outer = f.rsplit("/", 1)[-1][:-5]
    for ln, col in sorted(items, key=lambda x: (x[0], -x[1])):
        line = lines[ln - 1]
        if line[col:col + 4] == "this" and not line[col + 4:col + 5].isalnum() and line[col - 1:col] != ".":
            lines[ln - 1] = line[:col] + outer + "." + line[col:]
    open(f, "w").write("\n".join(lines))
    print(f, "anon this", len(items))
for f, items in fix.items():
    lines = open(f).read().split("\n")
    outer = f.rsplit("/", 1)[-1][:-5]
    n = 0
    for ln, name in items:
        new = re.sub(r'(?<![\w.])this\.' + name + r'\b', outer + ".this." + name, lines[ln - 1])
        if new != lines[ln - 1]:
            lines[ln - 1] = new
            n += 1
    open(f, "w").write("\n".join(lines))
    print(f, n)
