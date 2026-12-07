# ZAMF

![decompiled](https://img.shields.io/badge/decompiled-100.00%25-blue)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Java](https://img.shields.io/badge/Java-dex-B07219)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake)
![Clang](https://img.shields.io/badge/compiler-Clang-262D3A?logo=llvm)
![Target](https://img.shields.io/badge/target-Android-3DDC84?logo=android)
![Host](https://img.shields.io/badge/builds%20on-macOS-000000?logo=apple)

ZAMF is a decompilation of *Zombies Ate My Friends* for Android. The project reconstructs the game's C++ source from its native library `lib/armeabi/libzamf1.so` and its Java source from `classes.dex`.

This decompilation is non-matching. The code is meant to compile and behave like the original, and the compiled output does not match the original binary.

This is the `portvita` branch, the PlayStation Vita port. It also keeps the macOS build. See [PlayStation Vita port](#playstation-vita-port) to install and play it.

> [!IMPORTANT]
> This repository contains no game files. You need your own copy of the game's APK to build and run the project.

## Branches

| Branch | Contents |
|---|---|
| `main` | The decompilation, with no port work. It does not build at the moment because `src/game` is missing from it. |
| `portmac` | The macOS port, built on `main`, with all the code changes that make the game playable. |
| `portvita` | The PlayStation Vita port, built on `portmac`. |

## PlayStation Vita port

### Requirements

- A Vita running HENkaku or Ensō, with **Enable Unsafe Homebrew** turned on in HENkaku Settings.
- Your own copy of the Zombies Ate My Friends 2.0 APK for Android. Other versions do not work.
- 60 MB free on `ux0:` for the game's files, plus room for the APK.
- For trophies, the [NoTrpDrm](https://github.com/Rinnegatamante/NoTrpDrm) plugin. The game runs without it.

### Install

1. Install `zamf.vpk` with VitaShell. To build it, see [Build for the Vita](#5-build-for-the-vita).
2. Copy the APK into `ux0:data/zamf/`. Create the folder if it does not exist.
3. Start Zombies Ate My Friends from the LiveArea.

The first start takes the game's files out of the APK. This is done once.

### Trophies

Each of the game's 88 achievements is a trophy, and there is a platinum. To turn trophies on:

1. Copy `NoTrpDrm.suprx` into `ur0:tai/`.
2. Add it to `ur0:tai/config.txt` under `*main`:

   ```
   *main
   ur0:tai/NoTrpDrm.suprx
   ```

3. Reboot the Vita.

### Controls

The touchscreen works as it does on a phone. The buttons move a pointer:

| Vita | Action |
|---|---|
| Left stick, D-pad | Move the pointer |
| Right stick | Drag the screen |
| Cross | Touch at the pointer |
| Circle | Back |
| Square | Backpack |
| Triangle | Goals |
| L | Radio |
| R | Store |
| Select | Map |
| Start | Settings |

### Files in `ux0:data/zamf`

| File | Contents |
|---|---|
| `*.apk` | Your copy of the game |
| `assets/` | The game's files, taken from the APK |
| `files/` | Save games |
| `my-friend-code.txt` | Your friend code |
| `friends/` | Put friends' codes here as `.txt` files. They are added at the next start. |
| `log.txt` | Log of the current run. `log_prev.txt` is the run before it. Include both when reporting a bug. |
| `dev.txt` | Optional. Development switches, one `NAME=value` per line. |

Saves cannot be moved between the Vita and macOS builds.

### Known issues

- Trophies have not been confirmed on hardware yet. They unlock in Vita3K.
- Meeting friends over the local network has not been confirmed on hardware yet.

## Changes from the Android version

The ports leave out the parts that need Glu's servers or other companies' services:

- There are no real money purchases. Gold and cash are earned in the game.
- The Facebook and More Games buttons are hidden.
- Friends are real players, added with a friend code or met on the local network. They can trade messages and gifts.
- Events come from a server inside the game. Their data is not in the APK (see [Building](#2-link-the-game-files)).

The Vita port runs at 60 frames a second, with animations and game logic at the original 30. The macOS port runs at 30.

## Status

<!-- progress -->
Total **100.00%** (4,489,678 / 4,489,678 bytes, 49,907 / 49,907 functions and methods)

| Part | Progress |
|---|---|
| Native library | **100.00%** (2,649,050 / 2,649,050 bytes, 13,393 / 13,393 functions) |
| Java (classes.dex) | **100.00%** (1,840,628 / 1,840,628 bytes, 36,514 / 36,514 methods) |
<!-- /progress -->

Progress is weighted by code size. The native part counts the bytes of each function in `libzamf1.so`. Functions built from upstream library source are excluded and listed in `progress/upstream.txt` or as ranges in `tools/progress.py`. The Java part counts the Dalvik code bytes of each method in `classes.dex`, listed in `progress/methods.csv`.

A native function counts as decompiled once it is implemented in `src/`, compiles, and is listed in `progress/done.txt`. A Java method counts once it is implemented in `src/Java/` and listed in `progress/done-java.txt`. The Java was written from jadx output and corrected against the original bytecode. The ports do not run it. They replace the parts the game calls with C++ in `src/Port`. The decompiled C++ runtime in `src/runtime` is not linked into the Vita build.

What has been tested:

- The game runs on macOS with graphics, sound, saves, combat, quests, an event and local network messages.
- The Vita port runs at 60 frames a second on hardware. The longest hardware test so far ran nine minutes, into Episode 2. The open problems are listed under [Known issues](#known-issues).

To update the figure above, run:

```
python3 tools/progress.py --readme
```

## Target

| | |
|---|---|
| Game | Zombies Ate My Friends 2.0.0 for Android |
| Package | `com.glu.zamf1`, version code 200 |
| Build | `ZAMF1_20140306-111434-rea4b195` |
| Native library | `lib/armeabi/libzamf1.so` |
| Java | `classes.dex` |
| Compiler | GCC 4.6 from the Android NDK (ARMv5TE) |
| Engine | Blammo (Glu Mobile) |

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

Event data is optional. If you have the packs the game's server sent out (`*_event_data*.blpk`), put them in `game/packs` and run:

```
python3 tools/port_events.py
```

### 3. Build for macOS

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### 4. Run on macOS

```
./build/src/Launcher/zamf
```

The mouse is the touchscreen and Esc is Android's back button. The Friends menu copies, saves and adds friend codes. Saves are in `~/Library/Application Support/zamf`.

Environment variables for development:

| Variable | Effect |
|---|---|
| `ZAMF_ASSETS` | Reads the game's files from another directory |
| `ZAMF_DATA` | Keeps saves and cache in another directory |
| `ZAMF_PACKS` | Reads event data from another directory |
| `ZAMF_60FPS=1` | Runs at 60 frames a second on macOS |
| `ZAMF_LOWRES` | Turns off Retina resolution |
| `ZAMF_NO_LAN` | Turns off the local network link |
| `ZAMF_DUMP_DIR` | Writes every 60th frame there as a PPM. `ZAMF_DUMP_EVERY` changes the interval. |
| `ZAMF_TAPS="frame:x:y,..."` | Plays scripted touches and ignores the mouse |
| `ZAMF_DEV_LEVEL`, `ZAMF_DEV_HEALTH`, `ZAMF_DEV_EPISODES` | Set the player's level or health, or unlock every episode (debug builds) |

### 5. Build for the Vita

Requirements:

- [VitaSDK](https://vitasdk.org), with `VITASDK` set.
- vitaGL built from source with these flags, with `libvitaGL.a` copied into `$VITASDK/arm-vita-eabi/lib`:

  ```
  make NO_DEBUG=1 NO_SPLASHSCREEN=1 HAVE_SHADER_CACHE=1 LOG_ERRORS=1 SHARED_RENDERTARGETS=1 SINGLE_THREADED_GC=1 STORE_DEPTH_STENCIL=1
  ```

Build:

```
cmake -S . -B build-vita -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build-vita
```

The output is `build-vita/src/Launcher/zamf.vpk`. It includes any event data in `game/packs`, the trophy pack from `tools/make_trophies.py` and the compiled shaders in `src/Port/Vita/Shaders`. The compiled shaders are made in Vita3K, and a change to shader code needs new ones.

### Troubleshooting

If linking fails with `unknown architecture arm64e.x1`, the installed macOS SDK is newer than the linker. Pass a matching SDK to CMake, for example:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_OSX_SYSROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk
```

## Code requirements

The code must not depend on pointer size. The game was built for 32-bit little-endian ARM. Ports run on 64-bit and 32-bit hardware.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Decompiled C++ |
| `src/bl` | Blammo engine |
| `src/game` | Game code |
| `src/libjson` | The JSON library inside the native library |
| `src/runtime` | The C and C++ runtime inside the native library |
| `src/Java/` | Decompiled Java |
| `src/Port` | The ports: shared code, and one folder per host (`Mac`, `Vita`) |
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

## Credits

- Rinnegatamante for vitaGL, vitaShaRK and NoTrpDrm, and the Vita build of math-neon (by Lachlan Tychsen-Smith).
- The VitaSDK team for the toolchain.
- The Vita3K team. The shipped shaders are compiled in Vita3K.
- TheFloW and the HENkaku and Ensō teams, and VitaShell.
- Jean-loup Gailly and Mark Adler for zlib.
- The NSA's Ghidra team and skylot for jadx. The decompilation was done with both.

*Zombies Ate My Friends* was published by Glu Mobile. This project is not affiliated with or endorsed by Glu Mobile or its owners.
