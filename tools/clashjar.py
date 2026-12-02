#!/usr/bin/env python3
"""
writes filtered copies of the original-classes jar for javabuild.sh's clash handling (tools/javaclash.txt):
  clashjar.py <orig jar> <out dir>   ->  <out dir>/orig-main.jar (without the listed classes) and
                                         <out dir>/orig-<n>.jar (without the package of the same name), n = 0, 1 ...
"""
import sys
import zipfile
from pathlib import Path

orig, out = sys.argv[1], Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
names = [l.strip() for l in open(Path(__file__).parent / "javaclash.txt") if l.strip() and not l.startswith("#")]
z = zipfile.ZipFile(orig)
entries = z.namelist()


def write(path, keep):
    if path.exists() and path.stat().st_mtime >= Path(orig).stat().st_mtime:
        return
    with zipfile.ZipFile(path, "w") as w:
        for e in entries:
            if keep(e):
                w.writestr(e, z.read(e))


def is_class(e, n):
    return e == n + ".class" or (e.startswith(n + "$") and e.endswith(".class"))


write(out / "orig-main.jar", lambda e: not any(is_class(e, n) for n in names))
for i, n in enumerate(names):
    write(out / ("orig-%d.jar" % i), lambda e, n=n: not e.startswith(n + "/"))
