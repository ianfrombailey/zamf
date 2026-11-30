#!/bin/sh
# creates the ghidra project from game/lib/armeabi/libzamf1.so (the game's native library). the image base is 0, so addresses
# match the file's own virtual addresses (readelf, objdump). replaces any existing libzamf1.so in the project, so back
# the project up first if it holds manual work. the java side (classes.dex) is read with jadx, not ghidra.
# ImportOptions.java turns off the non-returning function guesses, FixBodies.java gives every sized elf symbol its
# full body, and a second analysis pass picks up the code that this newly reached (static functions without symbols).
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
export GHIDRA_HEADLESS_MAXMEM="${GHIDRA_HEADLESS_MAXMEM:-4G}"
root="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/zamf-ghidra}"
headless="$(brew --prefix ghidra)/libexec/support/analyzeHeadless"
filter='REPORT|ERROR|^INFO  [A-Za-z]+\.java> '
mkdir -p "$GHIDRA_PROJECT"
syms="$GHIDRA_PROJECT/elf_funcs.txt"
python3 -I "$root/tools/elf_funcs.py" "$root/game/lib/armeabi/libzamf1.so" "$syms" || exit 1
"$headless" "$GHIDRA_PROJECT" zamf -import "$root/game/lib/armeabi/libzamf1.so" -overwrite \
    -loader ElfLoader -loader-imagebase 0 -analysisTimeoutPerFile 14400 -scriptPath "$root/tools/ghidra" \
    -preScript ImportOptions.java -postScript FixBodies.java "$syms" 2>&1 | grep --line-buffered -E "$filter"
"$headless" "$GHIDRA_PROJECT" zamf -process libzamf1.so -analysisTimeoutPerFile 14400 -scriptPath "$root/tools/ghidra" \
    -preScript ImportOptions.java -postScript FixBodies.java "$syms" 2>&1 | grep --line-buffered -E "$filter"
# functions that nothing calls and that have no symbol (the arm-mode c++ runtime): create them at likely starts in
# the gaps between functions, three rounds, then export the final function list.
for round in 1 2 3; do
    "$root/tools/ghidra.sh" ExportFunctions.java "$root/progress/functions.csv"
    python3 -I "$root/tools/gaps.py" "$GHIDRA_PROJECT/gaps.txt"
    GHIDRA_WRITE=1 "$root/tools/ghidra.sh" GapFunctions.java "$GHIDRA_PROJECT/gaps.txt"
done
"$root/tools/ghidra.sh" ExportFunctions.java "$root/progress/functions.csv"
