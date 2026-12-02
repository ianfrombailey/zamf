#!/usr/bin/env python3
"""
first pass from a jadx source to a src/Java source: drops jadx comments, and puts literals back where jadx used a
constant of an unrelated library with the same value (PHContentView.BROADCAST_EVENT for "", Ascii.CAN for 24 ...).
the output still needs reading: lines jadx warned about, "throws Throwable" it added, try/finally it unrolled and
private members it made public (check javap -p) are listed at the end.

usage: jadxclean.py <jadx .java> <out .java>      (or --check <jadx .java> to only list the review points)
"""
import re
import sys
from pathlib import Path

JADX = Path("/Users/ian/Documents/Code/zamf-ghidra/jadx/sources")
_consts = {}

CONST_RE = re.compile(r'^\s*(?:public |protected |private )?static final (?:byte|short|int|long|float|double|char|boolean|String|java\.lang\.String) '
                      r'(\w+) = (.+);\s*$')


LIT_RE = re.compile(r'-?[\d.]+[fFdDlL]?|"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)+\'|true|false|'
                    r'\(byte\) -?\d+|\(short\) -?\d+|\(char\) \d+|-?\d+\.\d+E-?\d+[fFdD]?')
CLASS_RE = re.compile(r'\b(?:class|interface|enum) (\w+)')


def constants(cls):
    """'NAME' or 'Inner.NAME' -> literal text of the constants of a jadx class (dotted name)."""
    if cls in _consts:
        return _consts[cls]
    res = {}
    p = JADX / (cls.replace(".", "/") + ".java")
    if p.exists():
        stack = []
        depth = 0
        for line in p.read_text(errors="replace").splitlines():
            m = CONST_RE.match(line)
            if m and stack:
                val = m.group(2).strip()
                if LIT_RE.fullmatch(val):
                    key = ".".join([c for c, _ in stack[1:]] + [m.group(1)])
                    res[key] = val
            cm = CLASS_RE.search(line)
            if cm and line.rstrip().endswith("{") and not line.lstrip().startswith(("//", "*", "/*")):
                stack.append((cm.group(1), depth))
            depth += line.count("{") - line.count("}")
            while stack and depth <= stack[-1][1]:
                stack.pop()
    _consts[cls] = res
    return res


def family(name):
    """the library a dotted class name belongs to, as its first two or three package parts."""
    parts = name.split(".")
    if parts[0] in ("com", "org", "net") and len(parts) > 2:
        if parts[1] in ("google", "glu", "amazon", "facebook") and len(parts) > 3:
            return ".".join(parts[:3])
        return ".".join(parts[:2])
    return parts[0]


SERVICES = {"alarm": "ALARM_SERVICE", "notification": "NOTIFICATION_SERVICE", "window": "WINDOW_SERVICE",
            "input_method": "INPUT_METHOD_SERVICE", "connectivity": "CONNECTIVITY_SERVICE", "phone": "TELEPHONY_SERVICE",
            "wifi": "WIFI_SERVICE", "power": "POWER_SERVICE", "clipboard": "CLIPBOARD_SERVICE",
            "activity": "ACTIVITY_SERVICE", "audio": "AUDIO_SERVICE", "location": "LOCATION_SERVICE",
            "layout_inflater": "LAYOUT_INFLATER_SERVICE", "vibrator": "VIBRATOR_SERVICE", "account": "ACCOUNT_SERVICE"}


def android_names(src):
    """Context service names and a few flag values back to their android constants."""
    need_ctx = False
    def svc(m):
        nonlocal need_ctx
        need_ctx = True
        return "getSystemService(Context.%s)" % SERVICES[m.group(1)]
    src = re.sub(r'getSystemService\("(%s)"\)' % "|".join(SERVICES), svc, src)
    src = re.sub(r'(PendingIntent\.get(?:Broadcast|Activity|Service)\([^;]*?), 134217728\)',
                 r'\1, PendingIntent.FLAG_UPDATE_CURRENT)', src)
    src = re.sub(r'(PendingIntent\.get(?:Broadcast|Activity|Service)\([^;]*?), 268435456\)',
                 r'\1, PendingIntent.FLAG_CANCEL_CURRENT)', src)
    src = src.replace("(Class<?>) ", "")
    # jadx's "Type unused = expr;" for a dropped value and its "Outer.this.new Inner(...)"
    src = re.sub(r'(?m)^(\s*)[\w.<>\[\], ?]+ unused\d* = ', r'\1', src)
    src = re.sub(r'\b\w+\.this\.new ', 'new ', src)
    if need_ctx and "import android.content.Context;" not in src and not re.search(r'^package android\.content;', src, re.M):
        src = re.sub(r'^(package [\w.]+;\n)', r'\1\nimport android.content.Context;', src, count=1, flags=re.M)
    return src


