#!/usr/bin/env python3
"""
looks things up in a cache made by export.py, without ghidra. the cache dir comes from --cache or DECOMP_CACHE.

    cache.py fn <addr>...              decompiles of the functions containing the addresses
    cache.py asm <addr>...             their disassembly
    cache.py range <lo> <hi> [-u]      decompiles of every function in [lo,hi); -u skips done ones
    cache.py callers <addr>...         functions (or ?data addresses) that reference each function
    cache.py callees <addr>...         calls and data references of each function, in order
    cache.py str <addr>...             the string at each address
    cache.py strrefs <text>...         functions referencing a string that contains the text
    cache.py undone <lo> <hi>          undone functions in [lo,hi) with sizes

addresses are hex without 0x. -u and undone read done.txt from --done or DECOMP_DONE, and treat funclets of done
functions (funclets.txt next to done.txt, "funclet parent" per line) as done too. stdlib only.
"""
import bisect
import csv
import os
import re
import sys
from functools import lru_cache

HEADER = re.compile(r"(?m)^(?=@@ )")


def die(msg):
    sys.exit(msg)


class Cache:
    def __init__(self, root):
        self.root = root
        with open(os.path.join(root, "functions.csv")) as f:
            rows = list(csv.DictReader(f))
        self.starts = [int(r["address"], 16) for r in rows]
        self.sizes = [int(r["size"]) for r in rows]
        self.names = [r["name"] for r in rows]
        self.index = {s: i for i, s in enumerate(self.starts)}

    def name(self, entry):
        i = self.index.get(entry)
        return self.names[i] if i is not None else ""

    def containing(self, addr):
        i = bisect.bisect_right(self.starts, addr) - 1
        if i >= 0 and addr < self.starts[i] + max(self.sizes[i], 1):
            return self.starts[i]
        return None

    @lru_cache(maxsize=64)
    def blocks(self, kind, blk):
        ext = {"dec": ".c", "asm": ".s"}[kind]
        path = os.path.join(self.root, kind, f"{blk:x}{ext}")
        if not os.path.exists(path):
            return {}
        out = {}
        for part in HEADER.split(open(path, errors="replace").read()):
            m = re.match(r"@@ \S+ @ ([0-9a-f]+)", part)
            if m:
                out[int(m.group(1), 16)] = part
        return out

    def body(self, kind, entry):
        return self.blocks(kind, entry >> 16).get(entry)

    @lru_cache(maxsize=64)
    def refs_block(self, blk):
        path = os.path.join(self.root, "refs", f"{blk:x}.txt")
        out = {}
        if not os.path.exists(path):
            return out
        cur = None
        for line in open(path):
            p = line.split()
            if not p:
                continue
            if p[0] == "F":
                cur = out.setdefault(int(p[1], 16), {"out": [], "in": []})
            elif p[0] == ">":
                cur["out"].append((p[1], p[2]))
            elif p[0] == "<":
                cur["in"].append(p[1])
        return out

    def refs(self, entry):
        return self.refs_block(entry >> 16).get(entry, {"out": [], "in": []})

    @lru_cache(maxsize=1)
    def strings(self):
        out = {}
        for line in open(os.path.join(self.root, "strings.txt"), errors="replace"):
            a, _, s = line.rstrip("\n").partition("\t")
            out[int(a, 16)] = s
        return out

    def all_refs(self):
        for name in sorted(os.listdir(os.path.join(self.root, "refs"))):
            if name.endswith(".txt"):
                yield from self.refs_block(int(name[:-4], 16)).items()


def load_done(path):
    if not path:
        die("needs done.txt: pass --done or set DECOMP_DONE")
    done = {int(l.split()[0], 16) for l in open(path) if l.strip() and not l.startswith("#")}
    fl = os.path.join(os.path.dirname(path), "funclets.txt")
    if os.path.exists(fl):
        for l in open(fl):
            p = l.split("#", 1)[0].split()
            if len(p) >= 2 and int(p[1], 16) in done:
                done.add(int(p[0], 16))
    return done


def main():
    argv = sys.argv[1:]
    root = os.environ.get("DECOMP_CACHE")
    done_path = os.environ.get("DECOMP_DONE")
    undone_only = False
    rest = []
    i = 0
    while i < len(argv):
        if argv[i] == "--cache":
            root = argv[i + 1]; i += 2
        elif argv[i] == "--done":
            done_path = argv[i + 1]; i += 2
        elif argv[i] == "-u":
            undone_only = True; i += 1
        else:
            rest.append(argv[i]); i += 1
    if not rest:
        die(__doc__.strip())
    if not root:
        die("no cache: pass --cache or set DECOMP_CACHE")
    c = Cache(root)
    cmd, args = rest[0], rest[1:]
    w = sys.stdout.write

    def entries(addrs):
        for a in addrs:
            e = c.containing(int(a, 16))
            if e is None:
                w(f"@@ no function for {a}\n")
            else:
                yield e

    if cmd in ("fn", "asm"):
        for e in entries(args):
            w(c.body("dec" if cmd == "fn" else "asm", e) or f"@@ {e:x} not in the cache\n")
    elif cmd in ("range", "undone"):
        lo, hi = int(args[0], 16), int(args[1], 16)
        done = load_done(done_path) if (undone_only or cmd == "undone") else set()
        i = bisect.bisect_left(c.starts, lo)
        while i < len(c.starts) and c.starts[i] < hi:
            e = c.starts[i]
            if e not in done:
                if cmd == "undone":
                    w(f"{e:x} {c.sizes[i]} {c.names[i]}\n")
                else:
                    w(c.body("dec", e) or f"@@ {e:x} not in the cache\n")
            i += 1
    elif cmd in ("callers", "callees"):
        for e in entries(args):
            r = c.refs(e)
            if cmd == "callers":
                w(f"@@ callers of {e:x}: {len(r['in'])}\n")
                for f in r["in"]:
                    w(f"   {f} {'' if f.startswith('?') else c.name(int(f, 16))}\n")
            else:
                w(f"@@ callees of {e:x}: {len(r['out'])}\n")
                strs = c.strings()
                for kind, t in r["out"]:
                    ta = int(t, 16)
                    extra = ""
                    if ta in strs:
                        extra = f' "{strs[ta]}"'
                    else:
                        extra = " " + c.name(ta) if ta in c.index else ""
                    w(f"   {kind} {t}{extra}\n")
    elif cmd == "str":
        strs = c.strings()
        for a in args:
            w(f"{a} {strs.get(int(a, 16), '-')}\n")
    elif cmd == "strrefs":
        strs = c.strings()
        want = {a for a, s in strs.items() if any(t in s for t in args)}
        for e, r in c.all_refs():
            hits = [int(t, 16) for k, t in r["out"] if k == "D" and int(t, 16) in want]
            if hits:
                w(f"{e:x} {c.name(e)}: " +
                  ", ".join(f'"{strs[h]}"' for h in dict.fromkeys(hits)) + "\n")
    else:
        die(__doc__.strip())


if __name__ == "__main__":
    main()
