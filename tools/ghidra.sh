#!/bin/sh
# runs a ghidra script from tools/ghidra against the project: tools/ghidra.sh <Script.java> [args...]
# set GHIDRA_WRITE=1 for scripts that change the project (ApplyNames).
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
export GHIDRA_HEADLESS_MAXMEM="${GHIDRA_HEADLESS_MAXMEM:-4G}"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
mode=-readOnly
[ -n "$GHIDRA_WRITE" ] && mode=
script="$1"; shift
"$(brew --prefix ghidra)/libexec/support/analyzeHeadless" "$GHIDRA_PROJECT" zamf -process libzamf1.so -noanalysis $mode \
    -scriptPath "$(dirname "$0")/ghidra" -postScript "$script" "$@" 2>&1 | grep -E '^INFO  [A-Za-z]+\.java> ' | sed -E 's/^INFO  [A-Za-z]+\.java> //; s/ \(GhidraScript\) *$//'
