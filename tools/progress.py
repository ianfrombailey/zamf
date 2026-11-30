#!/usr/bin/env python3
"""
decomp progress, in two parts weighted by code size:
  native  bytes of the native library's functions decompiled into src/ (progress/functions.csv, progress/done.txt)
  java    bytes of dalvik code of classes.dex methods decompiled into src/Java (progress/methods.csv,
          progress/done-java.txt)
the total adds both byte counts.

usage: tools/progress.py [--readme]
  --readme  also writes the result into README.md between the progress markers
"""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FUNCTIONS = ROOT / "progress" / "functions.csv"
DONE = ROOT / "progress" / "done.txt"
UPSTREAM = ROOT / "progress" / "upstream.txt"
METHODS = ROOT / "progress" / "methods.csv"
DONE_JAVA = ROOT / "progress" / "done-java.txt"
README = ROOT / "README.md"

# native address ranges built from upstream source instead of decompiled, one "(lo, hi),  # what" per range.
EXCLUDED = [
]


def lines(path):
    """non-empty lines, "#" starts a comment."""
    if not path.exists():
        return []
    return [l.split("#", 1)[0].strip() for l in path.read_text().splitlines() if l.split("#", 1)[0].strip()]


def native():
    done = {int(l.split()[0], 16) for l in lines(DONE)}
    upstream = {int(l.split()[0], 16) for l in lines(UPSTREAM)}
    tb = db = tf = df = 0
    known = set()
    with FUNCTIONS.open() as f:
        for row in csv.DictReader(f):
            a = int(row["address"], 16)
            if a in upstream or any(lo <= a < hi for lo, hi in EXCLUDED):
                continue
            s = int(row["size"])
            known.add(a)
            tb += s; tf += 1
            if a in done:
                db += s; df += 1
    if done - known:
        print("warning: done.txt has addresses that aren't counted functions: " + ", ".join(f"{a:08x}" for a in sorted(done - known)))
    return db, tb, df, tf


def java():
    done = {l.split()[0] for l in lines(DONE_JAVA)}
    tb = db = tf = df = 0
    known = set()
    if METHODS.exists():
        with METHODS.open() as f:
            for row in csv.DictReader(f):
                s = int(row["size"])
                known.add(row["signature"])
                tb += s; tf += 1
                if row["signature"] in done:
                    db += s; df += 1
    if done - known:
        print("warning: done-java.txt has methods that aren't in methods.csv: " + ", ".join(sorted(done - known)[:20]))
    return db, tb, df, tf


def line(label, db, tb, df, tf, unit):
    pct = 100 * db / tb if tb else 0.0
    return pct, f"{label} **{pct:.2f}%** ({db:,} / {tb:,} bytes, {df:,} / {tf:,} {unit})"


def main():
    n, j = native(), java()
    total = [a + b for a, b in zip(n, j)]
    pct, head = line("Total", *total, "functions and methods")
    rows = [head, "", "| Part | Progress |", "|---|---|"]
    for label, part, unit in (("Native library", n, "functions"), ("Java (classes.dex)", j, "methods")):
        _, text = line("", *part, unit)
        rows.append(f"| {label} | {text.strip()} |")
    summary = "\n".join(rows)
    print(summary.replace("**", ""))

    if "--readme" in sys.argv:
        text = README.read_text()
        new = re.sub(r"(<!-- progress -->).*?(<!-- /progress -->)", lambda m: f"{m.group(1)}\n{summary}\n{m.group(2)}", text, flags=re.S)
        new = re.sub(r"(img\.shields\.io/badge/decompiled-)[\d.]+(%25)", lambda m: f"{m.group(1)}{pct:.2f}{m.group(2)}", new)
        if new == text and summary not in text:
            sys.exit("error: progress markers not found in README.md")
        README.write_text(new)


if __name__ == "__main__":
    main()
