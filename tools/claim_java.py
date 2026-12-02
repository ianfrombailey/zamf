#!/usr/bin/env python3
"""
claims java classes for the progress counter once they are written in src/Java and compiled (tools/javabuild.sh).

usage: claim_java.py [--check] [--out <build dir>] <path>...   (a .java file or a directory under src/Java)

for each source file, every compiled class of it (Foo and Foo$...) must have each method the dex has for that class
(name and descriptor; synthetic access$NNN methods are matched by count, their numbers may differ). a class that
passes has all its dex methods appended to progress/done-java.txt. --check only reports.
"""
import csv
import re
import struct
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src" / "Java"
OUT = ROOT / "build" / "java"
METHODS = ROOT / "progress" / "methods.csv"
DONE = ROOT / "progress" / "done-java.txt"
ORIG = Path("/Users/ian/Documents/Code/zamf-ghidra/classes-orig.jar")
_orig_zip = None
CODE_LEN = {}
KEYWORDS = set("""abstract assert boolean break byte case catch char class const continue default do double else enum
extends final finally float for goto if implements import instanceof int interface long native new package private
protected public return short static strictfp super switch synchronized this throw throws transient try void volatile
while""".split())

# access flags compared between the original class and ours: public, private, protected, static, final, abstract,
# native. synthetic, bridge and varargs are left out, and synchronized too (dex2jar drops it for monitorenter).
MFLAGS = 0x0001 | 0x0002 | 0x0004 | 0x0008 | 0x0010 | 0x0100 | 0x0400
FFLAGS = 0x0001 | 0x0002 | 0x0004 | 0x0008 | 0x0010 | 0x0040 | 0x0080


def class_methods(path):
    """(name, descriptor) of every method in a class file."""
    return [(n, dsc) for n, dsc, _ in class_members(path.read_bytes())[1]]


def class_members(d):
    """(fields, methods) of a class file, each a list of (name, descriptor, access flags)."""
    o = 8
    n = struct.unpack_from(">H", d, o)[0]
    o += 2
    pool = [None] * n
    i = 1
    while i < n:
        tag = d[o]
        if tag == 1:
            ln = struct.unpack_from(">H", d, o + 1)[0]
            pool[i] = d[o + 3:o + 3 + ln].decode("utf-8", "replace")
            o += 3 + ln
        elif tag in (3, 4):
            o += 5
        elif tag in (5, 6):
            o += 9
            i += 1
        elif tag in (7, 8, 16, 19, 20):
            o += 3
        elif tag in (9, 10, 11, 12, 17, 18):
            o += 5
        elif tag == 15:
            o += 4
        else:
            raise ValueError("bad constant pool tag %d in %s" % (tag, path))
        i += 1
    o += 6
    ifaces = struct.unpack_from(">H", d, o)[0]
    o += 2 + 2 * ifaces

    def skip_members(o, keep):
        cnt = struct.unpack_from(">H", d, o)[0]
        o += 2
        res = []
        for _ in range(cnt):
            fl, ni, di, ac = struct.unpack_from(">HHHH", d, o)
            o += 8
            code_len = None
            for _ in range(ac):
                an = struct.unpack_from(">H", d, o)[0]
                ln = struct.unpack_from(">I", d, o + 2)[0]
                if pool[an] == "Code":
                    code_len = struct.unpack_from(">I", d, o + 10)[0]
                o += 6 + ln
            if keep:
                res.append((pool[ni], pool[di], fl))
                CODE_LEN[(pool[ni], pool[di], id(d))] = code_len
        return o, res

    o, fields = skip_members(o, True)
    o, methods = skip_members(o, True)
    return fields, methods


_orig_bytes = {}


def orig_members(binname):
    global _orig_zip
    if _orig_zip is None:
        _orig_zip = zipfile.ZipFile(ORIG)
    try:
        d = _orig_zip.read(binname + ".class")
    except KeyError:
        return None
    _orig_bytes[binname] = d
    return class_members(d)


def orig_empty_clinit(binname):
    """true when the original's static initializer is only a return (javac never emits one)."""
    if orig_members(binname) is None:
        return False
    return CODE_LEN.get(("<clinit>", "()V", id(_orig_bytes[binname]))) == 1


