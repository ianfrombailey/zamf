#!/bin/sh
# decompiles every function from progress/functions.csv in [lo, hi) through the ghidra server, with the build
# server's __FILE__ paths cut down to the part after jni/: tools/dec.sh <lo hex> <hi hex>
root="$(cd "$(dirname "$0")/.." && pwd)"
addrs=$(python3 -I - "$1" "$2" "$root/progress/functions.csv" <<'PY'
import csv, sys
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
print(" ".join(r["address"] for r in csv.DictReader(open(sys.argv[3])) if lo <= int(r["address"], 16) < hi))
PY
)
[ -n "$addrs" ] || { echo "no functions in range"; exit 1; }
"$root/tools/gs.sh" Decompile.java $addrs | sed -E 's|"/Volumes/ServerHD/buildAgent/work/[0-9a-f]+/bl_dev/zamf/android/jni/([^"]*)"|"jni/\1"|g'
