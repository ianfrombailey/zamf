#!/usr/bin/env python3
"""
disassembles functions of the native library with llvm-objdump and annotates thumb pc-relative loads: the literal
word, and after the matching "add rX, pc" the address it forms, with the string, symbol or got slot found there.

usage: tools/dis.py <name or hex address>...
"""
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIB = ROOT / "game" / "lib" / "armeabi" / "libzamf1.so"
OBJDUMP = "/opt/homebrew/opt/llvm/bin/llvm-objdump"


def load():
    b = LIB.read_bytes()
    shoff, = struct.unpack_from("<I", b, 32)
    shnum, shstr = struct.unpack_from("<HH", b, 48)
    secs = [struct.unpack_from("<10I", b, shoff + 40 * i) for i in range(shnum)]
    names = b[secs[shstr][4]:]
    sec = {names[s[0]:names.index(0, s[0])].decode(): s for s in secs}
    syms, sizes = {}, {}
    for tab, strs in ((".dynsym", ".dynstr"), (".symtab", ".strtab")):
        if tab not in sec:
            continue
        t, st = sec[tab], sec[strs]
        for i in range(t[5] // 16):
            n, v, sz, info, _, shndx = struct.unpack_from("<IIIBBH", b, t[4] + 16 * i)
            name = b[st[4] + n:b.index(0, st[4] + n)].decode()
            if shndx and name:
                syms.setdefault(v & ~1 if info & 0xF == 2 else v, name)
                if info & 0xF == 2:
                    sizes[name] = (v & ~1, sz)
    # relocations naming external symbols at got slots
    got = {}
    ds, dstr = sec[".dynsym"], sec[".dynstr"]
    for rel in (".rel.dyn", ".rel.plt"):
        if rel not in sec:
            continue
        r = sec[rel]
        for i in range(r[5] // 8):
            off, info = struct.unpack_from("<II", b, r[4] + 8 * i)
            si = info >> 8
            if si:
                n = struct.unpack_from("<I", b, ds[4] + 16 * si)[0]
                got[off] = b[dstr[4] + n:b.index(0, dstr[4] + n)].decode()
    # plt: a 20-byte header, then one 12-byte entry per .rel.plt relocation, in order
    p, rp = sec[".plt"], sec[".rel.plt"]
    for i in range(rp[5] // 8):
        _, info = struct.unpack_from("<II", b, rp[4] + 8 * i)
        n = struct.unpack_from("<I", b, ds[4] + 16 * (info >> 8))[0]
        syms[p[3] + 20 + 12 * i] = b[dstr[4] + n:b.index(0, dstr[4] + n)].decode() + "@plt"
    # bytes past a load segment's file size are .bss: nothing to read there
    global BACKED
    phoff, = struct.unpack_from("<I", b, 28)
    phnum, = struct.unpack_from("<H", b, 44)
    BACKED = []
    for i in range(phnum):
        ptype, off, va, _, filesz, _, _, _ = struct.unpack_from("<8I", b, phoff + 32 * i)
        if ptype == 1:
            BACKED.append((va, va + filesz, off - va))
    return b, syms, sizes, got


def file_offset(a):
    for lo, hi, delta in BACKED:
        if lo <= a < hi:
            return a + delta
    return None


def describe(b, syms, got, a):
    if a in got:
        return f"got[{got[a]}]"
    if a in syms:
        return syms[a]
    if file_offset(a) is None:
        return "(bss)"
    a = file_offset(a)
    if 0 <= a < len(b):
        end = b.find(b"\0", a, a + 200)
        s = b[a:end] if end > a else b""
        if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in s):
            return repr(s.decode())
        return f"[{struct.unpack_from('<I', b, a & ~3)[0]:08x}]" if a + 4 <= len(b) else ""
    return ""


def main():
    b, syms, sizes, got = load()
    for arg in sys.argv[1:]:
        if re.fullmatch(r"[0-9a-fA-F]+-[0-9a-fA-F]+", arg):
            # an address range lo-hi
            lo, hi = (int(x, 16) for x in arg.split("-"))
            name, size = syms.get(lo, arg), hi - lo
        elif re.fullmatch(r"[0-9a-fA-F]+", arg):
            lo = int(arg, 16)
            name, size = syms.get(lo, arg), next((s for a, s in sizes.values() if a == lo), 0x200)
        else:
            name = arg
            lo, size = sizes[arg]
        out = subprocess.run([OBJDUMP, "-d", "--no-show-raw-insn", "--triple=thumbv5te-linux-androideabi",
                              f"--start-address={lo:#x}", f"--stop-address={lo + size:#x}", str(LIB)],
                             capture_output=True, text=True).stdout
        print(f"@@ {name} @ {lo:08x} size {size}")
        lit = {}
        for line in out.splitlines():
            m = re.match(r"\s+([0-9a-f]+):\s+(.*)", line)
            if not m:
                continue
            pc, ins = int(m.group(1), 16), m.group(2).split("@")[0].rstrip()
            note = ""
            mm = re.match(r"ldr\s+(r\d+), \[pc, #(0x[0-9a-f]+|\d+)\]", ins)
            if mm:
                addr = ((pc + 4) & ~3) + int(mm.group(2), 0)
                word = struct.unpack_from("<I", b, addr)[0]
                lit[mm.group(1)] = word
                note = f"= {word:#x}"
                d = describe(b, syms, got, word)
                if d and word in syms:
                    note += f" {d}"
            mm = re.match(r"add\s+(r\d+), pc$", ins)
            if mm and mm.group(1) in lit:
                a = (lit.pop(mm.group(1)) + pc + 4) & 0xFFFFFFFF
                note = f"-> {a:#x} {describe(b, syms, got, a)}"
            mm = re.match(r"(bl|blx)\s+(0x[0-9a-f]+)", ins)
            if mm:
                note = syms.get(int(mm.group(2), 16), "")
                ins = f"{mm.group(1)} {mm.group(2)}"
            print(f"{pc:08x}  {ins:40s} {note}".rstrip())


if __name__ == "__main__":
    main()
