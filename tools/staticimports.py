#!/usr/bin/env python3
"""
for obfuscated code where a nested type can't be named in an expression (Outer.b.X when Outer also has a field b):
replaces each <full.name.Outer.Nested>.<CONSTANT> given on the command line with the bare constant and adds a
single static import for it. static imports name the type in a type context, where the field doesn't hide it.

usage: staticimports.py <full.nested.type> <java file or dir>...
"""
import re
import sys
from pathlib import Path


def main():
    t = sys.argv[1]
    short = ".".join(t.split(".")[-2:])
    for a in sys.argv[2:]:
        p = Path(a)
        for f in (sorted(p.rglob("*.java")) if p.is_dir() else [p]):
            s = f.read_text()
            pkg = re.search(r'^package ([\w.]+);', s, re.M).group(1)
            names = set()
            pats = [re.escape(t)]
            # the plain Outer.Nested form, when Outer is in the file's package or imported
            outer_pkg = ".".join(t.split(".")[:-2])
            if outer_pkg == pkg or re.search(r'^import ' + re.escape(".".join(t.split(".")[:-1])) + ';', s, re.M):
                pats.append(r'(?<![\w.])' + re.escape(short))
            # inside the outer class itself the bare nested name
            if ".".join(t.split(".")[:-1]) == pkg + "." + f.stem:
                pats.append(r'(?<![\w.])' + re.escape(t.split(".")[-1]))
            # the body only (after the last import), so existing import lines stay as they are
            cut = max((m.end() for m in re.finditer(r'^import [^\n]*\n', s, re.M)), default=0)
            head, body = s[:cut], s[cut:]
            for pat in pats:
                for m in re.finditer(pat + r'\.([A-Za-z_]\w*)\b(?!\s*\()', body):
                    names.add(m.group(1))
                body = re.sub(pat + r'\.([A-Za-z_]\w*)\b(?!\s*\()', r'\1', body)
            names -= {n for n in names if ("import static %s.%s;" % (t, n)) in head}
            s = head + body
            if not names:
                continue
            imports = "".join("import static %s.%s;\n" % (t, n) for n in sorted(names))
            m = re.search(r'^import [^\n]*\n', s, re.M)
            if m:
                s = s[:m.start()] + imports + s[m.start():]
            else:
                s = re.sub(r'^(package [\w.]+;\n)', r'\1\n' + imports, s, count=1, flags=re.M)
            f.write_text(s)
            print("%s: %s" % (f, ", ".join(sorted(names))))


if __name__ == "__main__":
    main()