def dex_methods():
    by_class = {}
    with METHODS.open() as f:
        for r in csv.DictReader(f):
            by_class.setdefault(r["class"], []).append(r["signature"])
    return by_class


def kw_alias(name):
    """dex name for one of ours: a class java can't name (a keyword) is written C<keyword>, e.g. internal/Cdo -> do."""
    m = re.match(r'^(.*/)C(\w+)(\$.*)?$', name)
    if m and m.group(2) in KEYWORDS:
        return m.group(1) + m.group(2) + (m.group(3) or "")
    return name


def kw_desc(desc):
    return re.sub(r'L([\w/$]+);', lambda m: "L%s;" % kw_alias(m.group(1)), desc)


def check_class(binname, dex, ours_name=None):
    cf = OUT / ((ours_name or binname) + ".class")
    if not cf.exists():
        return ["class file missing (build first)"]
    have = set((n, kw_desc(d)) for n, d in class_methods(cf))
    have_access = sum(1 for nm, _ in have if nm.startswith("access$"))
    missing = []
    want_access = 0
    for sig in dex:
        name, desc = sig.split("->", 1)[1].split("(", 1)
        desc = "(" + desc
        if name.startswith("access$"):
            want_access += 1
            continue
        # ecj's switch-on-enum helper (javac uses a switch map class instead)
        if name.startswith("$SWITCH_TABLE$"):
            continue
        if (name, desc) not in have:
            if name == "<clinit>" and orig_empty_clinit(binname):
                continue
            missing.append(name + desc)
    if want_access > have_access:
        missing.append("%d access$ methods, %d compiled" % (want_access, have_access))
    # modifiers and fields against the original class
    orig = orig_members(binname)
    if orig is not None:
        ofields, omethods = orig
        mf, mm = class_members(cf.read_bytes())
        mf = [(n, kw_desc(d), fl) for n, d, fl in mf]
        mm = [(n, kw_desc(d), fl) for n, d, fl in mm]
        ours_m = {(n, dsc): fl for n, dsc, fl in mm}
        for n, dsc, fl in omethods:
            if n.startswith(("access$", "$SWITCH_TABLE$")) or (fl & 0x1040):
                continue
            want = fl & MFLAGS
            # older javac made an enum's values() final; javac 21 doesn't
            if n == "values" and dsc.startswith("()[L"):
                want &= ~0x10
            enum_values = n == "values" and dsc.startswith("()[L")
            if (n, dsc) in ours_m and (ours_m[(n, dsc)] & MFLAGS & ~(0x10 if enum_values else 0)) != want:
                missing.append("modifiers of %s%s: 0x%x, ours 0x%x" % (n, dsc, fl & MFLAGS, ours_m[(n, dsc)] & MFLAGS))
        # methods the original lacks (upstream source can carry methods proguard removed)
        orig_m = {(n, dsc) for n, dsc, _ in omethods}
        for n, dsc, fl in mm:
            # javac always generates an enum's values() / valueOf(String); proguard may have renamed the dex's pair
            # (the source then keeps wrappers with the dex names)
            own = "L%s;" % binname
            if (n == "values" and dsc == "()[" + own) or (n == "valueOf" and dsc == "(Ljava/lang/String;)" + own):
                if any(fn == "$VALUES" for fn, _, _ in mf):
                    continue
            # javac adds a default constructor to a class the original has none for (proguard removed it)
            if n == "<init>" and not any(m == "<init>" for m, _, _ in omethods) and \
                    sum(1 for m, _, _ in mm if m == "<init>") == 1:
                continue
            if (n, dsc) not in orig_m and not (fl & 0x1040) and not n.startswith(("access$", "lambda$")) \
                    and n != "$values":
                missing.append("extra method %s%s" % (n, dsc))
        ours_f = {(n, dsc): fl for n, dsc, fl in mf}
        orig_f = {(n, dsc) for n, dsc, _ in ofields}
        for n, dsc, fl in mf:
            if dsc == "L%s;" % binname and (fl & 0x4019) == 0x4019:
                continue  # an enum constant (see the rename rule above)
            if (n, dsc) not in orig_f and not (fl & 0x1000) and not n.startswith(("$SwitchMap$", "this$", "val$")) \
                    and n != "$VALUES" and n != "$assertionsDisabled" \
                    and not (re.fullmatch(r"f\d+(\w+)", n) and re.fullmatch(r"f\d+(\w+)", n).group(1) in KEYWORDS):
                missing.append("extra field %s %s" % (n, dsc))
        for n, dsc, fl in ofields:
            # synthetic, or javac's switch map arrays (shaded libraries keep the unshaded names in them)
            if fl & 0x1000 or n.startswith(("$SwitchMap$", "$SWITCH_TABLE$")):
                continue
            if (n, dsc) not in ours_f:
                # a java keyword can't be a field name (jadx writes f<N><name>); proguard can rename an enum's
                # values array, which javac always calls $VALUES
                if n in KEYWORDS and any(re.fullmatch(r"f\d+" + n, m) and md == dsc for m, md in ours_f):
                    continue
                if dsc == "[L%s;" % binname and ("$VALUES", dsc) in ours_f:
                    continue
                # proguard renamed an enum's constant fields but kept their name strings, which java ties to the
                # field name: accept when ours has as many constants of the type
                own = "L%s;" % binname
                if dsc == own and sum(1 for _, d, fl in ofields if d == own) == \
                        sum(1 for (_, d), fl in ours_f.items() if d == own):
                    continue
                missing.append("field %s %s" % (n, dsc))
            elif (ours_f[(n, dsc)] & FFLAGS) != (fl & FFLAGS):
                missing.append("modifiers of field %s: 0x%x, ours 0x%x" % (n, fl & FFLAGS, ours_f[(n, dsc)] & FFLAGS))
    return missing


