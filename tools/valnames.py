#!/usr/bin/env python3
"""
renames the locals / parameters that anonymous classes capture, so javac's val$<name> fields match the original's
(jadx names them str, str2 ...). for each Outer$N, the original's and our val$ fields of the same type are paired in
order, and the name is replaced inside the member that creates Outer$N (string literals untouched). run after
anonorder.py so the numbering matches; build first, then run, then build again.

usage: valnames.py [--out <build dir>] <java file>...
"""
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import anonorder  # noqa: E402

JAVAP = anonorder.JAVAP


def vals(cp, name):
    out = subprocess.run([JAVAP, "-p", "-cp", cp, name], capture_output=True, text=True).stdout
    return [(m.group(1), m.group(2)) for m in re.finditer(r'^\s+final (\S+) val\$(\w+);', out, re.M)]


def rename(text, old, new):
    parts = re.split(r'("(?:[^"\\]|\\.)*")', text)
    return "".join(p if p.startswith('"') else re.sub(r'(?<![\w.$])' + re.escape(old) + r'\b', new, p) for p in parts)


def main():
    argv = sys.argv[1:]
    if "--out" in argv:
        i = argv.index("--out")
        anonorder.OUT = Path(argv[i + 1]).resolve()
        del argv[i:i + 2]
    for f in argv:
        p = Path(f).resolve()
        rel = str(p.relative_to(anonorder.ROOT / "src" / "Java").with_suffix(""))
        src = p.read_text()
        spans = anonorder.blocks(src)
        owner = {}
        k = 1
        for sp in spans:
            for _ in range(sp[2]):
                owner[k] = sp
                k += 1
        edits = []
        for n, sp in owner.items():
            cls = "%s$%d" % (rel.replace("/", "."), n)
            o = vals(anonorder.ORIG, cls)
            u = vals(str(anonorder.OUT), cls)
            pairs = []
            for t in set(x for x, _ in o):
                on = [nm for x, nm in o if x == t]
                un = [nm for x, nm in u if x == t]
                pairs += [(a, b) for a, b in zip(un, on) if a != b]
            if pairs:
                edits.append((sp, pairs))
        if not edits:
            print("%s: names already match" % f)
            continue
        # apply from the end so offsets stay valid; one member may hold several anonymous classes
        merged = {}
        for sp, pairs in edits:
            merged.setdefault((sp[0], sp[1]), []).extend(pairs)
        for (a, b), pairs in sorted(merged.items(), reverse=True):
            text = src[a:b]
            # two steps through placeholders, so swapped names don't collide
            for i, (old, new) in enumerate(pairs):
                text = rename(text, old, "__vn%d__" % i)
            for i, (old, new) in enumerate(pairs):
                text = text.replace("__vn%d__" % i, new)
            src = src[:a] + text + src[b:]
        p.write_text(src)
        print("%s: %s" % (f, ", ".join("%s->%s" % x for _, ps in edits for x in ps)))


if __name__ == "__main__":
    main()
