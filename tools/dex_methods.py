#!/usr/bin/env python3
"""
lists every method with code in a classes.dex, for the java side of the progress counter.

usage: dex_methods.py <classes.dex> <out.csv>

writes "signature,size,class" rows, where signature is the smali form Lpkg/Class;->name(args)ret and size is the
method's dalvik code in bytes (insns_size * 2). abstract and native methods have no code and are left out.
"""
import csv
import struct
import sys


def uleb(d, o):
    v = s = 0
    while True:
        b = d[o]; o += 1
        v |= (b & 0x7f) << s; s += 7
        if b < 0x80:
            return v, o


def main():
    d = open(sys.argv[1], "rb").read()
    if d[:4] != b"dex\n":
        sys.exit("error: not a dex file")
    (str_n, str_off, type_n, type_off, proto_n, proto_off, _, _, meth_n, meth_off,
     cls_n, cls_off) = struct.unpack_from("<12I", d, 56)

    def string(i):
        o = struct.unpack_from("<I", d, str_off + 4 * i)[0]
        _, o = uleb(d, o)
        return d[o:d.index(0, o)].decode("utf-8", "replace")

    def type_name(i):
        return string(struct.unpack_from("<I", d, type_off + 4 * i)[0])

    def proto(i):
        _, ret, params = struct.unpack_from("<3I", d, proto_off + 12 * i)
        args = ""
        if params:
            n = struct.unpack_from("<I", d, params)[0]
            args = "".join(type_name(struct.unpack_from("<H", d, params + 4 + 2 * k)[0]) for k in range(n))
        return f"({args}){type_name(ret)}"

    rows = []
    for c in range(cls_n):
        cls_idx, _, _, _, _, _, data_off, _ = struct.unpack_from("<8I", d, cls_off + 32 * c)
        if not data_off:
            continue
        cls = type_name(cls_idx)
        o = data_off
        sf, o = uleb(d, o); inf, o = uleb(d, o); dm, o = uleb(d, o); vm, o = uleb(d, o)
        for _ in range(sf + inf):
            _, o = uleb(d, o); _, o = uleb(d, o)
        for count in (dm, vm):
            idx = 0
            for _ in range(count):
                diff, o = uleb(d, o); _, o = uleb(d, o); code, o = uleb(d, o)
                idx += diff
                if not code:
                    continue
                _, p, name = struct.unpack_from("<HHI", d, meth_off + 8 * idx)
                insns = struct.unpack_from("<I", d, code + 12)[0]
                rows.append((f"{cls}->{string(name)}{proto(p)}", insns * 2, cls))
    with open(sys.argv[2], "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["signature", "size", "class"])
        w.writerows(sorted(rows))
    print(f"{len(rows)} methods, {sum(r[1] for r in rows)} bytes of dalvik code")


if __name__ == "__main__":
    main()
