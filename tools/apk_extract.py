#!/usr/bin/env python3
"""
extracts an apk into a directory, checking every entry's crc and refusing paths that leave the directory.

usage: apk_extract.py <file.apk> <out dir>
"""
import os
import sys
import zipfile


def main():
    apk, out = sys.argv[1], os.path.realpath(sys.argv[2])
    with zipfile.ZipFile(apk) as z:
        bad = z.testzip()
        if bad:
            sys.exit(f"error: {bad} fails its crc, the apk is damaged")
        for i in z.infolist():
            dst = os.path.realpath(os.path.join(out, i.filename))
            if not dst.startswith(out + os.sep):
                sys.exit(f"error: {i.filename} leaves the output directory")
            z.extract(i, out)
        print(f"{len(z.infolist())} files extracted into {out}")


if __name__ == "__main__":
    main()
