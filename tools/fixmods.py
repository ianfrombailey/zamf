#!/usr/bin/env python3
"""
puts back the private / protected / package access jadx changed to public (it inlines access$ accessors), from the
"modifiers of" failures of claim_java.py --check. rebuild and claim afterwards.

usage: fixmods.py [--out <build dir>] <path>...   (same paths as claim_java.py)
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src" / "Java"

ACCESS = {0x1: "public ", 0x2: "private ", 0x4: "protected ", 0x0: ""}


def nparams(desc):
    inner = desc[1:desc.index(")")]
    n = 0
    i = 0
    while i < len(inner):
        c = inner[i]
        while c == "[":
            i += 1
            c = inner[i]
        if c == "L":
            i = inner.index(";", i)
        n += 1
        i += 1
    return n


def count_args(text):
    text = text.strip()
    if not text:
        return 0
    depth = 0
    n = 1
    for c in text:
        if c in "<(":
            depth += 1
        elif c in ">)":
            depth -= 1
        elif c == "," and depth == 0:
            n += 1
    return n


def main():
    out = subprocess.run([sys.executable, str(ROOT / "tools" / "claim_java.py"), "--check"] + sys.argv[1:],
                         capture_output=True, text=True).stdout
    fixed = 0
    for line in out.splitlines():
        m = re.match(r'NOT claimed (\S+): (.*)$', line)
        if not m:
            continue
        binname = m.group(1)
        top = binname.split("$")[0]
        jf = SRC / (top + ".java")
        if not jf.exists():
            continue
        simple = binname.split("/")[-1].split("$")[-1]
        text = jf.read_text()
        for mm in re.finditer(r'modifiers of (<?\w+>?)(\([^)]*\)\S*): 0x([0-9a-f]+), ours 0x([0-9a-f]+)', m.group(2)):
            name, desc, want, have = mm.group(1), mm.group(2), int(mm.group(3), 16), int(mm.group(4), 16)
            if name == "<init>":
                name = simple
            want_acc, have_acc = want & 7, have & 7
            if want_acc == have_acc:
                print("%s %s%s: not an access difference (0x%x / 0x%x), fix by hand" % (binname, name, desc, want, have))
                continue
            np = nparams(desc)
            pat = re.compile(r'^(\s*)((?:public |private |protected )?)((?:(?:static|final|synchronized|native|'
                             r'abstract) )*)([\w<>\[\],.? ]+ )?' + re.escape(name) + r'\(([^)]*)\)\s*(?:throws [\w., ]+)?\s*[{;]', re.M)
            cands = [c for c in pat.finditer(text) if count_args(c.group(5)) == np and "=" not in c.group(0)
                     and "return" not in c.group(0) and "new " not in c.group(0)
                     and (c.group(4) or c.group(0).endswith("{"))]
            if len(cands) != 1:
                print("%s %s%s: %d declarations match, fix by hand" % (binname, name, desc, len(cands)))
                continue
            c = cands[0]
            text = text[:c.start(2)] + ACCESS[want_acc] + text[c.end(2):]
            fixed += 1
        jf.write_text(text)
    print("fixed %d declarations" % fixed)


if __name__ == "__main__":
    main()
