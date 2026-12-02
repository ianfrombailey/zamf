#!/usr/bin/env python3
"""
reorders a file's methods so javac numbers its anonymous classes (Outer$1, Outer$2 ...) like the original. javac
numbers them in source order; jadx puts methods in dex order, which is often different. each compiled Outer$N is
matched to the original's by constructor descriptor and supertype (ties keep their order), then the methods that
create anonymous classes are moved into the original's order. methods with no anonymous class stay where they are.
build first (javabuild.sh), then run, then build again.

usage: anonorder.py [--out <build dir>] <java file>...
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "java"
ORIG = "/Users/ian/Documents/Code/zamf-ghidra/classes-orig.jar"
JAVAP = "/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home/bin/javap"


def anon_keys(cp, binname):
    """[(n, key)] for binname$1.. with key = (supertype line, ctor descriptors)."""
    res = []
    n = 1
    while True:
        out = subprocess.run([JAVAP, "-p", "-cp", cp, "%s$%d" % (binname.replace("/", "."), n)],
                             capture_output=True, text=True).stdout
        if not out.strip():
            break
        head = next((l for l in out.splitlines() if " class " in " " + l), "")
        sup = re.sub(r'^.*?class \S+', '', head).strip(" {")
        # captured values: the types of its final fields (javac 21 hides the synthetic constructor parameters)
        flds = sorted(m.group(1) for m in re.finditer(r'^\s+final (\S+) (?:val\$|this\$)\w*;', out, re.M))
        res.append((n, (sup, tuple(flds))))
        n += 1
    return res


def blocks(src):
    """top-level member spans [(start, end, anon count)] of the class body."""
    body = src.index("{", re.search(r'^(?:public |final |abstract )*(?:class|interface|enum) \w+', src, re.M).start()) + 1
    spans = []
    i = body
    depth = 0
    start = None
    n = len(src)
    in_str = None
    while i < n:
        c = src[i]
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
        elif src.startswith("//", i):
            i = src.find("\n", i)
            continue
        elif src.startswith("/*", i):
            i = src.find("*/", i) + 2
            continue
        elif c in "\"'":
            in_str = c
        elif c == "{":
            if depth == 0:
                start = src.rfind("\n\n", body, i)
                start = body if start < 0 else start + 1
            depth += 1
        elif c == "}":
            if depth == 0:
                break
            depth -= 1
            if depth == 0 and start is not None:
                end = i + 1
                # a field initializer ends with ";" after the anonymous body
                j = end
                while j < n and src[j] in " \t":
                    j += 1
                if j < n and src[j] == ";":
                    end = j + 1
                    i = j
                text = src[start:end]
                spans.append([start, end, count_anon(text)])
                start = None
        elif c == ";" and depth == 0:
            pass
        i += 1
    return spans


def count_anon(text):
    """anonymous class creations not nested in another anonymous class."""
    cnt = 0
    for m in re.finditer(r'\bnew\s+[\w.<>, ?]+\([^;{]*?\)\s*\{', text):
        # nesting: count unclosed "new X() {" before it
        before = text[:m.start()]
        opened = len(re.findall(r'\bnew\s+[\w.<>, ?]+\([^;{]*?\)\s*\{', before))
        if opened == cnt:
            cnt += 1
    return cnt


def main():
    global OUT
    argv = sys.argv[1:]
    if "--out" in argv:
        i = argv.index("--out")
        OUT = Path(argv[i + 1]).resolve()
        del argv[i:i + 2]
    for f in argv:
        p = Path(f).resolve()
        rel = p.relative_to(ROOT / "src" / "Java").with_suffix("")
        orig = anon_keys(ORIG, str(rel))
        ours = anon_keys(str(OUT), str(rel))
        if not orig or len(orig) != len(ours):
            print("%s: %d original, %d ours anonymous classes, skipped" % (f, len(orig), len(ours)))
            continue
        # ours n -> original n
        used = set()
        mapping = {}
        for n, key in ours:
            m = next((on for on, ok in orig if ok == key and on not in used), None)
            if m is None:
                print("%s: no match for our $%d %s" % (f, n, key))
                break
            used.add(m)
            mapping[n] = m
        else:
            src = p.read_text()
            spans = blocks(src)
            seq = []
            k = 1
            for sp in spans:
                ids = list(range(k, k + sp[2]))
                k += sp[2]
                seq.append((sp, ids))
            if k - 1 != len(ours):
                print("%s: counted %d anonymous classes in the source, compiled %d; skipped" % (f, k - 1, len(ours)))
                continue
            movable = [(sp, ids) for sp, ids in seq if ids]
            target = sorted(movable, key=lambda x: min(mapping[i] for i in x[1]))
            if [x[0][0] for x in target] == [x[0][0] for x in movable]:
                print("%s: already in order" % f)
                continue
            texts = [src[sp[0]:sp[1]] for sp, _ in target]
            out = []
            last = 0
            for (sp, _), t in zip(movable, texts):
                out.append(src[last:sp[0]])
                out.append(t)
                last = sp[1]
            out.append(src[last:])
            p.write_text("".join(out))
            print("%s: reordered %d members" % (f, len(movable)))


if __name__ == "__main__":
    main()
