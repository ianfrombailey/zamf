#!/bin/sh
# exports decompiles, disassembly, references, strings and the function list of the whole program into the cache
# (tools/cache/export.py) through the running ghidra server (tools/ghidra_server.sh). extra arguments are passed on.
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
export GHIDRA_SOCKET="${GHIDRA_SOCKET:-$GHIDRA_PROJECT/zamf.sock}"
exec python3 "$(dirname "$0")/cache/export.py" "${DECOMP_CACHE:-$GHIDRA_PROJECT/cache}" "$@"
