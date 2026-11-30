#!/bin/sh
# runs a ghidra script through the server started by tools/ghidra_server.sh: tools/gs.sh <Script.java> [args...]
# tools/gs.sh --ping checks that it is up, tools/gs.sh --stop shuts it down.
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
export GHIDRA_SOCKET="${GHIDRA_SOCKET:-$GHIDRA_PROJECT/zamf.sock}"
exec python3 "$(dirname "$0")/server/gs.py" "$@"
