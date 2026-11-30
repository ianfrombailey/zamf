#!/bin/sh
# decompiles game/classes.dex with jadx into the reference tree (default: the ghidra project folder's jadx/, outside
# the repo). the reference is read, never copied into src/Java unchecked. extra arguments are passed to jadx.
root="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
out="${JADX_OUT:-$GHIDRA_PROJECT/jadx}"
exec jadx --no-res --show-bad-code -d "$out" "$@" "$root/game/classes.dex"
