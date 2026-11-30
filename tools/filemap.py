#!/usr/bin/env python3
"""
maps functions of the native library to their original source files. a function that loads a __FILE__ path
(thumb "ldr rX, [pc, #n]" then "add rX, pc") belongs to that file; functions between two functions of the same file
are given that file too. writes "address,size,file,name" rows (file empty when unknown).

usage: tools/filemap.py <out.csv>
"""
import csv
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import dis as D  # noqa: E402

PREFIX = b"/zamf/android/jni/"


def main():
    b, syms, sizes, _ = D.load()
    funcs = sorted((a, s, n) for n, (a, s) in sizes.items())
    seen, rows = set(), []
    for a, size, name in funcs:
        if a in seen:
            continue
        seen.add(a)
        files = {}
        for pc in range(a, a + size - 2, 2):
            h = struct.unpack_from("<H", b, pc)[0]
            if h & 0xF800 != 0x4800:
                continue
            rd, imm = (h >> 8) & 7, (h & 0xFF) * 4
            lit = ((pc + 4) & ~3) + imm
            if lit + 4 > len(b):
                continue
            word = struct.unpack_from("<I", b, lit)[0]
            for q in range(pc + 2, min(pc + 12, a + size), 2):
                if struct.unpack_from("<H", b, q)[0] == 0x4478 | rd:
                    t = (word + q + 4) & 0xFFFFFFFF
                    off = D.file_offset(t)
                    if off is not None and b[off:off + 9] == b"/Volumes/":
                        s = b[off:b.index(0, off)]
                        i = s.find(PREFIX)
                        if i >= 0:
                            f = s[i + len(PREFIX):].decode()
                            files[f] = files.get(f, 0) + 1
                    break
        cpp = {f: c for f, c in files.items() if not f.endswith(".h")}
        best = max(cpp or files, key=lambda f: (cpp or files)[f]) if files else ""
        rows.append([a, size, best, name])
    # fill unknown runs that sit between two functions of the same file
    known = [i for i, r in enumerate(rows) if r[2]]
    for i, j in zip(known, known[1:]):
        if rows[i][2] == rows[j][2]:
            for k in range(i + 1, j):
                if not rows[k][2]:
                    rows[k][2] = rows[i][2] + " (between)"
    with open(sys.argv[1], "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["address", "size", "file", "name"])
        for a, s, fl, n in rows:
            w.writerow([f"{a:08x}", s, fl, n])
    direct = sum(1 for r in rows if r[2] and "(between)" not in r[2])
    between = sum(1 for r in rows if "(between)" in r[2])
    print(f"{len(rows)} functions: {direct} by their own path, {between} between two of one file")


if __name__ == "__main__":
    main()
