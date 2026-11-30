#!/bin/sh
# looks things up in the cache made by tools/export_cache.sh, without ghidra: tools/cache.sh fn <addr>... (see
# tools/cache/cache.py for the other commands)
root="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
export DECOMP_CACHE="${DECOMP_CACHE:-$GHIDRA_PROJECT/cache}" DECOMP_DONE="${DECOMP_DONE:-$root/progress/done.txt}"
exec python3 "$(dirname "$0")/cache/cache.py" "$@"
