#!/usr/bin/env python3
"""
lists the sized function symbols of a 32-bit little-endian arm elf (.dynsym and .symtab), one per address.

usage: elf_funcs.py <lib.so> <out.txt>

writes "<address> <size> <T|A>" lines (hex address, decimal size, T for thumb). FixBodies.java reads the file to
give every symbol its full body in ghidra.
"""
import struct
import sys


def main():
    b = open(sys.argv[1], "rb").read()
    if b[:4] != b"\x7fELF" or b[4] != 1 or b[5] != 1:
        sys.exit("error: not a 32-bit little-endian elf")
    shoff, = struct.unpack_from("<I", b, 32)
    shnum, shstr = struct.unpack_from("<HH", b, 48)
    secs = [struct.unpack_from("<10I", b, shoff + 40 * i) for i in range(shnum)]
    funcs = {}
    for s in secs:
        if s[1] not in (2, 11):  # SHT_SYMTAB, SHT_DYNSYM
            continue
        for i in range(s[5] // 16):
            _, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", b, s[4] + 16 * i)
            if info & 0xF == 2 and shndx and size:
                a = value & ~1
                funcs[a] = max(funcs.get(a, (0, ""))[0], size), "T" if value & 1 else "A"
    with open(sys.argv[2], "w") as f:
        for a in sorted(funcs):
            f.write(f"{a:08x} {funcs[a][0]} {funcs[a][1]}\n")
    print(f"{len(funcs)} sized function symbols")


if __name__ == "__main__":
    main()
