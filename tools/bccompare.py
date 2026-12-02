#!/usr/bin/env python3
"""
compares compiled classes with the original classes (classes-orig.jar) method by method: the methods and fields each
method references and the string and number constants it loads, as multisets. instruction order, locals and
branch layout are not compared (dex2jar and javac lay those out differently). for upstream source checked against
the game's copy.

usage: bccompare.py [--out <build dir>] [-v] <path>...   (.java files or directories under src/Java)
"""
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src" / "Java"
OUT = ROOT / "build" / "java"
ORIG = "/Users/ian/Documents/Code/zamf-ghidra/classes-orig.jar"
JAVAP = "/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home/bin/javap"

REF_RE = re.compile(r'//\s*(Method|InterfaceMethod|Field|String|int|long|float|double|class)\s+(.*)$')


def methods_of(cp, names):
    """{class: {method header: Counter of refs}} from javap -c -p."""
    res = {}
    out = subprocess.run([JAVAP, "-c", "-p", "-cp", cp] + names, capture_output=True, text=True).stdout
    cls = None
    meth = None
    for line in out.splitlines():
        m = re.match(r'^(?:[\w ]*)(?:class|interface|enum) ([\w.$]+)', line)
        if m and not line.startswith(" "):
            cls = m.group(1)
            res[cls] = {}
            meth = None
            continue
        if cls is None:
            continue
        if line.startswith("  ") and not line.startswith("   ") and line.rstrip().endswith(";"):
            hdr = line.strip().rstrip(";")
            hdr = re.sub(r'\s+throws .*$', '', hdr)
            # keep name and parameter list only
            mm = re.search(r'(?:([\w.$<>\[\],? ]+) )?([\w$<>]+)\(([^)]*)\)', hdr)
            # the return type too, so a bridge method and the method it calls stay apart
            ret = (mm.group(1) or "").split()[-1] if mm and mm.group(1) else ""
            ret = re.sub(r'<.*>', '', ret)
            meth = (mm.group(2) + "(" + mm.group(3) + ")" + ret) if mm else hdr
            if mm and (mm.group(2) == cls.split(".")[-1] or mm.group(2) == cls):
                meth = "<init>(" + mm.group(3) + ")"
            res[cls][meth] = Counter()
            continue
        if meth is None:
            continue
        m = REF_RE.search(line)
        if m:
            kind, val = m.group(1), m.group(2).strip()
            if kind == "class":
                continue
            if kind in ("Method", "InterfaceMethod"):
                kind = "M"
                # string building differs between compilers (ecj: new StringBuilder(String), javac: append)
                if val.startswith(("java/lang/StringBuilder.", "java/lang/StringBuffer.")):
                    continue
                # access$ numbers differ between compilers
                val = re.sub(r'access\$\d+', 'access$N', val)
                # the declaring class of an inherited member can differ (javac names the static type)
                val = val.split(".", 1)[-1] if "." in val.split(":")[0] else val
            elif kind == "Field":
                val = val.split(".", 1)[-1] if "." in val.split(":")[0] else val
            res[cls][meth][kind + " " + val] += 1
        else:
            for c in re.findall(r'\b(?:bipush|sipush)\s+(-?\d+)', line):
                res[cls][meth]["int " + c] += 1
    return res


def main():
    global OUT
    argv = sys.argv[1:]
    verbose = "-v" in argv
    argv = [a for a in argv if a != "-v"]
    if "--out" in argv:
        i = argv.index("--out")
        OUT = Path(argv[i + 1]).resolve()
        del argv[i:i + 2]
    files = []
    for a in argv:
        p = Path(a).resolve()
        files += sorted(p.rglob("*.java")) if p.is_dir() else [p]
    names = []
    for jf in files:
        rel = jf.relative_to(SRC).with_suffix("")
        for c in [OUT / (str(rel) + ".class")] + sorted((OUT / rel.parent).glob(rel.name + "$*.class")):
            if c.exists():
                names.append(str(c.relative_to(OUT).with_suffix("")).replace("/", "."))
    bad = 0
    total = 0
    for i in range(0, len(names), 200):
        chunk = names[i:i + 200]
        ours = methods_of(str(OUT), chunk)
        orig = methods_of(ORIG, chunk)
        for cls in chunk:
            o = orig.get(cls)
            if o is None:
                continue
            u = ours.get(cls, {})
            for meth, refs in o.items():
                if "access$" in meth or meth.startswith("lambda$"):
                    continue
                total += 1
                mine = u.get(meth)
                if mine is None:
                    continue
                # small int pushes differ between dx and javac (const/4 vs iconst); compare only bigger ones
                def norm(c):
                    return Counter({k: v for k, v in c.items()
                                    if not (k.startswith("int ") and -1 <= int(k.split()[1]) <= 5)})
                a, b = norm(refs), norm(mine)
                # javac's enum $values() helper and switch map classes
                if meth == "static {}" and any(k.startswith("M $values:") for k in b):
                    own = "L" + cls.replace(".", "/") + ";"
                    a = Counter({k: v for k, v in a.items() if not k.endswith(own) and not k.startswith("int ")})
                    b = Counter({k: v for k, v in b.items() if not k.endswith(own) and not k.startswith("int ")
                                 and not k.startswith("M $values:")})
                a = Counter({k: v for k, v in a.items() if "$SwitchMap$" not in k})
                b = Counter({k: v for k, v in b.items() if "$SwitchMap$" not in k})
                if a != b:
                    bad += 1
                    print("DIFF %s.%s" % (cls, meth))
                    if verbose:
                        for k in sorted(set(a) | set(b)):
                            if a[k] != b[k]:
                                print("    %-70s orig %d ours %d" % (k[:70], a[k], b[k]))
    print("%d methods compared, %d differ" % (total, bad))


if __name__ == "__main__":
    main()
