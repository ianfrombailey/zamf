#!/usr/bin/env python3
"""
puts upstream open source code in src/Java for a library the dex carries, and finds the matching release.

  upstream.py try <group:artifact> <versions,...> <package> [<dex package>]
      downloads each version's -sources.jar from maven central (into zamf-ghidra/upstream/<artifact>/), puts the
      files the dex has into src/Java (the package renamed when the dex shaded it), builds that package and counts
      classes claim_java.py would refuse. prints one line per version; leaves the last version in place.
  upstream.py put <group:artifact> <version> <package> [<dex package>]
      puts one version in place.

only files whose class exists in the jadx tree are copied (proguard drops unused classes); package-info is skipped.
string constants keep their text: a shading tool may rewrite some (check bccompare.py output for String diffs).
"""
import re
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UP = Path("/Users/ian/Documents/Code/zamf-ghidra/upstream")
JADX = Path("/Users/ian/Documents/Code/zamf-ghidra/jadx/sources")
MAVEN = "https://repo1.maven.org/maven2"
GOOGLE_MAVEN = "https://dl.google.com/dl/android/maven2"  # android support libraries


def jar_for(ga, v):
    g, a = ga.split(":")
    d = UP / a
    d.mkdir(parents=True, exist_ok=True)
    p = d / ("%s-%s-sources.jar" % (a, v))
    if not p.exists():
        repo = GOOGLE_MAVEN if g.startswith("com.android.support") else MAVEN
        url = "%s/%s/%s/%s/%s-%s-sources.jar" % (repo, g.replace(".", "/"), a, v, a, v)
        with urllib.request.urlopen(url) as r:
            p.write_bytes(r.read())
    return p


def put(ga, v, pkg, dexpkg):
    src = pkg.replace(".", "/") + "/"
    dst = ROOT / "src" / "Java" / dexpkg.replace(".", "/")
    jad = JADX / dexpkg.replace(".", "/")
    z = zipfile.ZipFile(jar_for(ga, v))
    n = 0
    for name in z.namelist():
        if not name.startswith(src) or not name.endswith(".java") or name.endswith("package-info.java"):
            continue
        rel = name[len(src):]
        if not (jad / rel).exists():
            continue
        raw = z.read(name)
        try:
            s = raw.decode("utf-8")
        except UnicodeDecodeError:
            s = raw.decode("latin-1")
        if dexpkg != pkg:
            s = re.sub(r"\b" + re.escape(pkg) + r"\b", dexpkg, s)
        (dst / rel).parent.mkdir(parents=True, exist_ok=True)
        (dst / rel).write_text(s)
        n += 1
    missing = [str(p.relative_to(jad)) for p in jad.rglob("*.java")
               if not (dst / p.relative_to(jad)).exists()]
    return n, missing


def score(dexpkg):
    d = "src/Java/" + dexpkg.replace(".", "/")
    b = subprocess.run([str(ROOT / "tools" / "javabuild.sh"), "build/java", d], cwd=ROOT, capture_output=True,
                       text=True)
    errs = (b.stdout + b.stderr).count("error:")
    c = subprocess.run([sys.executable, str(ROOT / "tools" / "claim_java.py"), "--check", d], cwd=ROOT,
                       capture_output=True, text=True).stdout
    bad = c.count("NOT claimed")
    return errs, bad


def main():
    cmd, ga = sys.argv[1], sys.argv[2]
    vers = sys.argv[3].split(",")
    pkg = sys.argv[4]
    dexpkg = sys.argv[5] if len(sys.argv) > 5 else pkg
    for v in vers:
        try:
            n, missing = put(ga, v, pkg, dexpkg)
        except Exception as e:
            print(v, "failed:", e)
            continue
        if cmd == "put":
            print(v, n, "files;", len(missing), "dex files without upstream source:", " ".join(missing[:10]))
            return
        errs, bad = score(dexpkg)
        print("%s: %d files, %d without upstream, build errors %d, classes refused %d" % (v, n, len(missing), errs,
                                                                                       bad))


if __name__ == "__main__":
    main()
