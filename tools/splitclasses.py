#!/usr/bin/env python3
"""
moves extra top-level classes (package-private ones that share a file with the public class, as upstream sources
often have them) into files of their own, so each top-level class has <Name>.java like the dex expects. the package
line and imports are copied to each new file.

usage: splitclasses.py <dir or .java>...      (only touches files with more than one top-level type)
"""
import re
import sys
from pathlib import Path

DECL = re.compile(r'^(?:(?:public|abstract|final|static|strictfp)\s+)*(?:class|interface|enum|@interface)\s+(\w+)', re.M)


def top_level_spans(s):
    """(name, start, end) of each top-level type; start includes its javadoc/annotations."""
    spans = []
    depth = 0
    i = 0
    n = len(s)
    in_str = None
    while i < n:
        c = s[i]
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
        elif s.startswith("//", i):
            i = s.find("\n", i)
            if i < 0:
                break
            continue
        elif s.startswith("/*", i):
            i = s.find("*/", i) + 2
            continue
        elif c in "\"'":
            in_str = c
        elif c == "{":
            if depth == 0:
                line_start = s.rfind("\n", 0, i) + 1
                # the declaration may span lines: walk back to the line with class/interface/enum
                j = i
                m = None
                while j > 0:
                    ls = s.rfind("\n", 0, j - 1) + 1
                    m = DECL.match(s[ls:j].lstrip()) if s[ls:j].strip() else None
                    if m:
                        line_start = ls
                        break
                    if s[ls:j].strip().endswith((";", "}")):
                        break
                    j = ls
                if m:
                    spans.append([m.group(1), line_start, None])
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and spans and spans[-1][2] is None:
                spans[-1][2] = i + 1
        i += 1
    # pull preceding javadoc and annotations into each span
    for sp in spans:
        st = sp[1]
        while True:
            prev_end = s.rstrip(" \t\n", ) if False else None
            k = s[:st].rstrip()
            if k.endswith("*/"):
                st = k.rfind("/**") if k.rfind("/**") >= 0 else k.rfind("/*")
                continue
            last = k[k.rfind("\n") + 1:]
            if last.strip().startswith("@"):
                st = k.rfind("\n") + 1
                continue
            break
        sp[1] = st
    return spans


def split(path):
    s = path.read_text()
    spans = top_level_spans(s)
    if len(spans) < 2:
        return 0
    head_end = spans[0][1]
    header = s[:head_end]
    # header = package + imports only (drop the license comment duplication? keep it: same project)
    moved = 0
    keep = s
    for name, st, en in reversed(spans):
        if name == path.stem:
            continue
        body = s[st:en]
        (path.parent / (name + ".java")).write_text(header.rstrip() + "\n\n" + body.strip() + "\n")
        keep = keep[:st] + keep[en:]
        moved += 1
    path.write_text(re.sub(r'\n{3,}', "\n\n", keep).rstrip() + "\n")
    return moved


def main():
    for a in sys.argv[1:]:
        p = Path(a)
        for f in (sorted(p.rglob("*.java")) if p.is_dir() else [p]):
            n = split(f)
            if n:
                print("%s: %d classes moved out" % (f, n))


if __name__ == "__main__":
    main()
