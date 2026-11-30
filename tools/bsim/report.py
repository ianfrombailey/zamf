#!/usr/bin/env python3
"""
turns BSimMatches.java output into a report of what each match is in the decomp it came from:

    report.py <matches.tsv> <seeds.txt> [-o report.csv] [--min-sim 0.9] [--min-signif 15] [--named]

seeds.txt has one "<ghidra project dir> <repo dir>" line per seed program ("#" starts a comment). a match is tied
to the seed whose ghidra project dir is in its repository url, and its address is looked up in that repo's
symbols/manual.csv, progress/done.txt and progress/upstream.txt. columns of the csv: address, size, source repo,
source address, source name, source status, similarity, significance. the status is done (in done.txt), named (in
manual.csv), upstream (in upstream.txt), ghidra (a name ghidra gave it, such as an xdk library name from a symbol
database) or unnamed. only the best match of each function is kept, preferring that order, then similarity. small functions match many others with a low significance, so
--min-signif (bsim's confidence score) is the main filter for trusting a match. --named drops matches to functions the seed has no name for. prints a
summary by status. report only: nothing is written to any repo. stdlib only.
"""
import argparse
import csv
import os
import sys
import re
from collections import defaultdict

DEFAULT_NAME = re.compile(r"^(FUN_|Function_|thunk_FUN_|LAB_|FID_conflict:|SUB_)")
RANK = {"done": 4, "named": 3, "upstream": 2, "ghidra": 1, "unnamed": 0}


def read_addr_names(path, sep=None):
    out = {}
    if not os.path.exists(path):
        return out
    for line in open(path, errors="replace"):
        line = line.split("#", 1)[0].strip() if sep is None else line.strip()
        if not line:
            continue
        p = line.split(None, 1) if sep is None else line.split(sep)
        try:
            out[int(p[0], 16)] = p
        except ValueError:
            continue
    return out


class Seed:
    def __init__(self, project, repo):
        self.project = os.path.realpath(os.path.expanduser(project))
        self.repo = os.path.realpath(os.path.expanduser(repo))
        self.name = os.path.basename(self.repo)
        self.manual = {a: (p[1] + "::" + p[2] if len(p) > 2 and p[1] else p[2] if len(p) > 2 else "")
                       for a, p in read_addr_names(os.path.join(self.repo, "symbols", "manual.csv"), ",").items()}
        self.done = set(read_addr_names(os.path.join(self.repo, "progress", "done.txt")))
        self.upstream = {a: (p[1] if len(p) > 1 else "upstream")
                         for a, p in read_addr_names(os.path.join(self.repo, "progress", "upstream.txt")).items()}

    def describe(self, addr, ghidra_name):
        if addr in self.manual:
            return self.manual[addr], "done" if addr in self.done else "named"
        if addr in self.upstream:
            return self.upstream[addr], "upstream"
        if addr in self.done:
            return ghidra_name, "done"
        return ghidra_name, "unnamed" if DEFAULT_NAME.match(ghidra_name) else "ghidra"


def main():
    p = argparse.ArgumentParser()
    p.add_argument("matches")
    p.add_argument("seeds")
    p.add_argument("-o", "--out", default="bsim-report.csv")
    p.add_argument("--min-sim", type=float, default=0.0)
    p.add_argument("--min-signif", type=float, default=0.0)
    p.add_argument("--named", action="store_true")
    a = p.parse_args()

    seeds = []
    for line in open(a.seeds):
        line = line.split("#", 1)[0].split()
        if len(line) >= 2:
            seeds.append(Seed(line[0], line[1]))

    def seed_for(repository):
        for s in seeds:
            if s.project in repository or os.path.basename(s.project) in repository:
                return s
        return None

    best = {}
    with open(a.matches) as f:
        for r in csv.DictReader(f, delimiter="\t"):
            sim = float(r["similarity"])
            if sim < a.min_sim or float(r["significance"]) < a.min_signif:
                continue
            addr = int(r["address"], 16)
            s = seed_for(r["match_repository"])
            maddr = int(r["match_address"], 16)
            name, status = s.describe(maddr, r["match_name"]) if s else (r["match_name"], "unnamed")
            if a.named and status == "unnamed":
                continue
            row = (addr, int(r["size"]), s.name if s else r["match_repository"], maddr, name, status, sim,
                   float(r["significance"]))
            if addr not in best or (RANK[status], sim) > (RANK[best[addr][5]], best[addr][6]):
                best[addr] = row

    count, size = defaultdict(int), defaultdict(int)
    with open(a.out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["address", "size", "source_repo", "source_address", "source_name", "source_status",
                    "similarity", "significance"])
        for addr in sorted(best):
            r = best[addr]
            w.writerow([f"{r[0]:08x}", r[1], r[2], f"{r[3]:08x}", r[4], r[5], f"{r[6]:.4f}", f"{r[7]:.2f}"])
            count[r[5]] += 1
            size[r[5]] += r[1]
    print(f"{len(best)} functions matched, written to {a.out}")
    for st in RANK:
        if count[st]:
            print(f"  {st:9} {count[st]:6} functions {size[st]:10,} bytes")


if __name__ == "__main__":
    main()
