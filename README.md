# ZAMF

![decompiled](https://img.shields.io/badge/decompiled-100.00%25-blue)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Java](https://img.shields.io/badge/Java-dex-B07219)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake)
![Clang](https://img.shields.io/badge/compiler-Clang-262D3A?logo=llvm)
![Target](https://img.shields.io/badge/target-Android-3DDC84?logo=android)
![Host](https://img.shields.io/badge/builds%20on-macOS-000000?logo=apple)

ZAMF is a work-in-progress decompilation of *Zombies Ate My Friends* for Android. The project reconstructs the game's C++ source from its native library `lib/armeabi/libzamf1.so` and its Java source from `classes.dex`.

This decompilation is non-matching.

> [!IMPORTANT]
> This repository contains no game files. You need your own copy of the game's APK to build and run the project.

## Status

<!-- progress -->
Total **100.00%** (4,489,678 / 4,489,678 bytes, 49,907 / 49,907 functions and methods)

| Part | Progress |
|---|---|
| Native library | **100.00%** (2,649,050 / 2,649,050 bytes, 13,393 / 13,393 functions) |
| Java (classes.dex) | **100.00%** (1,840,628 / 1,840,628 bytes, 36,514 / 36,514 methods) |
<!-- /progress -->

Progress is weighted by code size. The native part counts the bytes of each function in `libzamf1.so`. Functions built from upstream library source are excluded and listed in `progress/upstream.txt` or as ranges in `tools/progress.py`. The Java part counts the Dalvik code bytes of each method in `classes.dex`, listed in `progress/methods.csv`.

A native function counts as decompiled once it is implemented in `src/`, compiles, and is listed in `progress/done.txt`. A Java method counts once it is implemented in `src/Java/` and listed in `progress/done-java.txt`. To update the figure above, run:

```
python3 tools/progress.py --readme
```

## Target

| | |
|---|---|
| Game | Zombies Ate My Friends |
| Native library | `lib/armeabi/libzamf1.so` |
| Java | `classes.dex` |

## Building

### Requirements

- macOS with the Xcode Command Line Tools
- CMake and Ninja:

  ```
  brew install cmake ninja
  ```

- Your own copy of the game's APK

### 1. Extract the APK

```
python3 tools/apk_extract.py <file.apk> <game dir>
```

### 2. Link the game files

Create the link in the repository root:

```
ln -s <game dir> game
```

The link is ignored by git. Game files must never be committed.

### 3. Build

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### 4. Run

```
./build/src/Launcher/zamf
```

## Code requirements

The code must not depend on pointer size. The game was built for 32-bit little-endian ARM. Ports run on 64-bit and 32-bit hardware.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Decompiled C++ |
| `src/Java/` | Decompiled Java |
| `docs/` | Findings on the native library, engine and file formats |
| `tools/` | Extraction, analysis and progress scripts |
| `symbols/` | Names recovered for functions and data |
| `progress/` | Function and method lists, finished functions and methods, and excluded upstream functions |
| `game/` | Link to your extracted APK, ignored by git |

## Analysis

The native library is analyzed in Ghidra. The Ghidra project is kept outside the repository. To create it:

```
tools/ghidra_import.sh
```

Scripts in `tools/ghidra/` run against the project with `tools/ghidra.sh <Script.java> [args]`. Addresses are hex without `0x`. The image base is 0, so addresses match the library's own virtual addresses.

Each `tools/ghidra.sh` run starts Ghidra and loads the project, which takes several seconds. For many queries, keep the project open in a server instead. It needs Python 3.13 (`brew install python@3.13`) for PyGhidra. Create its virtual environment once, then start the server and send scripts to it:

```
tools/server/setup.sh
tools/ghidra_server.sh
tools/gs.sh <Script.java> [args]
```

The server is read-only unless started with `--write`. While it runs it holds the project, so `tools/ghidra.sh` cannot open it. Stop it with `tools/gs.sh --stop`.

With the server running, `tools/export_cache.sh` writes the decompiled code, disassembly, references, strings and function list of the whole library to `cache/` in the Ghidra project folder. `tools/cache.sh` then reads the cache without Ghidra, for example `tools/cache.sh fn <addr>` or `tools/cache.sh callers <addr>`. The cache is a snapshot, so export again after renaming functions in Ghidra.

The Java side is read with [jadx](https://github.com/skylot/jadx) (`brew install jadx`). `tools/jadx.sh` writes a reference decompile of `classes.dex` next to the Ghidra project. `tools/dex_methods.py game/classes.dex progress/methods.csv` rebuilds the method list the counter uses.