def main():
    global OUT
    argv = sys.argv[1:]
    if "--out" in argv:
        i = argv.index("--out")
        OUT = Path(argv[i + 1]).resolve()
        del argv[i:i + 2]
    args = [a for a in argv if a != "--check"]
    check_only = "--check" in argv
    by_class = dex_methods()
    done = set(l.strip() for l in DONE.open() if l.strip() and not l.startswith("#")) if DONE.exists() else set()
    files = []
    for a in args:
        p = Path(a).resolve()
        files += sorted(p.rglob("*.java")) if p.is_dir() else [p]
    new = []
    bad = 0
    for jf in files:
        rel = jf.relative_to(SRC).with_suffix("")
        top = str(rel)
        names = [top] + sorted(str(c.relative_to(OUT).with_suffix(""))
                               for c in (OUT / rel.parent).glob(rel.name + "$*.class"))
        # switch map holders (Top$N with only $SwitchMap$ arrays and a static initializer) are compiler output and
        # javac numbers them its own way: the original's are claimed with the file when it compiles
        if (OUT / (top + ".class")).exists():
            for b in sorted(by_class):
                bn = b[1:-1]
                if not bn.startswith(top + "$") or bn in names or not re.fullmatch(r"\d+", bn[len(top) + 1:]):
                    continue
                om = orig_members(bn)
                if om and all(n.startswith("$SwitchMap$") for n, _, _ in om[0]) and \
                        all(n == "<clinit>" for n, _, _ in om[1]):
                    new += [x for x in by_class[b] if x not in done]
        # anonymous classes javac numbered differently (e.g. enum constant bodies before a static initializer's):
        # a dex Top$N may be matched by another compiled Top$M whose members all match, each used once
        anon_used = set()
        for b in names:
            dexname = kw_alias(b)
            dex = by_class.get("L" + dexname + ";", [])
            if not dex:
                continue
            miss = check_class(dexname, dex, b)
            if miss and re.search(r'\$\d+$', b):
                base = b[:b.rindex("$") + 1]
                for other in names:
                    if other == b or other in anon_used or not re.fullmatch(re.escape(base) + r'\d+', other):
                        continue
                    if not check_class(dexname, dex, other):
                        anon_used.add(other)
                        miss = []
                        break
            if miss:
                bad += 1
                print("NOT claimed %s: %s" % (b, ", ".join(miss if check_only else miss[:6]) + ("" if check_only or len(miss) <= 6 else " ...")))
            else:
                new += [s for s in dex if s not in done]
    if not check_only and new:
        with DONE.open("a") as f:
            f.write("".join(s + "\n" for s in new))
    print("%s %d methods, %d classes not claimed" % ("would claim" if check_only else "claimed", len(new), bad))


if __name__ == "__main__":
    main()