def synthetic_ctors(src):
    """drops javac's synthetic access constructors that jadx2 writes out (Name(Outer o, ..., AnonymousClassN x) {
    this(...); }) and rewrites their callers, since javac makes them again from the private constructor."""
    decl = re.compile(r'\n([ \t]*)(\w+)\(([^()]*?)\b(AnonymousClass\d+) \w+\) \{\s*this\(([^;]*)\);\s*\}\n')
    names = {}
    def drop(m):
        params = [x.strip() for x in m.group(3).split(",") if x.strip()]
        names[m.group(2)] = len(params) + 1  # with the AnonymousClass parameter
        return "\n"
    src = decl.sub(drop, src)
    for name, n in names.items():
        def call(m):
            args = split_args(m.group(1))
            if len(args) != n or args[-1].strip() != "null":
                return m.group(0)
            args = args[:-1]
            # an inner class gets its outer instance implicitly
            if args and re.fullmatch(r"(\w+\.)?this", args[0].strip()) and len(args) == n - 1 and n - 1 > 0:
                args = args[1:]
            return "new %s(%s)" % (name, ", ".join(a.strip() for a in args))
        src = re.sub(r'new ' + name + r'\(((?:[^()]|\([^()]*\))*)\)', call, src)
    return src


def split_args(text):
    res, depth, cur = [], 0, ""
    for c in text:
        if c in "(<[{":
            depth += 1
        elif c in ")>]}":
            depth -= 1
        if c == "," and depth == 0:
            res.append(cur)
            cur = ""
        else:
            cur += c
    if cur.strip():
        res.append(cur)
    return res


def clean(src):
    notes = []
    pkg = re.search(r'^package ([\w.]+);', src, re.M).group(1)
    for m in re.finditer(r'/\* JADX WARN(?:ING)?:([\s\S]*?)\*/', src):
        notes.append("jadx warning:" + " ".join(m.group(1).split())[:110])
    src = re.sub(r'[ \t]*/\* JADX (?:WARN|WARNING|INFO)[\s\S]*?\*/[ \t]*\n?', '', src)
    # bridge methods: javac makes them from the covariant override
    lines = src.splitlines()
    kept = []
    i = 0
    while i < len(lines):
        if "/* bridge */" in lines[i]:
            depth = 0
            started = False
            # drop annotations kept on the line before
            while kept and kept[-1].strip().startswith("@"):
                kept.pop()
            while i < len(lines):
                depth += lines[i].count("{") - lines[i].count("}")
                started = started or "{" in lines[i]
                i += 1
                if started and depth == 0:
                    break
            continue
        kept.append(lines[i])
        i += 1
    src = "\n".join(kept) + "\n"
    out = []
    for line in src.splitlines():
        if "JADX INFO" in line:
            continue
        if "JADX WARN" in line or "JADX WARNING" in line:
            notes.append("jadx warning: " + line.strip()[:110])
            continue
        line = re.sub(r'\s*// from class: [\w.$]+', '', line)
        line = re.sub(r'(@Override)\s*//.*$', r'\1', line)
        line = re.sub(r'/\* synthetic \*/ ', '', line)
        line = re.sub(r'/\* bridge \*/ ', '', line)
        line = re.sub(r'/\* renamed from: .*?\*/\s*', '', line)
        out.append(line)
    src = "\n".join(out) + "\n"

    # literals for borrowed constants
    imports = dict((m.group(2), m.group(1)) for m in re.finditer(r'^import ([\w.]+\.(\w+));', src, re.M))
    for simple, full in list(imports.items()):
        if family(full) == family(pkg):
            continue
        table = constants(full)
        if not table:
            continue
        uses = re.findall(r'(?<![\w.])' + simple + r'\b(\.\w+)?', src.split("\n", 1)[1])
        uses = [u for u in uses]
        # replace Simple.CONST where CONST is a literal constant
        def rep(m):
            name = m.group(1)
            if name in table:
                return table[name]
            return m.group(0)
        body_start = src.index("\n", src.index("import " + full))
        head, body = src[:body_start], src[body_start:]
        body = re.sub(r'(?<![\w.])' + simple + r'\.((?:[A-Z]\w*\.)?[A-Za-z_]\w*)\b(?!\s*\()', rep, body)
        src = head + body
        # still used as a type: Simple.member, new Simple, a declaration, a cast, a generic or array argument
        used = re.search(r'(?<![\w.])' + simple + r'(?:\.|\s+\w+\s*[=;,)(]|\s*[>\[)]|\s*\.\.\.)', body) or \
            re.search(r'\bnew\s+' + simple + r'\b|[(<,]\s*' + simple + r'\s*[>)]|\b(?:extends|implements|throws|catch\s*\()\s*' + simple + r'\b', body)
        if not used:
            src = src.replace("import " + full + ";\n", "")
    src = android_names(src)
    src = synthetic_ctors(src)
    src = re.sub(r'\n{3,}', "\n\n", src)

    for i, line in enumerate(src.splitlines(), 1):
        if "throws Throwable" in line:
            notes.append("%d: throws Throwable (jadx adds it to try/finally code)" % i)
        if re.search(r'\bth = th\b|catch \(Throwable th\d*\)', line):
            notes.append("%d: unrolled try/finally" % i)
        if re.search(r'^\s*(?:break|return);\s*$', line) and i > 1:
            pass
    if "break;\n" in src and re.search(r'break;\n\s*break;', src):
        notes.append("double break (jadx loop artifact)")
    return src, notes


def main():
    args = sys.argv[1:]
    check = "--check" in args
    args = [a for a in args if a != "--check"]
    src = Path(args[0]).read_text(errors="replace")
    res, notes = clean(src)
    if not check:
        Path(args[1]).parent.mkdir(parents=True, exist_ok=True)
        Path(args[1]).write_text(res)
    for n in notes:
        print(n)


if __name__ == "__main__":
    main()
