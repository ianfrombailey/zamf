#!/usr/bin/env python3
"""
exports the whole program into a cache directory through a running ghidra server, so later lookups read files
instead of asking ghidra:

    export.py <cache dir> [--jobs N] [--force] [--only dec,asm,refs] [--range lo hi]

    functions.csv       every .text function (ExportFunctions.java)
    strings.txt         every defined string, "addr<tab>text" (AllStrings.java)
    dec/<block>.c       decompiles per 64 KB block, "@@ name @ addr size n" headers (DecompileRange.java)
    asm/<block>.s       disassembly per block (DisasmRange.java)
    refs/<block>.txt    calls, data refs and referencers per block (RefGraph.java)

blocks already in the cache are skipped unless --force, so an interrupted export picks up where it stopped. the
cache is a snapshot: names changed in ghidra later only show up after re-exporting (--force, or delete the block
files to redo). the socket comes from GHIDRA_SOCKET, the server must have the scripts above on its script path.
stdlib only.
"""
import argparse
import concurrent.futures as cf
import csv
import json
import os
import socket
import sys
import time

KINDS = {
    "dec": ("DecompileRange.java", "dec", ".c"),
    "asm": ("DisasmRange.java", "asm", ".s"),
    "refs": ("RefGraph.java", "refs", ".txt"),
}


def gs(sock, script, *args):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(sock)
    s.sendall((json.dumps({"cmd": "run", "script": script, "args": list(args)}) + "\n").encode())
    data = b""
    while not data.endswith(b"\n"):
        chunk = s.recv(1 << 20)
        if not chunk:
            break
        data += chunk
    resp = json.loads(data)
    if resp.get("code") != 0:
        raise RuntimeError(f"{script} {' '.join(args)}: {resp.get('err', '')[-2000:]}")
    return resp.get("out", "")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("cache")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) - 2))
    p.add_argument("--force", action="store_true")
    p.add_argument("--only", default="dec,asm,refs")
    p.add_argument("--range", nargs=2, metavar=("LO", "HI"), help="only the 64 KB blocks overlapping [lo,hi)")
    a = p.parse_args()
    sock = os.environ.get("GHIDRA_SOCKET") or sys.exit("set GHIDRA_SOCKET to the ghidra server's socket")
    cache = os.path.abspath(a.cache)
    kinds = [k for k in a.only.split(",") if k]
    for k in kinds:
        if k not in KINDS:
            sys.exit(f"unknown kind {k}, expected {','.join(KINDS)}")
        os.makedirs(os.path.join(cache, KINDS[k][1]), exist_ok=True)

    t0 = time.time()
    funcs = os.path.join(cache, "functions.csv")
    gs(sock, "ExportFunctions.java", funcs)
    gs(sock, "AllStrings.java", os.path.join(cache, "strings.txt"))
    with open(funcs) as f:
        blocks = sorted({int(r["address"], 16) >> 16 for r in csv.DictReader(f)})
    if a.range:
        lo, hi = (int(x, 16) for x in a.range)
        blocks = [b for b in blocks if (b + 1) << 16 > lo and b << 16 < hi]
    print(f"{len(blocks)} blocks of 64 KB, {a.jobs} jobs", flush=True)

    # DisasmRange and RefGraph write the path they are given, DecompileRange writes <dir>/<block>.c itself
    jobs = []
    for k in kinds:
        script, sub, ext = KINDS[k]
        for b in blocks:
            out = os.path.join(cache, sub, f"{b:x}{ext}")
            if os.path.exists(out) and not a.force:
                continue
            jobs.append((k, b, script, out))

    def run(k, b, script, out):
        # write to a temporary name and move it in place after, so an interrupted block is redone next time
        lo, hi = f"{b << 16:x}", f"{(b + 1) << 16:x}"
        if k == "dec":
            tmp = os.path.join(cache, "dec", f".tmp-{b:x}")
            os.makedirs(tmp, exist_ok=True)
            gs(sock, script, tmp, lo, hi)
            made = os.path.join(tmp, f"{b:x}.c")
            if os.path.exists(made):
                os.replace(made, out)
            os.rmdir(tmp)
        else:
            gs(sock, script, out + ".tmp", lo, hi)
            os.replace(out + ".tmp", out)

    done = 0
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        futs = {ex.submit(run, *j): (j[0], j[1]) for j in jobs}
        for fut in cf.as_completed(futs):
            k, b = futs[fut]
            done += 1
            try:
                fut.result()
            except Exception as e:
                print(f"failed {k} {b:x}: {e}", file=sys.stderr, flush=True)
            if done % 20 == 0 or done == len(jobs):
                print(f"{done}/{len(jobs)} ({time.time() - t0:.0f}s)", flush=True)
    with open(os.path.join(cache, "export.json"), "w") as f:
        json.dump({"exported": time.strftime("%Y-%m-%d %H:%M:%S"), "blocks": len(blocks), "kinds": kinds}, f)
    print(f"done in {time.time() - t0:.0f}s: {cache}")


if __name__ == "__main__":
    main()
