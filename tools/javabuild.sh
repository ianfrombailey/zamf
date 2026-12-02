#!/bin/sh
# compiles src/Java with javac against the android-21 android.jar. classes not written yet come from the original
# classes (a dex2jar of game/classes.dex, outside the repo, read only as the classpath).
#
# compile-only, never part of the output:
#   tools/javastubs-boot   android classes the game calls that android-21 lost (ahead of android.jar)
#   tools/javastubs        stubs of sdks that are not in the apk and not on maven (unity, ad networks ...)
#   $ZAMF_COMPILE_JARS/*.jar   real libraries from maven central (joda-time, snappy, jsr305 ...)
#   tools/javastubs-gmsold    an older play services api; only the files in its USERS list compile against it,
#                             in a second pass
#   tools/javastubs-pass-*/   the same for other cases: each folder's stubs go ahead of everything else, only for
#                             the files in its USERS list (classes the dex code calls that the dex itself lacks)
#
# usage: tools/javabuild.sh [outdir [package dir...]]   (default build/java, all of src/Java)
#        e.g. tools/javabuild.sh build/java src/Java/com/glu   (only those sources; the rest from the jar)
# env:   JAVA_HOME (default homebrew openjdk@21), ANDROID_SDK, ZAMF_ORIG_JAR, ZAMF_COMPILE_JARS
root="$(cd "$(dirname "$0")/.." && pwd)"
JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
SDK="${ANDROID_SDK:-/opt/homebrew/share/android-commandlinetools}"
ORIG="${ZAMF_ORIG_JAR:-/Users/ian/Documents/Code/zamf-ghidra/classes-orig.jar}"
JARS="${ZAMF_COMPILE_JARS:-/Users/ian/Documents/Code/zamf-ghidra/compilejars}"
ANDROID="$SDK/platforms/android-21/android.jar"
out="${1:-$root/build/java}"
list="$out.list"
[ $# -gt 0 ] && shift
dirs="$*"
[ -z "$dirs" ] && dirs="$root/src/Java"

javac() {
    "$JAVA_HOME/bin/javac" -nowarn -Xlint:-options -Xmaxerrs 1000 -encoding UTF-8 -source 8 -target 8 "$@"
}

# the stubs, each into its own folder next to the output
boot="$out-stubs-boot"
stubs="$out-stubs"
mkdir -p "$out" "$boot" "$stubs"
find "$root/tools/javastubs-boot" -name '*.java' > "$boot.list"
[ -s "$boot.list" ] && javac -bootclasspath "$ANDROID" -d "$boot" @"$boot.list"
extra=""
for j in "$JARS"/*.jar; do
    [ -f "$j" ] && extra="$extra:$j"
done
find "$root/tools/javastubs" -name '*.java' > "$stubs.list"
[ -s "$stubs.list" ] && javac -bootclasspath "$boot:$ANDROID" -cp "$ORIG$extra" -d "$stubs" @"$stubs.list"

find $dirs -name '*.java' > "$list.all"
# classes that clash with a package name compile on their own (tools/javaclash.txt)
clash="$out-clash"
python3 "$root/tools/clashjar.py" "$ORIG" "$clash"
: > "$list.clash"
for c in $(grep -v '^#' "$root/tools/javaclash.txt"); do
    grep -E "(^|/)src/Java/$c(\\\$[^/]*)?\.java\$" "$list.all" >> "$list.clash"
done
grep -vxF -f "$list.clash" "$list.all" > "$list.all2" && mv "$list.all2" "$list.all"
ORIG="$clash/orig-main.jar"
old="$root/tools/javastubs-gmsold"
: > "$list.old"
for f in $(cat "$old/USERS" "$root"/tools/javastubs-pass-*/USERS 2>/dev/null); do
    grep -F "$f" "$list.all" >> "$list.old"
done
grep -vxF -f "$list.old" "$list.all" > "$list"
if [ ! -s "$list" ] && [ ! -s "$list.old" ]; then
    echo "no java sources"
    exit 0
fi
[ -s "$list" ] && javac -bootclasspath "$boot:$ANDROID" -cp "$ORIG:$stubs$extra" -d "$out" @"$list"
i=0
for c in $(grep -v '^#' "$root/tools/javaclash.txt"); do
    grep -E "(^|/)src/Java/$c(\\\$[^/]*)?\.java\$" "$list.clash" > "$list.clash$i"
    [ -s "$list.clash$i" ] && javac -bootclasspath "$boot:$ANDROID" -cp "$clash/orig-$i.jar:$stubs$extra" -d "$out" @"$list.clash$i"
    i=$((i + 1))
done
if [ -s "$list.old" ]; then
    oldout="$out-stubs-gmsold"
    mkdir -p "$oldout"
    find "$old" -name '*.java' > "$oldout.list"
    javac -bootclasspath "$boot:$ANDROID" -cp "$ORIG:$stubs" -d "$oldout" @"$oldout.list"
    : > "$list.gms"
    for f in $(cat "$old/USERS"); do grep -F "$f" "$list.old" >> "$list.gms"; done
    [ -s "$list.gms" ] && javac -bootclasspath "$boot:$ANDROID" -cp "$oldout:$out:$ORIG:$stubs$extra" -d "$out" @"$list.gms"
    for d in "$root"/tools/javastubs-pass-*/; do
        [ -d "$d" ] || continue
        n=$(basename "$d")
        pout="$out-stubs-$n"
        mkdir -p "$pout"
        find "$d" -name '*.java' > "$pout.list"
        javac -bootclasspath "$boot:$ANDROID" -cp "$out:$ORIG:$stubs$extra" -d "$pout" @"$pout.list"
        : > "$pout.users"
        for f in $(cat "$d/USERS"); do grep -F "$f" "$list.old" >> "$pout.users"; done
        [ -s "$pout.users" ] && javac -bootclasspath "$boot:$ANDROID" -cp "$pout:$out:$ORIG:$stubs$extra" -d "$out" @"$pout.users"
    done
fi
