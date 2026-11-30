#!/usr/bin/env python3
"""
lists likely function starts in .text that no ghidra function covers, for GapFunctions.java: a gap whose first
word is an unconditional arm instruction is taken as arm code, one that starts with a thumb push {.., lr} or
sub sp as thumb code.

usage: tools/gaps.py <out.txt>   (reads progress/functions.csv)
"""
import csv
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIB = ROOT / "game" / "lib" / "armeabi" / "libzamf1.so"


def main():
    b = LIB.read_bytes()
    shoff, = struct.unpack_from("<I", b, 32)
    shnum, shstr = struct.unpack_from("<HH", b, 48)
    secs = [struct.unpack_from("<10I", b, shoff + 40 * i) for i in range(shnum)]
    names = b[secs[shstr][4]:]
    text = next(s for s in secs if names[s[0]:names.index(0, s[0])] == b".text")
    lo, hi = text[3], text[3] + text[5]
    funcs = sorted((int(r["address"], 16), int(r["size"])) for r in csv.DictReader(open(ROOT / "progress" / "functions.csv")))
    out, cur = [], lo
    for a, s in funcs + [(hi, 0)]:
        if not lo <= a <= hi:
            continue
        if a - cur >= 8:
            g = (cur + 3) & ~3
            word = struct.unpack_from("<I", b, g)[0]
            half = struct.unpack_from("<H", b, cur)[0]
            if word >> 28 == 0xE and word != 0xE1A00000:
                out.append(f"{g:08x} A")
            elif half & 0xFF00 == 0xB500 or half & 0xFF80 == 0xB080:
                out.append(f"{cur:08x} T")
        cur = max(cur, a + s)
    Path(sys.argv[1]).write_text("\n".join(out) + "\n")
    print(f"{len(out)} candidate starts")


if __name__ == "__main__":
    main()
